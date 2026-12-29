#!/bin/bash
# builder/release.sh: build Final Fantasy VI Builder for macOS, Windows and Linux and publish it on
# the repository's Releases page as vVERSION (builder/VERSION).
#
# The release is tagged at HEAD as it is when this starts, which must already be on GitHub. Running it
# again at the same version replaces that release's files.
#
# Usage: builder/release.sh [--dry-run] [--no-build]
#   --dry-run   the notes and the files, nothing published
#   --no-build  publish what is in build/builder/dist, which must have been built from HEAD
#               (build.sh writes the commit to dist/REV): for files checked before the release
set -euo pipefail
cd "$(dirname "$0")/.."
DRY=0 BUILD=1
for a in "$@"; do
    case $a in
        --dry-run) DRY=1 ;;
        --no-build) BUILD=0 ;;
        *) echo "release: unknown argument $a" >&2; exit 2 ;;
    esac
done
VERSION=$(cat builder/VERSION)
TAG=v$VERSION
DIST=build/builder/dist
MAC=$DIST/FinalFantasyVIBuilder-$VERSION-macOS.zip
WIN=$DIST/FinalFantasyVIBuilder-$VERSION-Windows.zip
LINUX=$DIST/FinalFantasyVIBuilder-$VERSION-Linux-x86_64.AppImage
LINUX_ARM=$DIST/FinalFantasyVIBuilder-$VERSION-Linux-arm64.AppImage
FILES=("$MAC" "$WIN" "$LINUX" "$LINUX_ARM")
whole() { for f in "${FILES[@]}"; do [ -f "$f" ] || return 1; done; }

if [ $DRY = 0 ] && [ -n "$(git status --porcelain -- builder native/ff6)" ]; then
    echo "release: builder/ or native/ff6/ has uncommitted changes; commit them first" >&2
    exit 1
fi
REV=$(git rev-parse HEAD)          # the commit checked here is the one tagged, whatever lands meanwhile
if [ $DRY = 0 ]; then
    git fetch -q origin
    git merge-base --is-ancestor "$REV" origin/main || { echo "release: HEAD is not on origin/main; push it first" >&2; exit 1; }
fi
if [ $BUILD = 1 ]; then
    CLEAN=1 REV=$REV VERSION=$VERSION builder/build.sh
elif [ $DRY = 0 ] && { [ "$(cat $DIST/REV 2>/dev/null)" != "$REV" ] || ! whole; }; then
    echo "release: the files in $DIST are not built from HEAD ($REV); build them first" >&2
    exit 1
fi

NOTES=$(mktemp)
cat > "$NOTES" <<EOF
Final Fantasy VI Builder makes a native build of **Final Fantasy VI** (Super Nintendo, 1994) from your own copies of its American cartridge (Final Fantasy III) and its Japanese one: the whole game as C, in both languages, compiled for your device, with nothing emulated. The pause screen changes between English and Japanese while you play.

| The builder runs on | and builds the game for |
|---|---|
| macOS | the Mac, iPhone and iPad, Android on ARM or x86-64 |
| Windows | Windows, Android on ARM or x86-64 |
| Linux, x86-64 or ARM | Linux on either processor (the Steam Deck too), Android on ARM or x86-64 |

