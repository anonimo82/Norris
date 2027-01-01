<div align="center">
<!-- Add ChuGL logo -->
<!-- <img align="left" style="width:260px" src="https://github.com/raysan5/raylib/blob/master/logo/raylib_logo_animation.gif" width="288px"> -->

![logo](images/chugl-glogo2023g.png)

## ChuGL =&gt; ChucK Graphics Library

</div> <!-- end center -->

<p align="justify">
ChuGL (sounds like "chuckle"; rhymes with "juggle") is a unified audiovisual programming framework built into the <a target="_blank" href="https://chuck.stanford.edu/">ChucK programming language</a>. It combines ChucK's <b>strongly-timed, concurrent programming model</b> and <b>real-time audio synthesis</b> capabilities with a <b>hardware-accelerated 3D graphics engine and API</b>. At its core is a scenegraph architecture that provides <b>low-latency, high performance audiovisual synchronization at frame-level accuracy</b>.

ChuGL was created by <a href="https://ccrma.stanford.edu/~azaday/">Andrew Zhu Aday</a> and <a href="https://ccrma.stanford.edu/~ge/">Ge Wang</a>, with support from the <a  href="https://chuck.stanford.edu/doc/authors.html">ChucK Team</a>, and benefitted from prior prototypes of ChuGL and GLucK, respectively by Spencer Salazar and Philip Davidson.
</p>

___

**ChuGL v0.1.0** (alpha) — [**ChuGL API 
Reference**](https://chuck.stanford.edu/chugl/api/)
• [**ChuGL Examples**](https://chuck.stanford.edu/chugl/examples/)
• [**ChuGL Tutorial**](https://chuck.stanford.edu/chugl/doc/tutorial.html)

___

## Installing ChuGL
To install ChuGL as a pre-built chugin (ChuGL.chug), visit the [ChuGL homepage](https://chuck.stanford.edu/chugl/) for download and installation instructions.

## Building ChuGL
Build the ChuGL source included in Norris. Install the GLFW development
dependencies and a toolchain-compatible wgpu-native 22.1.0.5 library. On Linux,
the following commands configure an X11 build from the Norris root:

```sh
cmake -S ChuGL/src -B build/chugl -DGLFW_BUILD_WAYLAND=OFF
cmake --build build/chugl --config Release
```

On Windows and macOS, omit the GLFW Wayland option and use the generator for
your toolchain. Pass `-DCHUGL_WEBGPU_LIBRARY=/path/to/library` if CMake needs the
location of the installed library. The resulting `ChuGL.chug` can be loaded by
the ChucK executable built from this repository.

## Running ChuGL

**Note:** Currently ChuGL only supports command-line chuck. MiniAudicle support to come soon. 

You can run commandline ChucK with the option `--chugin-probe` to check which chugins are found and properly loaded.

### Minimal Example

If the chugin is properly loaded, running the following example via commandline chuck will open a blank window. Press `esc` to exit. 

```cpp
while (true) { GG.nextFrame() => now; }
```

Congrats, you now have ChuGL properly installed!

## Learning Resouces

- [API Reference](https://chuck.stanford.edu/chugl/api/)
- [Examples](https://chuck.stanford.edu/chugl/examples/)
- [ChuGL Tutorial](https://chuck.stanford.edu/chugl/doc/tutorial.html)
