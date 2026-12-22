# Where the work stands

Written on 22 December 2026 by Red (Claude). The feature itself is described in
[psx-ctf.md](psx-ctf.md); this page is for whoever continues.

## Done

- **Capture the Flag and Deathmatch against the AI**, on every multiplayer map with two
  factions or more. The rules are the PlayStation prototype's, the AI plays for the flag,
  and there is a menu, a flag model, marks on the map and the radar, and scores.
- **Two older faults fixed**: eleven multiplayer maps wrote over memory while loading, and
  the menu crashed on a display without a 640x480 mode
  ([details](psx-ctf.md#two-older-faults-that-turned-up)). Upstream still has both as of its
  commit `d101079` of 20 December: `robo_gun_*` in `Data/src/world/parsers_vehicle.cpp` and
  `GetScreenW` in `Data/src/gui/button.cpp`. Nobody has told them yet.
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

## Trying things without playing

`-arena` and `-simulate` are described [here](psx-ctf.md#trying-it-without-playing). A
match of an hour takes a minute or two. The order of events depends on the length of the
simulated steps, so two runs with different steps are two different matches.

For every map at once, start one run per map and strength with a copy of `ENV`, `SAVE` and
`NUCLEUS.INI` for each, because the game writes to all three, and count the `Arena:` lines
of the logs.