### New since 1.0
- **The PlayStation version's two movies**, the opening before the title and the ending after THE END, from your own disc of that version. They play in full width, drawn larger and cleaner for a modern screen.
- **Android on x86-64**: every builder now offers a second Android game, for devices with an Intel or AMD processor. Phones and most tablets have an ARM processor and take the other one, as before.
- **Linux on ARM**: a second AppImage, for computers and handhelds with a 64-bit ARM processor. Either Linux builder builds the game for both.
- **Wide windows** show new scenery at the sides, in the maps, the battles and the ending.
- **In battle**, hit points change when the blow is seen, and a beaten enemy falls before the next strike goes to another.
- **On phones and tablets** the touch controls show the game's own pictures.
- **Every builder builds from the command line** too, with \`--cli\`.

The game's data is copyrighted, so the builder does not include it: you provide your two ROMs, the builder checks them by MD5, converts the data in them into the game's own form (the ROMs' code is not used), and makes a game that runs on its own. The ROMs are not needed once the build is done. No developer tools are needed for any of them.

### Download
- **macOS** (12 or later, Apple silicon and Intel): \`FinalFantasyVIBuilder-$VERSION-macOS.zip\`. Unzip and open Final Fantasy VI Builder. It is not notarized: if macOS refuses to open it, allow it in System Settings, Privacy & Security.
- **Windows** (10 or later, 64-bit): \`FinalFantasyVIBuilder-$VERSION-Windows.zip\`. Unzip all of it and run \`FinalFantasyVIBuilder.exe\` from the unzipped folder (the \`payload\` folder beside it holds the game's code). It is not signed: if SmartScreen stops it, choose More info, then Run anyway.
- **Linux** (GTK 3): \`FinalFantasyVIBuilder-$VERSION-Linux-x86_64.AppImage\` for PCs and the Steam Deck (glibc 2.31 or later), \`FinalFantasyVIBuilder-$VERSION-Linux-arm64.AppImage\` for 64-bit ARM (glibc 2.35 or later). Make it executable and run it. Without a desktop it builds from the terminal: \`./FinalFantasyVIBuilder-$VERSION-Linux-x86_64.AppImage --cli --rom-us AMERICAN_ROM.sfc --rom-jp JAPANESE_ROM.sfc --dest FOLDER\` (with \`--target android\` for the .apk). Where the system cannot mount AppImages, add \`--appimage-extract-and-run\` first.

### What it needs
Both of these dumps, one for each language.

| Language | Your dump | MD5 |
|---|---|---|
| English | Final Fantasy III (USA) (Rev 1), \`.sfc\` | \`544311e104805e926083acf29ec664da\` |
| Japanese | Final Fantasy VI (Japan), \`.sfc\` | \`97bf78e916b80f47cf35edf502be34dc\` |

The same dumps with a copier's header (\`.smc\`) are taken too. Other versions of the cartridge are not supported.

For the bonus content of the Game Boy Advance version, put your dumps of both of its cartridges in the folder of the American ROM. The builder finds them there and says so. They are optional: without them the game is made without the bonus content.

| Language | Your dump | MD5 |
|---|---|---|
| English | Final Fantasy VI Advance (USA), \`.gba\` | \`d1c3d1798a3f347fbab41f151c99dece\` |
| Japanese | Final Fantasy VI Advance (Japan), \`.gba\` | \`09daf6531ded19b7921367084e439b2f\` |

For the PlayStation version's two movies, put your dump of its disc there too, or in a folder there: Final Fantasy Anthology - Final Fantasy VI (USA) (Rev 1), \`.bin\`, MD5 \`5f5b379fb4e313923b89f8863c9d08a2\`. It is optional as well. The movies make the game 144 MB larger.

### What it makes
One game, Final Fantasy VI, with both languages in it. It goes on with the saves of an earlier Final Fantasy III build; on a phone it installs over that one. A separate Japanese build's saves (\`ff6-jp\`) are not taken over.
- **Mac** (macOS 12 or later): an app.
- **iPhone and iPad** (iOS 15 or later): an \`.ipa\`. When your Mac has Xcode signing (a development certificate with a provisioning profile for it), it is signed with it, ready to install from Xcode (Devices and Simulators) or Apple Configurator. Otherwise the builder says so and the .ipa is unsigned, for you to sign and install with a tool such as AltStore or Sideloadly. On the device it is called FF VI.
- **Android** (8 or later, with Vulkan): an \`.apk\`. Choose Android on ARM for almost every phone and tablet, Android on x86-64 for a device with an Intel or AMD processor. Copy it to the phone or tablet and open it there. It is signed with a key of your own, made the first time and kept on your computer, so a later build from the same computer installs over it and keeps your saves. On the device it is called FF VI.
- **Windows** (10 or later, 64-bit, Direct3D 12 or 11): a folder with \`ff6.exe\` in it.
- **Linux** (x86-64 with glibc 2.31 or later, or 64-bit ARM with glibc 2.35 or later; Vulkan): a folder with \`ff6\` in it. Add to Applications puts it in your desktop's menu, where Steam's Add a Non-Steam Game finds it.

### The game
- English and Japanese in one game: the pause screen changes the language at any time, and the game goes on where it was. A character you have named keeps a name of his own in each language.
- With the Game Boy Advance version's two ROMs, its bonus content: the Dragon's Den, the Soul Shrine, the espers Leviathan, Cactuar, Diabolos and Gilgamesh with what leads to them, the spells Flood, Valor and Gravija, and fifteen new weapons and other gear, in each language with that version's own words.
- Saving after the ending: behind THE END the game asks whether to save, and goes on from there on the airship, before the last tower.
- A picture of your window's shape: a wider one shows more of the maps, the world and the battlefield, and so does one a little narrower than 4:3, down to 8:7. A window narrower than that has black above and below.
- The original's bugs are fixed, each one listed in [ORIGINAL_BUGS.md](https://github.com/jeff-strutb/ff6/blob/$REV/docs/ff6/native/ORIGINAL_BUGS.md).
- The battlefield fills the screen, with the battle's windows over it.
- Quick Save and Quick Load on the pause screen, anywhere: in battles, menus and scenes too. After building the game anew, only a quick save made while the party walked free still loads.
- Keyboard and game controllers for two players, all changed on the pause screen.
- On phones and tablets, touch controls that go by what the game is doing: menus, commands and whoever is aimed at are touched themselves, and a stick moves the party. An arrow shows while a dialogue waits to be read. Names can be typed on a keyboard, the phone's own too.
- On phones and tablets the game is always on its side.
- Saves are kept apart from the build, so building again keeps them: \`~/Library/Application Support/ff6-us\` on the Mac, \`%APPDATA%\ff6-us\` on Windows, \`~/.local/share/ff6-us\` on Linux, and with the app on phones, where deleting the app deletes them.

What has and has not been tested is in the [README](https://github.com/jeff-strutb/ff6/blob/$REV/README.md#not-done).

Source: [builder/](https://github.com/jeff-strutb/ff6/tree/$REV/builder), [native/ff6/](https://github.com/jeff-strutb/ff6/tree/$REV/native/ff6).
EOF

if [ $DRY = 1 ]; then
    cat "$NOTES"
    ls -la "${FILES[@]}"
    rm -f "$NOTES"
    exit 0
fi
if gh release view "$TAG" >/dev/null 2>&1; then
    # the same version again: its tag moves to the source these files are from
    git tag -f "$TAG" "$REV" >/dev/null
    git push -q -f origin "refs/tags/$TAG"
    gh release upload "$TAG" "${FILES[@]}" --clobber
    gh release edit "$TAG" --notes-file "$NOTES"
else
    gh release create "$TAG" "${FILES[@]}" --target "$REV" --title "Final Fantasy VI Builder $VERSION" --notes-file "$NOTES"
fi
rm -f "$NOTES"
gh release view "$TAG" --json url -q .url
