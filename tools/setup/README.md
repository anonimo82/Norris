# Development setup

Run these commands from the Norris root. Setup installs development tools and
libraries. The five source trees are already in the checkout. Setup does not
run a project build.

| Platform | Command |
| --- | --- |
| Windows x64 | `powershell -ExecutionPolicy Bypass -File tools/multimedia/setup-windows.ps1` |
| macOS | `bash tools/setup/setup-macos.sh` |
| Debian-based Linux | `bash tools/setup/setup-debian.sh` |

## Windows x64

The setup uses MSYS2 UCRT64 for the native libraries, Qt, GCC, CMake and Ninja.
It also installs Visual Studio 2022 Build Tools with the v142 toolset for the
ChucK CLI when that toolset is absent. Windows may ask for administrator
approval or a restart. Supply `-SkipVisualStudio` if you provide a compatible
ChucK executable to [the build script](../multimedia/build-and-test.ps1).

## macOS

If Apple Command Line Tools are missing, setup opens Apple's installer. Run
setup again after it completes. Setup installs Homebrew if needed, then uses
it to install the build dependencies. Follow the printed shell instructions
to make Homebrew and its libxml2 and zlib visible to the build. Homebrew
availability depends on your macOS release and hardware.

## Debian-based Linux

This script supports Debian-derived systems using APT, including Sparky Linux.
Distributions using other package managers are currently unsupported.
`bash tools/setup/setup-debian.sh --dry-run` shows the APT install plan without
installing packages. The default profile uses ALSA and X11. For Wayland,
install the corresponding GLFW development dependencies.

If the system libxml2 is older than 2.13, setup builds libxml2 in the user
prefix used by the [Linux multimedia build](../multimedia/LINUX-TEST.md).
Set `CHUCK_DEPS_PREFIX` to change that prefix.

## ChuGL library

All three setup paths install a checksum-verified wgpu-native 22.1.0.5
library in `build/development/wgpu`. ChuGL's CMake build can locate it there.
GPU drivers are supplied by the operating system.
