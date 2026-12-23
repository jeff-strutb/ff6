#!/bin/sh
# package/readme.sh: README.txt for the game's folder on Windows and Linux, to standard output.
#
#   package/readme.sh PRODUCT SAVES NEEDS
cat <<EOF
$1

$3
It opens in full screen; Alt+Enter or F11 switches to a window and back.

                          Keyboard      Controller
  Move                    arrows        d-pad or left stick
  Confirm, talk           X             bottom button
  Cancel, get off         Z             right button
  Main menu               S             top button
  Switch party            A             left button
  Previous, next page     Q, W          shoulder buttons (both held: flee)
  Mini-map                Tab           View, Create, -
  Pause                   Return, Esc   Menu, Options, +

The pause screen shows the keys and buttons of both players and changes them. It also changes the language, English or
Japanese, at any time.

Saved games and settings are in $2, not in this folder: a new build keeps them.
EOF
