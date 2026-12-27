#!/bin/sh
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
prefix="$HOME/.local"
bin="$prefix/bin/catcursor"
mkdir -p "$prefix/bin" "$prefix/share/applications" "$prefix/share/icons/hicolor"
rm -f "$bin"
"$here/build.sh" "$prefix"
"$bin" --icons "$prefix/share/icons/hicolor"
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$prefix/share/applications" >/dev/null 2>&1 || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1 && [ -f "$prefix/share/icons/hicolor/index.theme" ]; then
    gtk-update-icon-cache -q -t "$prefix/share/icons/hicolor" >/dev/null 2>&1 || true
fi
echo "Installed to $bin. Find \"Cat Cursor\" in the applications menu, or run: catcursor"
if pgrep -x catcursor >/dev/null 2>&1; then
    echo "Cat Cursor is still running: quit it from the settings window and start it again."
fi
