#!/bin/bash
# builder/build.sh: build Final Fantasy VI Builder for macOS, Windows and Linux, on a Mac.
#
#   builder/build.sh [macos] [windows] [linux]      (none named: all three)
#
#   build/builder/dist/
#     FinalFantasyVIBuilder-VERSION-macOS.zip              Final Fantasy VI Builder.app, universal: builds the
#                                                          game for the Mac, for iPhone and iPad, or for Android
#     FinalFantasyVIBuilder-VERSION-Windows.zip            a folder with FinalFantasyVIBuilder.exe and payload\,
#                                                          x64: Windows or Android
#     FinalFantasyVIBuilder-VERSION-Linux-x86_64.AppImage  the GTK builder with the payload in it, for a PC and for a
#     FinalFantasyVIBuilder-VERSION-Linux-arm64.AppImage   computer with an ARM processor: each for Linux on either, or
#                                                          Android
#     Every one of them builds for Android on ARM and on x86-64.
#
# The payload is the game (native/ff6), built without its data (FF6_DATA=OFF). The builder makes the data from the
# player's two ROMs, one for each language, with the converter compiled into it (src/core/convert). Before anything is
# packaged, check_payload.py proves that none of it holds the cartridges' data, and the converter's output is compared
# with that of native/ff6/tools/convert.py, byte for byte, without the bonus content and with it.
#
# All of it is built from a commit laid out in build/builder/tree, never from the files being worked on: what is
# released is what is committed. REV=work builds the files as they are, to try; release.sh does not publish that.
#
#   env: REV        the commit (default HEAD), or work
#        VERSION    default: the commit's builder/VERSION
#        CLEAN=1    compile everything again, not only what changed since the last run
#        JOBS       compilers at once (default 4; they run at low priority)
#        NSHVC      the engine's checkout (default nativeshvc, beside this repository), 6.38 or later
#        ROMS       the folder of both ROMs, and of the Game Boy Advance version's two, which have the bonus content
#                   (default references)
#        TOOLCHAINS the folder with linux/sysroot (the Steam Runtime 3's) and linux/sysroot-arm64 (Ubuntu 22.04's C
#                   library), and with linux/appimage/runtime-x86_64 and runtime-aarch64 (default Boss Rally's, beside
#                   this repository, whose linux/setup.sh makes them)
#        (in a worktree of this repository the defaults are those of its main checkout)
#        ANDROID_HOME, ANDROID_NDK_HOME    the Android SDK, and the NDK (default: the newest in the SDK)
#
# Needs Xcode with the iOS SDK, cmake, ninja, python3 and librsvg; the Android SDK and NDK; mingw-w64 for Windows; and
# llvm, lld, vulkan-headers, pkg-config and squashfs (all brew's) for Linux.
set -euo pipefail
DO_MAC=1 DO_WIN=1 DO_LINUX=1
if [ $# -gt 0 ]; then
    DO_MAC='' DO_WIN='' DO_LINUX=''
    for a in "$@"; do
        case $a in macos) DO_MAC=1 ;; windows) DO_WIN=1 ;; linux) DO_LINUX=1 ;;
                   *) echo "build.sh: macos, windows or linux (got $a)" >&2; exit 2 ;; esac
    done
