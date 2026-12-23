# Building and packaging on Windows

The short way is `OpenNeoUA_Tools.bat`, see the
[README](../README.md#windows-msys2-mingw64--python-310). This page is about the script of
this fork, which also runs the tests and makes a package. It works in the MSYS2 **UCRT64**
shell:

```sh
P=mingw-w64-ucrt-x86_64
pacman -S --needed $P-toolchain $P-clang $P-lld $P-cmake $P-ninja $P-pkgconf $P-python \
  $P-sdl3 $P-sdl3-image $P-sdl3-ttf $P-shaderc $P-openal $P-libvorbis $P-ffmpeg $P-lua
bash tools/windows/build.sh /c/OpenNeoUA-Build-Lab/windows
```

The README still names the packages of MINGW64. MSYS2 is
[phasing that environment out](https://www.msys2.org/news/) and no longer has all of them: on
23 December 2026 `sdl3-image`, `sdl3-ttf` and `lua` were gone. Where they are installed
already, everything works there too.

The folder has to be outside of the checkout. `package/OpenNeoUA-windows-x86_64.zip` in it is
a clean checkout with `OpenNeoUA.exe`, `bin/OpenNeoUA_Engine.exe` and every DLL the engine
needs, and `BUILD-INFO.json` with the hashes. Add the original game's data as the
[README](../README.md#quick-start-setting-up-your-game-data) says.

The workflow **Windows build and source package** does the same on GitHub. It is started by
hand and keeps its package for fourteen days.

## From Linux

The same program can be built on Linux:

- `g++-mingw-w64-x86-64-posix`, and MSYS2's MINGW64 packages of the same names unpacked into
  one folder. That compiler does not go with the UCRT64 ones.
- A CMake toolchain file with the cross compiler; `PKG_CONFIG_SYSROOT_DIR` set to that folder
  and `PKG_CONFIG_LIBDIR` to its `mingw64/lib/pkgconfig`; `LUA_INCLUDE_DIR`, `LUA_LIBRARY`,
  `OPENAL_INCLUDE_DIR` and `OPENAL_LIBRARY` by hand.
- libstdc++ linked in statically, and every DLL the program needs next to it, directly or
  through another one.

Wine 11 from WineHQ runs the result. Ubuntu's own Wine 9 stopped with a memory error of its
own before it had started anything.
