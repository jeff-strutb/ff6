#!/bin/sh
# package/linux.sh: what goes beside the game in its folder on Linux: a desktop entry, and install.sh, which puts it in
# the desktop's menu.
#
#   package/linux.sh FOLDER ID PRODUCT           (ID: the game's own, which its window has too)
set -e
DIR=$1 ID=$2 PRODUCT=$3
cat > "$DIR/$ID.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=$PRODUCT
Exec=ff6
Icon=applications-games
Categories=Game;RolePlaying;
StartupWMClass=$ID
Terminal=false
EOF
cat > "$DIR/install.sh" <<'EOF'
#!/bin/sh
# Puts the game in the desktop's menu, run from where this folder is now.
set -e
D=$(cd "$(dirname "$0")" && pwd)
A=${XDG_DATA_HOME:-$HOME/.local/share}/applications
mkdir -p "$A"
for f in "$D"/ff6-*.desktop; do
    while IFS= read -r line; do
        case $line in
            Exec=*) printf 'Exec="%s"\n' "$D/ff6" ;;
            Icon=*) printf 'Icon=%s\n' "$D/icon.png" ;;
            *) printf '%s\n' "$line" ;;
        esac
    done < "$f" > "$A/$(basename "$f")"
    echo "installed $A/$(basename "$f")"
done
EOF
chmod 755 "$DIR/install.sh"