fi
cd "$(dirname "$0")/.."
ROOT=$PWD
B=$ROOT/build/builder
DIST=$B/dist
TREE=$B/tree
P=$B/payload
NAME=FinalFantasyVIBuilder
TITLE='Final Fantasy VI Builder'
JOBS=${JOBS:-4}
MAIN=$(cd "$(git rev-parse --git-common-dir)/.." && pwd)
NSHVC=$(cd "${NSHVC:-$MAIN/../nativeshvc}" && pwd)
ROMS=$(cd "${ROMS:-$MAIN/references}" && pwd)
TOOLCHAINS=${TOOLCHAINS:-$MAIN/../brally/tools/toolchains}
ROM_us="$ROMS/Final Fantasy III (USA) (Rev 1).sfc"
ROM_jp="$ROMS/Final Fantasy VI (Japan).sfc"
GBA_us="$ROMS/Final Fantasy VI Advance (USA).gba"
GBA_jp="$ROMS/Final Fantasy VI Advance (Japan).gba"
renice -n 10 $$ >/dev/null
fail() { echo "build.sh: $*" >&2; exit 1; }
[ -f "$ROM_us" ] && [ -f "$ROM_jp" ] || fail "both ROMs are needed in $ROMS (ROMS)"
[ -f "$GBA_us" ] && [ -f "$GBA_jp" ] || fail "both ROMs of the Game Boy Advance version are needed in $ROMS (ROMS)"
SDK=${ANDROID_HOME:-$HOME/Library/Android/sdk}
NDK=${ANDROID_NDK_HOME:-$(ls -d "$SDK"/ndk/* 2>/dev/null | sort -V | tail -1)}
[ -f "$NDK/build/cmake/android.toolchain.cmake" ] || fail "no Android NDK (ANDROID_NDK_HOME)"

# ---- the source ---------------------------------------------------------------------------------
REV=${REV:-HEAD}
[ "$REV" = work ] || REV=$(git rev-parse "$REV^{commit}")
[ -z "${CLEAN:-}" ] || rm -rf "${B:?}/tree" "$B"/game-*
rm -rf "${B:?}/new"
mkdir -p "$B/new" "$TREE" "$DIST"
if [ "$REV" = work ]; then
    git ls-files -z -co --exclude-standard native/ff6 builder | while IFS= read -r -d '' f; do
        [ ! -f "$f" ] || printf '%s\0' "$f"
    done | xargs -0 tar -c -f - | tar -x -C "$B/new"
else
    git archive "$REV" native/ff6 builder | tar -x -C "$B/new"
fi
rsync -rlp --checksum --delete "$B/new/" "$TREE/"      # (only what differs: the rest is not compiled again)
rm -rf "${B:?}/new"
cd "$TREE"
[ -z "$(find native/ff6 \( -name '*.dat' -o -name '*.str' \) 2>/dev/null)" ] || fail "native/ff6 has data files at $REV: the payload carries no data"
VERSION=${VERSION:-$(cat builder/VERSION)}
[[ $VERSION =~ ^[0-9]+\.[0-9]+$ ]] || fail "VERSION is like 1.2 (got $VERSION)"
MAJOR=${VERSION%%.*} FRACTION=${VERSION#*.}
CODE=$((MAJOR * 1000 + 1$(printf '%s000' "$FRACTION" | cut -c1-3) - 1000))     # (0.9 is 900, 1.25 is 1250)
echo "$TITLE $VERSION, from $REV"
DEFS=(-DRB_VERSION="\"$VERSION\"" -Ibuilder/src/core)
CORE=(builder/src/core/*.c builder/src/core/convert/*.c)

# (the ID, and the folder of the saves, are those of the American version from before both were one game: a build with
# another would not find the saves of an earlier one)
PRODUCT='Final Fantasy VI' LABEL='FF VI' ID=com.strutb.finalfantasyiii SAVES=ff6-us
fill() { sed -e "s/@PRODUCT@/$PRODUCT/;s/@LABEL@/$LABEL/;s/@ID@/$ID/;s/@VERSION@/$VERSION/" "$1"; }

# ---- the converter: the same bytes as convert.py's -----------------------------------------------
clang -std=c11 -O2 -Wall -Wextra "${DEFS[@]}" builder/tools/convert_main.c builder/src/core/convert/*.c -o "$B/convert"
same_data() {    # NAME [GBA-ROMS...]
    # (convert.py finds the ROMs and puts its files by where it is itself)
    local py=$B/python-$1 out=$B/game-$1.dat
    rm -rf "${py:?}"
    mkdir -p "$py/native/ff6" "$py/references"
    cp -R native/ff6/tools "$py/native/ff6/tools"
    ln -s "$ROM_us" "$ROM_jp" "${@:2}" "$py/references/"
    python3 "$py/native/ff6/tools/convert.py" >/dev/null
    "$B/convert" "$ROM_us" "$ROM_jp" "$out" "${@:2}"
    cmp "$out" "$py/native/ff6/assets/game.dat" || fail "the converter and convert.py differ ($1)"
    grep -q "\"$(md5 -q "$out")\"" builder/src/core/build.c || fail "build.c names another MD5 for the data ($1)"
}
same_data plain
same_data bonus "$GBA_us" "$GBA_jp"
echo "the converter's data is convert.py's, without the bonus content and with it"

# ---- the game for one system ------------------------------------------------------------------------
game() {    # SYSTEM CMAKE-ARGUMENTS...
    local d=$B/game-$1 what=$1
    shift
    if ! { cmake -S native/ff6 -B "$d" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$NSHVC" \
               -DFF6_DATA=OFF "$@" && cmake --build "$d" -j "$JOBS"; } > "$d.log" 2>&1; then
        grep -E 'error|Error' "$d.log" | head -20 >&2
        fail "the game did not build for $what ($d.log)"
    fi
    if grep -q 'warning:' "$d.log"; then
        grep 'warning:' "$d.log" | sort -u | head -5
    fi
    echo "built the game for $what"
}
shaders() {    # FROM TO EXTENSIONS...: the game's shaders in the forms this system reads; without them the movies are not drawn right
    local from=$1 to=$2 s e
    shift 2
    mkdir -p "$to"
    for s in native/ff6/shaders/*.shade; do
        s=$(basename "$s" .shade)
        for e in "$@"; do
            [ -s "$from/$s.$e" ] || fail "the shader $s is not built as .$e in $from"
            cp "$from/$s.$e" "$to/"
        done
    done
}
rm -rf "${P:?}"
mkdir -p "$P"

# ---- the payload: Android on either processor, in all three ----------------------------------------------
STRIP=$(ls "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip | head -1)
export STRIP
mkdir -p "$B/android"
for ABI in arm64-v8a x86_64; do
    [ $ABI = x86_64 ] && CPU=x86_64 || CPU=arm64
    game android-$CPU -DNSHVC_HOST=android -DNSHVC_RENDER=vulkan -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=$ABI -DANDROID_PLATFORM=android-26 -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON
    rm -rf "$B/android/assets"
    shaders "$B/game-android-$CPU/apk/assets/shaders" "$B/android/assets/shaders" spv
    ANDROID_HOME=$SDK builder/package/android.sh "$B/game-android-$CPU/apk/lib/$ABI/libff6.so" $ABI "$B/android/assets" \
        "$B/android/android-$CPU.apk" "$ID" "$LABEL" "$VERSION" "$CODE"
done

# ---- the payload: the Mac, universal, and the iPhone --------------------------------------------------
if [ -n "$DO_MAC" ]; then
    for A in arm64 x86_64; do
        game macos-$A -DNSHVC_HOST=macos -DNSHVC_RENDER=metal -DCMAKE_OSX_ARCHITECTURES=$A -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
    done
    APP=$P/macos/mac.app/Contents
    mkdir -p "$APP/MacOS" "$APP/Resources"
    lipo -create "$B/game-macos-arm64/ff6.app/Contents/MacOS/ff6" "$B/game-macos-x86_64/ff6.app/Contents/MacOS/ff6" \
        -output "$APP/MacOS/ff6"
    strip -S "$APP/MacOS/ff6"
    cp "$B/game-macos-arm64/ff6.app/Contents/Resources/AppIcon.icns" "$APP/Resources/"
    shaders "$B/game-macos-arm64/ff6.app/Contents/Resources/shaders" "$APP/Resources/shaders" metallib metal
    fill builder/package/mac-Info.plist > "$APP/Info.plist"
    printf 'APPL????' > "$APP/PkgInfo"
    codesign --force --sign - "$P/macos/mac.app" 2>/dev/null

    game ios -DNSHVC_HOST=ios -DNSHVC_RENDER=metal -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
        -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
    APP=$P/macos/ios.app                # (unsigned: the builder signs it, or the player's tool does)
    mkdir -p "$APP"
    xcrun vtool -show-build "$B/game-ios/ff6.app/ff6" | grep -q 'platform IOS$' || fail "the iPhone game is not built for a device"
    strip -S -o "$APP/ff6" "$B/game-ios/ff6.app/ff6"
    cp "$B/game-ios/ff6.app/Assets.car" "$APP/"
    shaders "$B/game-ios/ff6.app/shaders" "$APP/shaders" metallib metal
    fill builder/package/ios-Info.plist > "$APP/Info.plist"
    printf 'APPL????' > "$APP/PkgInfo"
    cp "$B/android/"*.apk "$P/macos/"
    cp builder/src/mac/ios_sign.sh "$P/macos/ios_sign.sh"
fi

# ---- the payload: Windows -----------------------------------------------------------------------------
if [ -n "$DO_WIN" ]; then
    game windows -DNSHVC_HOST=windows -DNSHVC_RENDER=d3d12 -DCMAKE_SYSTEM_NAME=Windows \
        -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres
    D=$P/windows/windows
    mkdir -p "$D"
    x86_64-w64-mingw32-strip -o "$D/ff6.exe" "$B/game-windows/ff6.exe"
    shaders "$B/game-windows/shaders" "$D/shaders" dxil hlsl50
    builder/package/readme.sh "$PRODUCT" "%APPDATA%\\$SAVES" 'Run ff6.exe. It needs Windows 10 or later, 64-bit, with Direct3D 12 or 11.' |
        sed 's/$/\r/' > "$D/README.txt"
    cp "$B/android/"*.apk "$P/windows/"
fi

# ---- the payload: Linux ---------------------------------------------------------------------------------
linux_for() {    # x86_64 or arm64: what linux.cmake and the builder's own compiler are to aim at
    case $1 in
        x86_64) LINUX_CPU=x86_64 LINUX_SYSROOT=$TOOLCHAINS/linux/sysroot LINUX_NEEDS='x86 system with glibc 2.31' ;;
        arm64) LINUX_CPU=aarch64 LINUX_SYSROOT=$TOOLCHAINS/linux/sysroot-arm64 LINUX_NEEDS='ARM system with glibc 2.35' ;;
    esac
    LINUX_SYSROOT=$(cd "$LINUX_SYSROOT" && pwd -P)
    export LINUX_CPU LINUX_SYSROOT
}
if [ -n "$DO_LINUX" ]; then
    LLVM_BIN=$(brew --prefix llvm)/bin
    export LLVM_BIN
    mkdir -p "$P/linux"
    for CPU in x86_64 arm64; do
        linux_for $CPU
        game linux-$CPU -DNSHVC_HOST=linux -DNSHVC_RENDER=vulkan -DNSHVC_VULKAN_INCLUDE="$(brew --prefix)/include" \
            -DCMAKE_TOOLCHAIN_FILE="$TREE/builder/package/linux.cmake"
        D=$P/linux/linux-$CPU
        mkdir -p "$D"
        "$LLVM_BIN/llvm-strip" -o "$D/ff6" "$B/game-linux-$CPU/ff6"
        cp "$B/game-linux-$CPU/icon.png" "$B/game-linux-$CPU/icon.argb" "$D/"
        shaders "$B/game-linux-$CPU/shaders" "$D/shaders" spv
        builder/package/linux.sh "$D" $SAVES "$PRODUCT"
        builder/package/readme.sh "$PRODUCT" "~/.local/share/$SAVES" \
            "Run ff6. It needs a 64-bit $LINUX_NEEDS or later and a graphics driver with Vulkan.
install.sh puts it in the menu of your desktop, where Add a Non-Steam Game finds it." > "$D/README.txt"
        chmod 755 "$D/ff6"
    done
    cp "$B/android/"*.apk "$P/linux/"
fi

# ---- macOS: Final Fantasy VI Builder.app ------------------------------------------------------------------
CHECK=("$P")
if [ -n "$DO_MAC" ]; then
    APP="$B/mac/$TITLE.app"
    rm -rf "${B:?}/mac"
    mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
    clang -std=gnu11 -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 -O2 -Wall -Wextra -fobjc-arc "${DEFS[@]}" \
        "${CORE[@]}" builder/src/mac/main.m -framework Cocoa -o "$APP/Contents/MacOS/$NAME"
    sed "s/@VERSION@/$VERSION/g" builder/src/mac/Info.plist > "$APP/Contents/Info.plist"
    printf 'APPL????' > "$APP/Contents/PkgInfo"
    cp "$P/macos/mac.app/Contents/Resources/AppIcon.icns" "$APP/Contents/Resources/"
    CHECK+=("$APP/Contents/MacOS/$NAME")
fi

# ---- Windows: FinalFantasyVIBuilder.exe ---------------------------------------------------------------------
if [ -n "$DO_WIN" ]; then
    W=$B/win
    F="$W/$TITLE"
    rm -rf "${B:?}/win"
    mkdir -p "$F"
    cat > "$W/payload.h" <<EOF
#define RB_VER_MAJOR $MAJOR
#define RB_VER_MINOR $((10#$FRACTION))
#define RB_VERSION_STR "$VERSION"
EOF
    cp "$B/game-windows/ff6-icon/icon.ico" "$W/builder.ico"
    x86_64-w64-mingw32-windres -I"$W" -Ibuilder/src/win builder/src/win/builder.rc -O coff -o "$W/builder.res.o"
    x86_64-w64-mingw32-gcc -std=gnu11 -municode -mwindows -static -s -O2 -Wall -Wextra -DUNICODE -D_UNICODE "${DEFS[@]}" \
        "${CORE[@]}" builder/src/win/main.c "$W/builder.res.o" -lcomctl32 -lole32 -lshell32 -luuid -lbcrypt -o "$F/$NAME.exe"
    CHECK+=("$F/$NAME.exe")
fi

# ---- Linux: the builder, for either processor --------------------------------------------------------------------
# GTK is the Steam Runtime's for both: its headers are the same for either processor, and for ARM its libraries are
# turned into stubs, the names in them and no code, which is all that is linked against.
if [ -n "$DO_LINUX" ]; then
    PRG=final-fantasy-vi-builder
    SR=$(cd "$TOOLCHAINS/linux/sysroot" && pwd)
    GTK_FLAGS=$(PKG_CONFIG_SYSROOT_DIR=$SR PKG_CONFIG_LIBDIR=$SR/usr/lib/x86_64-linux-gnu/pkgconfig:$SR/usr/share/pkgconfig \
                pkg-config --cflags gtk+-3.0 | sed "s|-I$SR/usr/include ||")     # (the C library's are the sysroot's own)
    GTK_LIBS="gtk-3 gdk-3 pango-1.0 gdk_pixbuf-2.0 gio-2.0 gobject-2.0 glib-2.0"
    rm -rf "${B:?}/linux"
    mkdir -p "$B/linux/stubs"
    for l in $GTK_LIBS; do
        "$LLVM_BIN/llvm-ifs" --input-format=ELF --strip-ifs-target --output-ifs="$B/linux/stubs/lib$l.ifs" \
            "$SR/usr/lib/x86_64-linux-gnu/lib$l.so"
        "$LLVM_BIN/llvm-ifs" --input-format=IFS --arch=AArch64 --bitwidth=64 --endianness=little \
            --output-elf="$B/linux/stubs/lib$l.so" "$B/linux/stubs/lib$l.ifs"
    done
    for CPU in x86_64 arm64; do
        linux_for $CPU
        AD=$B/linux/$CPU/$NAME.AppDir
        mkdir -p "$AD/usr/bin" "$AD/usr/share"
        [ $CPU = x86_64 ] && LIBS=$SR/usr/lib/x86_64-linux-gnu MARCH=-march=x86-64-v2 || LIBS=$B/linux/stubs MARCH=
        # shellcheck disable=SC2086,SC2046
        clang --target=$LINUX_CPU-linux-gnu --sysroot="$LINUX_SYSROOT" --ld-path="$(command -v ld.lld)" $MARCH -std=gnu11 -O2 \
            -Wall -Wextra -Qunused-arguments "${DEFS[@]}" $GTK_FLAGS "${CORE[@]}" builder/src/linux/main.c -L"$LIBS" \
            -Wl,--as-needed $(printf ' -l%s' $GTK_LIBS) -ldl -lpthread -o "$B/linux/$CPU/$NAME"
        "$LLVM_BIN/llvm-strip" -o "$AD/usr/bin/$NAME" "$B/linux/$CPU/$NAME"
        chmod 755 "$AD/usr/bin/$NAME"
        CHECK+=("$AD/usr/bin/$NAME")
    done
fi
python3 builder/check_payload.py --rom "$ROM_us" --rom "$ROM_jp" --rom "$GBA_us" --rom "$GBA_jp" \
    --data "$B/game-bonus.dat" "${CHECK[@]}"

# ---- the downloads ---------------------------------------------------------------------------------------------------
if [ -n "$DO_MAC" ]; then
    ditto "$P/macos" "$APP/Contents/Resources/payload"
    codesign --force --sign - "$APP"
    codesign --verify --deep --strict "$APP"
    rm -f "${DIST:?}/$NAME"-*-macOS.zip
    ditto -c -k --keepParent "$APP" "$DIST/$NAME-$VERSION-macOS.zip"
fi
if [ -n "$DO_WIN" ]; then
    # the payload beside the builder as plain files: the builder copies them, it carries no executable inside itself
    cp -R "$P/windows" "$F/payload"
    rm -f "${DIST:?}/$NAME"-*-Windows.zip
    (cd "$W" && zip -qrX "$DIST/$NAME-$VERSION-Windows.zip" "$TITLE")
fi
if [ -n "$DO_LINUX" ]; then
    # the AppImage runtime with a squashfs of the AppDir after it: the builder (GTK 3, the system's), the payload in
    # usr/share, its launcher and icon at the top
    rm -f "${DIST:?}/$NAME"-*-Linux-*.AppImage
    for CPU in x86_64 arm64; do
        linux_for $CPU
        AD=$B/linux/$CPU/$NAME.AppDir
        cp -R "$P/linux" "$AD/usr/share/$PRG"
        ln -s usr/bin/$NAME "$AD/AppRun"
        cp "$P/linux/linux-$CPU/icon.png" "$AD/$PRG.png"
        ln -s $PRG.png "$AD/.DirIcon"
        cat > "$AD/$PRG.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=$TITLE
Comment=Builds Final Fantasy VI, in English and Japanese, from your own copies of it
Exec=$NAME
Icon=$PRG
Terminal=false
Categories=Game;
X-AppImage-Version=$VERSION
EOF
        mksquashfs "$AD" "$B/linux/$CPU.squashfs" -root-owned -noappend -no-xattrs -comp zstd -processors "$JOBS" -quiet -no-progress
        IMAGE=$DIST/$NAME-$VERSION-Linux-$CPU.AppImage
        cat "$TOOLCHAINS/linux/appimage/runtime-$LINUX_CPU" "$B/linux/$CPU.squashfs" > "$IMAGE"
        chmod 755 "$IMAGE"
    done
fi
# the source the files are from (release.sh --no-build): said only when all three were made from it at once
if [ $# = 0 ]; then echo "$REV" > "$DIST/REV"; else : > "$DIST/REV"; fi
ls -la "$DIST"
