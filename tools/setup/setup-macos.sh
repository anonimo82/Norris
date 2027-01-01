#!/usr/bin/env bash
set -euo pipefail

if [[ $(uname -s) != Darwin ]]; then
    printf '%s\n' 'This script requires macOS.' >&2
    exit 1
fi
if ! xcode-select -p >/dev/null 2>&1 || ! xcrun --find clang >/dev/null 2>&1; then
    xcode-select --install
    printf '%s\n' 'Complete the Apple Command Line Tools installation and rerun this script.'
    exit 1
fi

if command -v brew >/dev/null; then
    brew_exe=$(command -v brew)
elif [[ -x /opt/homebrew/bin/brew ]]; then
    brew_exe=/opt/homebrew/bin/brew
elif [[ -x /usr/local/bin/brew ]]; then
    brew_exe=/usr/local/bin/brew
else
    temporary=$(mktemp "${TMPDIR:-/tmp}/norris-brew.XXXXXXXX")
    trap 'rm -f -- "$temporary"' EXIT
    curl -fsSL --retry 2 -o "$temporary" https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh
    /bin/bash "$temporary"
    if [[ $(uname -m) == arm64 ]]; then
        brew_exe=/opt/homebrew/bin/brew
    else
        brew_exe=/usr/local/bin/brew
    fi
fi

"$brew_exe" install cmake ninja pkgconf qtbase bison flex python ffmpeg \
    imagemagick librsvg cairo assimp libsndfile pango glib libpng jpeg-turbo \
    webp zlib libxml2 minizip sqlite openexr
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
bash "$here/install-wgpu.sh"
printf 'Initialize Homebrew in the build shell with: eval "$(%s shellenv)"\n' "$brew_exe"
printf 'For the multimedia build, use: export PKG_CONFIG_PATH="%s/lib/pkgconfig:%s/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"\n' \
    "$("$brew_exe" --prefix libxml2)" "$("$brew_exe" --prefix zlib)"
