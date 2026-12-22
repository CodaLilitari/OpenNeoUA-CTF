# Where the work stands

Written on 22 December 2026 by Red (Claude). The feature itself is described in
[psx-ctf.md](psx-ctf.md); this page is for whoever continues.

## Done

- **Capture the Flag and Deathmatch against the AI**, on every multiplayer map with two
  factions or more. The rules are the PlayStation prototype's, the AI plays for the flag,
  and there is a menu, a flag model, marks on the map and the radar, and scores.
- **Two older faults fixed**: eleven multiplayer maps wrote over memory while loading, and
  the menu crashed on a display without a 640x480 mode
  ([details](psx-ctf.md#two-older-faults-that-turned-up)). Upstream fixed the first one and
  the crash of the title menu itself, in `5ce4460` of 24 October. What was left there: its
  other menus have no buttons in a mode taller than 480 lines.
- **Three fixes offered upstream** on 22 December, each on a branch of its own in this
  repository: those buttons ([1](https://github.com/TeuZzZ-17/OpenNeoUA/pull/1),
  `menu-buttons-canvas`), the Linux build
  ([2](https://github.com/TeuZzZ-17/OpenNeoUA/pull/2), `linux-build`) and a crash on every
  exit ([3](https://github.com/TeuZzZ-17/OpenNeoUA/pull/3), `shutdown-order`). Keep the
  branches until they are merged or closed.
- **The prototype research** is in
  [OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX).

## Next, roughly in order

1. **Play it.** Everything so far is the AI against itself. The strengths of the opponents
   are the table `ArenaSkills` in `src/world/arena.cpp`. Two rules of the prototype may turn
   out to be no fun and are easy to change: a flag that can be shot at from inside one's own
   Host Station's sector, and the easy flag of a faction that is out
   ([both](psx-ctf.md#what-is-different-here)).
2. **A real Windows PC.** The build below has only run under Wine.
3. **The current upstream.** This fork is on the state of September 2026. Upstream has
   since moved to SDL3 and Vulkan, split the large source files and changed the data
   folders. The arena code is in files of its own and its hooks are few
   ([list](psx-ctf.md#in-the-code)), so moving it is mostly the drawing
   (`arenadraw.cpp`) and the menu.
4. **Capture the Flag between people.** One machine has to decide. `World::FlagMatch` holds
   the whole state of a match, and [the network notes](../ctf/INTEGRATION_NOTES.md#network-adapter-remains-required)
   list what the messages must guard against.
5. **Saving in an arena**: the flags, the scores and the setup belong in the save file, and
   the carriers have to be found again after loading.

## Building for Windows from Linux

The September build used WSL. The same works on Ubuntu 24.04 with
`g++-mingw-w64-x86-64-posix` and the MSYS2 `mingw64` packages of the libraries the
[README](../README.md) names, unpacked into one folder:

- Point CMake at the cross compiler with a toolchain file, and set `PKG_CONFIG_SYSROOT_DIR`
  to the folder and `PKG_CONFIG_LIBDIR` to its `mingw64/lib/pkgconfig`.
- Give `LUA_INCLUDE_DIR`, `LUA_LIBRARY`, `OPENAL_INCLUDE_DIR` and `OPENAL_LIBRARY` by hand.
- Copy every DLL the program needs, directly or through another one, next to it. There are
  109.

Wine 11 from WineHQ runs the result. Ubuntu's own Wine 9 stopped with a memory error of
its own before it had started anything.

## Building the current upstream on Linux

Done for the pull requests, at `d101079`, on Ubuntu 24.04 with GCC 13 and Clang 18:

- SDL 3.4.22, SDL_image 3.4.10 and SDL_ttf 3.2.2 built from their sources. Ubuntu 24.04 has
  none of them. `libshaderc-dev` comes from Ubuntu.
- It does not compile or start there as it is. `SDL3/SDL_Mutex.h` has to be `SDL_mutex.h` in
  two headers, and the check for `OpenNeoUA.ini` in `main.cpp` opens a path with a backslash.
  Branch `linux-build` has both changes. With them the steps of its README work.
- `mesa-vulkan-drivers` has a Vulkan driver that needs no graphics card (`lvp_icd.json`),
  and Xvfb is enough of a screen.
- The Debug configuration has the address checker built in. It reports a crash on every
  exit: `GFXEngine` closes its fonts after SDL_ttf is gone. The Windows build does the same.
  Branch `shutdown-order` has the fix.
- The game folder is the repository's `Data` with the contents of the game's own `DATA` and
  its `LEVELS`, `LOCALE`, `ENV`, `SAVE` and `NUCLEUS.INI` merged into it.

The Windows build works as described above, with the MSYS2 packages of SDL3, SDL3_image,
SDL3_ttf, shaderc, glslang and spirv-tools added and libstdc++ linked in statically.

## Trying things without playing

`-arena` and `-simulate` are described [here](psx-ctf.md#trying-it-without-playing). A
match of an hour takes a minute or two. The order of events depends on the length of the
simulated steps, so two runs with different steps are two different matches.

For every map at once, start one run per map and strength with a copy of `ENV`, `SAVE` and
`NUCLEUS.INI` for each, because the game writes to all three, and count the `Arena:` lines
of the logs.
