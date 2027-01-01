# Linux ALSA build and smoke tests

Run the commands below from the repository root in Bash. Use a clean source
tree for the first build, especially if you previously built another audio
backend in `src`. The script uses two parallel jobs by default. Set `JOBS`
to change this. It installs no system packages.

## Prerequisites

The following packages cover the build tested on a Debian 13 derivative.
Check the [library version requirements](README.md) with `pkg-config`.
The Full suite also needs permission to open local loopback sockets.

```bash
sudo apt install build-essential git cmake pkg-config flex bison python3 ffmpeg \
  libasound2-dev libsndfile1-dev libmagickwand-dev librsvg2-dev libcairo2-dev \
  libassimp-dev libpango1.0-dev libglib2.0-dev libavformat-dev libavcodec-dev \
  libavutil-dev libswscale-dev libswresample-dev libavdevice-dev libpng-dev \
  libjpeg-dev libwebp-dev libxml2-dev libminizip-dev zlib1g-dev libsqlite3-dev \
  libopenexr-dev libosmesa6-dev libgl-dev libx11-dev fontconfig fonts-liberation
```

MidiFile is included. Install libxml2 2.13 or newer for the native modules.
Manifold 3.4 or newer enables optional solid Boolean operations. Set
`CHUCK_DEPS_PREFIX` to use a private installation prefix other than
`$HOME/.local/chuck-deps`. The script searches its `lib/pkgconfig` and `lib`
directories.

## Run the suites

```bash
tools/multimedia/build-and-test-linux.sh --mode Full
```

The script builds `src/chuck`, installs modules under
`build/multimedia-linux/install/chugins`, probes them and runs Python unit
tests before the native suites. It passes options to `run_smoke_tests.py`.
Use `--mode Local` for the local manifest or `--group text-paragraph-flow
--group video-frame-graphics` for targeted diagnostics. State is kept in
`build/multimedia-linux/state.json`. Check the exit status and the final
`MULTIMEDIA SUMMARY`. A timeout in the OSC test can indicate blocked UDP
loopback traffic.

The test process uses Fontconfig to map generic Sans to Liberation Sans for
fixed-height text frames. System settings stay unchanged. For interactive use
with the same modules, run the following in a shell with the repository as
the working directory.

```bash
export LD_LIBRARY_PATH="${CHUCK_DEPS_PREFIX:-$HOME/.local/chuck-deps}/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export CHUCK_IMPORT_PATH_SYSTEM="$PWD/build/multimedia-linux/install/chugins"
src/chuck --silent --chugin-probe
```

## Optional ChuGL model checks

Use the ChuGL source inside Norris. The Linux smoke build uses X11. Install
the GLFW development dependencies, a Vulkan driver and wgpu-native 22.1.0.5:

```bash
sudo apt install libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libv4l-dev
CHUGL_SOURCE_DIR="$PWD/ChuGL" tools/multimedia/build-and-test-linux.sh --mode Full
```

If wgpu-native is installed outside CMake's library search paths, configure
ChuGL separately with `-DCHUGL_WEBGPU_LIBRARY=/path/to/library` as shown in the
[ChuGL build instructions](../../ChuGL/README.md). Export `CHUGL_CHUGIN_DIR`
pointing to the directory containing the resulting `ChuGL.chug`. The model
groups report each extra probe separately. A failed probe fails the suite.
The native summary excludes those extra checks.
