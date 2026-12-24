# Where the work stands

Written on 22 and 23 December 2026 by Red (Claude) for whoever continues. What the fork can do is
in the [README](../README.md), what was tested in [Tests](validation-status.md).

## Done

- **The fork is on the current engine.** Everything of the six-faction fork
  ([openneoua-sixfactions](https://github.com/CodaLilitari/openneoua-sixfactions)) and of the
  earlier state of this repository now sits on TeuZzZ's version of 20 December 2026
  (`d101079`): SDL3 and Vulkan, the new folder layout, the split source files. The two old
  histories are merged, so nothing is lost. The Skynet mod is not part of this.
- **The new voices have a switch**: *Faction Voices* in the Options, `game.faction_voices` in
  `Data/OpenNeoUA.ini`. They are on by default.
- **New bots.** `-bot Ghorkov:hard -join ADDRESS` is all it takes: a bot finds its way through
  the lobby itself, plays in a small minimized window, and leaves when the match is over. Its
  Host Station follows rules that won when the computer played both sides
  ([which, and the numbers](bots-and-forks.md)). The earlier bot, which planned with the
  what-if model, was behind it on every map we tried and is gone.
- **Two faults of network games.** A frame longer than a quarter of a second no longer throws
  units out of the world, which ended the game, and the clocks of all players run at the same
  speed now. The first is offered upstream too, the second only described there.
- **The menu can show the pictures of the PlayStation version.** A tool takes them from a
  prototype disc, because they cannot be in this repository
  ([how](playstation-menus.md)). Without them nothing changes, not even the options page.
- **Building and packaging** follow the new layout, on Linux ([how](linux-build.md)) and on
  Windows ([how](windows-build.md)).

## Offered upstream

Every part that is useful without the rest has a branch of its own in this repository, cut
from TeuZzZ's `main`. Keep the branches until their pull requests are merged or closed.

| Branch | What |
|---|---|
| `menu-buttons-canvas` | Menu buttons in modes taller than 480 lines ([1](https://github.com/TeuZzZ-17/OpenNeoUA/pull/1)) |
| `linux-build` | It builds and starts on Linux again ([2](https://github.com/TeuZzZ-17/OpenNeoUA/pull/2)) |
| `shutdown-order` | The crash on every exit ([3](https://github.com/TeuZzZ-17/OpenNeoUA/pull/3)) |
| `netcode` | Network games: the faults, the version check, the reasons for a failed join ([4](https://github.com/TeuZzZ-17/OpenNeoUA/pull/4)) |
| `six-factions-mp` | Six players, Black Sect and Sulgogars. Contains `netcode` ([5](https://github.com/TeuZzZ-17/OpenNeoUA/pull/5)) |
| `arena` | The multiplayer maps against the AI, Deathmatch ([7](https://github.com/TeuZzZ-17/OpenNeoUA/pull/7)) |
| `capture-the-flag` | Capture the Flag. Contains `arena` ([8](https://github.com/TeuZzZ-17/OpenNeoUA/pull/8)) |
| `squad-escape` | Squads that have fled stay away until they have half of their energy ([6](https://github.com/TeuZzZ-17/OpenNeoUA/pull/6)) |
| `faction-voices` | Voices for four factions in network games ([9](https://github.com/TeuZzZ-17/OpenNeoUA/pull/9)) |
| `bots` | Bots for network games ([10](https://github.com/TeuZzZ-17/OpenNeoUA/pull/10)) |

*Allow edits by maintainers* is off in all of them. This repository has workflows now, and
with them GitHub would give away access to its secrets together with the branch.

They can be merged in any order. Those that contain another one say so in their text.

Not offered: the interface for AI agents, ENet as a second transport, the map tool, the
PlayStation menus, the scripts for packages and live tests. They depend on more of this fork,
or are a matter of taste. TeuZzZ can of course have any of them.

### When one of them is merged

Merge his `main` into ours. The branches are already part of our history, so what he takes
unchanged does not conflict. If he squashes one while merging, git does not know that it is
part of ours; then keep our side of the files where only that branch is new. Two things need
a look:

- **The numbers of the texts.** They come from the order in `Data/src/locale/strid.h`. Every
  branch has its texts at a place of its own there. After a merge run
  `python3 tools/check_texts.py`; it says which numbers do not fit any more.
- **`ProtoVer` in `Data/src/world/net_protocol.h`.** His number and ours count separately,
  because our handshake also has another name (`ServiceId`). Raise ours with every change of
  a message.

A branch that is still open and conflicts after such a merge is rebased onto his new `main`.
Among themselves the branches do not conflict.

## Next, roughly in order

1. **Play it.** Everything so far is the AI against itself and test matches on one computer.
   The strengths of the opponents are the table `ArenaSkills` in
   `Data/src/game/yw_arena.cpp`, those of the bots `BotSkills` in `Data/src/game/yw_bot.cpp`.
   Two rules of the prototype may turn out to be no fun and are easy to change: a flag that
   can be shot at from inside one's own Host Station's sector, and the easy flag of a faction
   that is out ([both](psx-ctf.md#what-is-different-here)).
2. **A real Windows PC**, and a network game between two houses.
3. **The bots.** `normal` is almost as strong as `hard` (46 to 54 % one against one) and
   should be slower; [this tool](../tools/bot-duels/README.md) compares them. A button in the lobby that starts a bot on this computer is missing. The
   arenas still have the AI of the campaign; `_roboSkilled` gives their stations what the bots
   know, but then they need less energy at the start than now.
4. **Capture the Flag between people.** One machine has to decide. `World::FlagMatch` holds
   the whole state of a match, and
   [the network notes](../ctf/INTEGRATION_NOTES.md#network-adapter-remains-required) list what
   the messages must guard against.
5. **Saving in an arena**: the flags, the scores and the setup belong in the save file, and
   the carriers have to be found again after loading.
6. **Changing the map in the lobby.** The host's button for it has been switched off since
   the first multiplayer version of 2020 (`v410.butID = 1205` in `yw_shell_input.cpp`). The
   messages for it exist. Nobody has tried it here.
7. **Coming back into a match** after a lost connection. The network library can do it, the
   game cannot ([review](rejoin-design-review.md)).

## Tests

- `tests/`: C++ and Python tests that do not need the game.
  `cmake -S tests -B BUILD && cmake --build BUILD && ctest --test-dir BUILD`, on Linux with
  `xvfb-run -a` in front of `ctest` because of one hidden window. Each `tests/test_*.py` runs
  on its own with `python3`.
- `Data/src/world/tests`: TeuZzZ's own tests, which link the whole engine and want a game
  folder. `run_native_probe.py` runs them on Windows. Five of them came with our branches:
  `network_rules_test`, `network_session_test`, `flag_match_test`, `faction_voices_test` and
  `bot_test`.
- `tools/linux/live`: several copies of the game on one Linux computer without a graphics
  card, each on a screen of its own, joined into one match, with bots
  ([how](agent-control.md)).
- `bin/OpenNeoUA_Engine -arena LEVEL ctf hard -simulate 60` plays an hour in a few minutes
  ([more](psx-ctf.md#trying-it-without-playing)). For every map at once, start one run per map
  and strength with a copy of `Data/Env`, `Data/SAVE` and the two `ini` files for each,
  because the game writes to them, and count the `Arena:` lines of the logs.

## Good to know

- Ubuntu 24.04 has no SDL3. `tools/linux/sdl3.sh` builds it. `mesa-vulkan-drivers` has a
  Vulkan driver that needs no graphics card, and Xvfb is enough of a screen.
- The Windows version can be built on Linux with `g++-mingw-w64-x86-64-posix` and the MSYS2
  `mingw64` packages the README names, unpacked into one folder (three of them are gone from
  MSYS2 since; see [Windows](windows-build.md)). Point CMake at the cross
  compiler with a toolchain file, set `PKG_CONFIG_SYSROOT_DIR` to the folder and
  `PKG_CONFIG_LIBDIR` to its `mingw64/lib/pkgconfig`, and give the `LUA_*` and `OPENAL_*`
  paths by hand. Wine 11 from WineHQ runs the result. Ubuntu's own Wine 9 does not.
- The Debug configuration has the address checker built in.
- A network game writes its story to `Data/Env/ypa_log.txt`, in lines that begin with
  `netlog:`. "Haven't found vehicle ident" there means that two players' worlds have come
  apart.
