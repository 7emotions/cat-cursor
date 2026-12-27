#!/bin/sh
set -eu
prefix="$HOME/.local"
if [ -x "$prefix/bin/catcursor" ]; then
    "$prefix/bin/catcursor" --restore-pointer >/dev/null 2>&1 || true
fi
rm -f "$prefix/bin/catcursor"
rm -f "$prefix/share/applications/catcursor.desktop"
rm -f "$prefix/share/icons/hicolor"/*/apps/catcursor.png
rm -f "${XDG_CONFIG_HOME:-$HOME/.config}/autostart/catcursor.desktop"
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$prefix/share/applications" >/dev/null 2>&1 || true
fi
echo "Removed Cat Cursor. Settings and custom styles stay in ${XDG_CONFIG_HOME:-$HOME/.config}/catcursor"
