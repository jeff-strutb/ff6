# Final Fantasy VI Builder

A native app for macOS, Windows and Linux that builds the native game (`native/ff6`) from the player's own
copies of its two cartridges, the American and the Japanese one: one game, with both languages in it. Nothing here ships game data.

| The builder on | builds for |
|---|---|
| macOS | the Mac (`.app`), iPhone and iPad (`.ipa`), Android (`.apk`) |
| Windows | Windows (a folder), Android |
| Linux | Linux (a folder), Android |

1. What to build for.
2. The two ROMs and the folder to build into: the No-Intro dumps of Final Fantasy III (USA) (Rev 1), for
   English, and of Final Fantasy VI (Japan), for Japanese, `.sfc`, or `.smc` with a copier's header. The
   builder shows the MD5s it expects and the files' own, and builds only when both match.
   With the two ROMs of the Game Boy Advance version, Final Fantasy VI Advance (USA) and (Japan), `.gba`, in
   the folder of the American ROM, that version's bonus content goes in as well
   ([PLAN.md](../docs/ff6/native/PLAN.md), section 10). The page says whether they were found.
3. The build: the code ships inside the builder; the data comes from the ROMs. It takes seconds.
4. The result, or the reason the build stopped.

## How it works

- **The payload** is the game, compiled for each system with `-DFF6_DATA=OFF`, and what `package/` puts around
  it: the plists, the Android manifest, the desktop entry and the README files.
- **The data** (`game.dat`) is made by the converter in `src/core/convert/`, which is
  `native/ff6/tools/convert.py` in C: the player needs no Python. `build.sh` compares the two byte for byte,
  without the bonus content and with it, and the builder itself refuses a result that has not the known MD5.
  The data is the same on every system. The ROMs' code is not used.
- **Android** needs no SDK and no Java on the player's machine: `apk.c` puts the data into the ready-made
  package (`assets/game.dat`, stored and aligned, so the game reads it where it lies) and `sign.c` signs
  it (APK Signature Scheme v2, ECDSA P-256). The key is the player's own. It is made the first time and
  kept as `android-signing.key` in the builder's folder: `~/Library/Application Support/Final Fantasy VI
  Builder`, `%APPDATA%\Final Fantasy VI Builder` or `~/.local/share/Final Fantasy VI Builder`. Android
  installs an update over an app only when both have the same key, so losing it means removing the app, and
  its saves, before the next install.
- **iPhone and iPad:** `ios_sign.sh` looks for the player's Xcode signing (a certificate with a profile for
  it) and signs with it. Without one the `.ipa` is unsigned, for a tool that signs it, and the builder says so.
- **The name** is Final Fantasy VI. The app's identifier (`com.strutb.finalfantasyiii`) and the folder of the
  saves (`ff6-us`) are the earlier American build's, so its saves go on.
- **The build** is made in a hidden folder beside its destination and moved into place when it is complete.
  An earlier build is replaced only when it has this builder's marker, `.ff6-builder` (`assets/ff6-builder.txt`
  in an `.apk`), and comes back when the new one cannot take its place. Saves are never in the build.

## Layout

| path | what |
|---|---|
| `VERSION` | the version of the builder and of the games it makes |
| `src/core/` | portable C: MD5, files and programs (`util.c`), the build (`build.c`), the Android package (`apk.c`) and its signature (`sign.c`) |
| `src/core/convert/` | the cartridges' data into the game's own form |
| `src/mac/` | the AppKit front end, its Info.plist, and `ios_sign.sh` |
| `src/win/` | the Win32 front end, its manifest and resources |
| `src/linux/` | the GTK 3 front end |
| `package/` | what goes around the game on each system |
| `tools/convert_main.c` | the converter by itself, for the comparison |
| `build.sh` | builds the three downloads into `build/builder/dist/` |
| `release.sh` | builds and publishes them as a GitHub release |
| `check_payload.py` | proves that the payload holds none of the cartridge's data |

## Building

```sh
builder/build.sh                 # all three, from HEAD; or name some: macos windows linux
REV=work builder/build.sh macos  # from the files as they are, to try: release.sh refuses it
builder/release.sh --dry-run     # the release notes and the files, nothing published
builder/release.sh               # tag vVERSION at HEAD (already pushed) and publish
```

It runs on a Mac, and builds from a commit (`REV`, default HEAD) and not from the files being worked on. The
head of `build.sh` says what it needs. The icon is the game's (`native/ff6/icon/`).

The macOS builder and game are universal (macOS 12 or later). Windows is x64 (10 or later); its game has no
run-ahead, which needs a compiler that can lay the game's state together (`native/ff6/CMakeLists.txt`). Linux
is x86-64 with glibc 2.31 or later; there is no arm64 Linux build.

## Without a hand on it

Every front end takes `--target`, `--dest DIR`, `--rom-us FILE`, `--rom-jp FILE` and `--build`, which starts the build:

| | `--target` | when the build is done |
|---|---|---|
| macOS | `mac`, `ios`, `android` | it quits, 0 on success |
| Windows | `windows`, `android` | it quits, 0 on success, its result in `builder-result.txt` beside it |
| Linux | `linux`, `android` | with `--cli` in place of `--build` there is no window: it prints what it does and exits, 0 on success |

`RB_SNAPSHOT=DIR` makes the macOS app write each page it shows to DIR as a PNG.
