# Building and packaging on Windows

The short way is `OpenNeoUA_Tools.bat`, see the
[README](../README.md#windows-msys2-mingw64--python-310). This page is about the script of
this fork, which also runs the tests and makes a package. It works in the MSYS2 **MINGW64**
shell:

```sh
pacman -S --needed mingw-w64-x86_64-toolchain mingw-w64-x86_64-clang mingw-w64-x86_64-lld \
  mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-pkgconf \
  mingw-w64-x86_64-python mingw-w64-x86_64-sdl3 mingw-w64-x86_64-sdl3-image \
  mingw-w64-x86_64-sdl3-ttf mingw-w64-x86_64-shaderc mingw-w64-x86_64-openal \
  mingw-w64-x86_64-libvorbis mingw-w64-x86_64-ffmpeg mingw-w64-x86_64-lua
bash tools/windows/build.sh /c/OpenNeoUA-Build-Lab/windows
```

The folder has to be outside of the checkout. `package/OpenNeoUA-windows-x86_64.zip` in it is
a clean checkout with `OpenNeoUA.exe`, `bin/OpenNeoUA_Engine.exe` and every DLL the engine
needs, and `BUILD-INFO.json` with the hashes. Add the original game's data as the
[README](../README.md#quick-start-setting-up-your-game-data) says.

The workflow **Windows build and source package** does the same on GitHub. It is started by
hand and keeps its package for fourteen days.

## From Linux

The same program can be built on Linux:

- `g++-mingw-w64-x86-64-posix`, and the MSYS2 packages named above unpacked into one folder.
- A CMake toolchain file with the cross compiler; `PKG_CONFIG_SYSROOT_DIR` set to that folder
  and `PKG_CONFIG_LIBDIR` to its `mingw64/lib/pkgconfig`; `LUA_INCLUDE_DIR`, `LUA_LIBRARY`,
  `OPENAL_INCLUDE_DIR` and `OPENAL_LIBRARY` by hand.
- libstdc++ linked in statically, and every DLL the program needs next to it, directly or
  through another one.

Wine 11 from WineHQ runs the result. Ubuntu's own Wine 9 stopped with a memory error of its
own before it had started anything.
