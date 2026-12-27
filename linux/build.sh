#!/bin/sh
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
if [ -n "${1:-}" ]; then
    cmake -S "$here" -B "$here/build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$1"
else
    cmake -S "$here" -B "$here/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
fi
cmake --build "$here/build"
if [ -n "${1:-}" ]; then
    cmake --install "$here/build"
fi
