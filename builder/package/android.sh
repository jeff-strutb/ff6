#!/bin/sh
# package/android.sh: the Android app without the game's data, from the library built for it.
#
#   package/android.sh LIBRARY ABI ASSETS OUT.apk ID LABEL VERSION CODE
#
# LIBRARY is libff6.so, built for the processors ABI names (arm64-v8a, x86_64); ASSETS the folder with what the game
# reads beside its data, its shaders; ID the package's name and LABEL what the launcher calls it. The .apk is not
# signed: the builder signs it with the player's own key once it has the data in it (src/core/apk.c). Needs the Android
# SDK (ANDROID_HOME, else where Android Studio puts it), build-tools and a platform of 35 or later; STRIP is the NDK's.
set -e
LIBRARY=$1 ABI=$2 ASSETS=$3 OUT=$4 ID=$5 LABEL=$6 VERSION=$7 CODE=$8
HERE=$(cd "$(dirname "$0")" && pwd)
ICON=$HERE/../../native/ff6/icon/icon_phone.png
SDK=${ANDROID_HOME:-$HOME/Library/Android/sdk}
TOOLS=$(ls -d "$SDK"/build-tools/3[5-9]* 2>/dev/null | sort -V | tail -1)
JAR=$(ls "$SDK"/platforms/android-3[5-9]*/android.jar 2>/dev/null | sort -V | tail -1)
[ -x "$TOOLS/aapt2" ] && [ -f "$JAR" ] ||
    { echo "android.sh: no Android SDK with build-tools and a platform, 35 or later (ANDROID_HOME)" >&2; exit 1; }
D=$OUT.files
rm -rf "$D" "$OUT"
mkdir -p "$D/lib/$ABI" "$D/res/values" "$D/res/values-v28" "$D/res/values-v30" "$D/res/drawable-nodpi" "$D/res/mipmap-anydpi"
"${STRIP:?android.sh: STRIP names no llvm-strip}" --strip-unneeded -o "$D/lib/$ABI/libff6.so" "$LIBRARY"
cp -R "$ASSETS" "$D/assets"
# an adaptive icon: the launcher shows the middle 72 of its 108 units, cut to its own shape, and may slide the
# layers a little: the picture is just over 72, on white, as the picture is
sips -s format png -z 432 432 "$ICON" --out "$D/res/drawable-nodpi/picture.png" >/dev/null
cat > "$D/res/mipmap-anydpi/icon.xml" <<'EOF'
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background><color android:color="#FFFFFF"/></background>
    <foreground><inset android:drawable="@drawable/picture" android:inset="16%"/></foreground>
</adaptive-icon>
EOF
# the whole screen, the part beside the camera too (28: at the short sides, 30: at any)
theme() {
    cat > "$D/res/$1/style.xml" <<EOF
<resources>
    <style name="Game" parent="@android:style/Theme.Material.NoActionBar.Fullscreen">
        <item name="android:windowBackground">@android:color/black</item>$2
    </style>
</resources>
EOF
}
theme values
theme values-v28 '
        <item name="android:windowLayoutInDisplayCutoutMode">shortEdges</item>'
theme values-v30 '
        <item name="android:windowLayoutInDisplayCutoutMode">always</item>'
sed -e "s/@ID@/$ID/;s/@LABEL@/$LABEL/;s/@VERSION@/$VERSION/;s/@CODE@/$CODE/" "$HERE/AndroidManifest.xml" > "$D/AndroidManifest.xml"
"$TOOLS/aapt2" compile --dir "$D/res" -o "$D/res.zip"
"$TOOLS/aapt2" link -o "$D/unaligned.apk" -I "$JAR" --manifest "$D/AndroidManifest.xml" "$D/res.zip"
(cd "$D" && zip -q -0 -X -r unaligned.apk lib assets)          # (as it is: the system maps the library from the file)
"$TOOLS/zipalign" -f -P 16 4 "$D/unaligned.apk" "$OUT"
rm -rf "$D"
