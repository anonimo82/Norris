#!/usr/bin/env bash
set -euo pipefail

if [[ $(uname -s) != Linux || ! -r /etc/os-release ]]; then
    printf '%s\n' 'This setup supports Debian-based Linux distributions with apt.' >&2
    exit 1
fi
# os-release defines ID and ID_LIKE as shell-compatible assignments.
. /etc/os-release
case " ${ID:-} ${ID_LIKE:-} " in
    *" debian "*) ;;
    *)
        printf '%s\n' 'This setup supports Debian-based Linux distributions with apt only.' >&2
        exit 1
        ;;
esac
command -v apt-get >/dev/null

packages=(
    build-essential git curl ca-certificates cmake ninja-build pkg-config
    flex bison perl python3 ffmpeg qt6-base-dev qmake6 qt6-base-dev-tools
    libasound2-dev libsndfile1-dev libmagickwand-dev librsvg2-dev libcairo2-dev
    libassimp-dev libpango1.0-dev libglib2.0-dev libavformat-dev libavcodec-dev
    libavutil-dev libswscale-dev libswresample-dev libavdevice-dev libpng-dev
    libjpeg-dev libwebp-dev libxml2-dev libminizip-dev zlib1g-dev libsqlite3-dev
    libopenexr-dev libosmesa6-dev libgl-dev libx11-dev libxrandr-dev
    libxinerama-dev libxcursor-dev libxi-dev libv4l-dev fontconfig
    fonts-liberation xvfb xauth xz-utils
)
if [[ ${1:-} == --dry-run && $# == 1 ]]; then
    exec apt-get --simulate install "${packages[@]}"
fi
if [[ $# != 0 ]]; then
    printf 'Usage: %s [--dry-run]\n' "$0" >&2
    exit 2
fi
apt=(apt-get)
if (( EUID != 0 )); then apt=(sudo apt-get); fi
"${apt[@]}" update
"${apt[@]}" install -y "${packages[@]}"

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
prefix=${CHUCK_DEPS_PREFIX:-"$HOME/.local/chuck-deps"}
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
if ! pkg-config --atleast-version=2.13 libxml-2.0; then
    version=2.15.4
    sha=98087fd181d9070724f3fbc65c7377db03038eb92bd882374daff44940138821
    scratch=$(mktemp -d)
    trap 'rm -rf -- "$scratch"' EXIT
    file="$scratch/libxml2-$version.tar.xz"
    curl -fsSL --retry 2 -o "$file" "https://download.gnome.org/sources/libxml2/2.15/libxml2-$version.tar.xz"
    printf '%s  %s\n' "$sha" "$file" | sha256sum -c -
    tar -xf "$file" -C "$scratch"
    cmake -S "$scratch/libxml2-$version" -B "$scratch/build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" \
        -DCMAKE_INSTALL_LIBDIR=lib -DLIBXML2_WITH_PYTHON=OFF -DLIBXML2_WITH_TESTS=OFF
    cmake --build "$scratch/build" --parallel "${JOBS:-2}"
    cmake --install "$scratch/build"
fi
pkg-config --atleast-version=2.13 libxml-2.0
bash "$here/install-wgpu.sh"
printf '%s\n' 'Linux setup complete (ALSA and X11).'
