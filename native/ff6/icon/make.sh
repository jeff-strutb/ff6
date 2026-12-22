#!/bin/bash
# Makes icon.png, which has the rounded shape and the margin of a computer's icons, from icon_phone.png, which fills
# its square, as phones cut an icon to their own shape. Needs rsvg-convert (librsvg).
set -euo pipefail
cd "$(dirname "$0")"
{
    printf '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 1024 1024">'
    printf '<clipPath id="tile"><rect x="100" y="100" width="824" height="824" rx="185"/></clipPath>'
    printf '<image x="100" y="100" width="824" height="824" clip-path="url(#tile)" xlink:href="data:image/png;base64,'
    base64 < icon_phone.png | tr -d '\n'
    # (a thin edge: the picture is white at the top, and so are many desktops)
    printf '"/><rect x="101" y="101" width="822" height="822" rx="184" fill="none" stroke="#000" stroke-opacity=".18" stroke-width="2"/></svg>'
} | rsvg-convert --unlimited -w 1024 -h 1024 -o icon.png
