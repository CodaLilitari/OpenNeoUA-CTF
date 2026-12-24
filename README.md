# OpenNeoUA-CTF

A fork of **[TeuZzZ-17/OpenNeoUA](https://github.com/TeuZzZ-17/OpenNeoUA)**, the open-source
engine for *Urban Assault* (1998). It has everything of that version, on its state of
20 December 2026 (`d101079`), and adds these:

- **Capture the Flag and Deathmatch against the AI**, on every multiplayer map. *Arena* on
  the title screen opens the menu. The rules of Capture the Flag are those of the cancelled
  PlayStation version. → [Rules, code and tests](docs/psx-ctf.md)
- **Network games for up to six players**, with the Black Sect and the Sulgogars as fifth and
  sixth faction. They need maps with a Host Station for them; a tool makes two from your own
  copy of the game. → [Six players](docs/six-faction-multiplayer.md)
- **Network games that hold together better.** A host refuses other versions, a full lobby
  and a match that has started, and the game says why joining failed. Several faults that
  made the players' worlds drift apart are gone.
- **Bots** that join a network game like any other player.
  → [Bots](docs/bots-and-forks.md)
- **Voices for four factions** in network games: Black Sect, Sulgogars, Ghorkov and
  Taerkasten. *Faction Voices* in the Options switches them off, and `game.faction_voices`
  in `Data/OpenNeoUA.ini` does the same. → [How they were made](docs/faction-audio.md)
- **The menu pictures of the PlayStation version**, if you have one of its prototype discs.
  → [PlayStation menus](docs/playstation-menus.md)
- **An interface for AI agents** that want to look at the game and play it.
  → [Agent control](docs/agent-control.md)

**Not there yet:** Capture the Flag between people over the network, saving a game in an
arena, and an evening of play on a real Windows PC. What has been tested, and how, is in
[Tests](docs/validation-status.md). Whoever continues finds the state of the work in the
[handoff note](docs/handoff.md).

You need your own copy of the original game. Building and installing work as described
[below](#getting-openneoua), with this repository in place of the original one. There are
also scripts that build everything into one package, for
[Linux](docs/linux-build.md) and [Windows](docs/windows-build.md).

**Who made what.** The engine is the work of TeuZzZ-17, of Marisa-Chan (`UA_source`) and of
everybody who contributed to them; their history, licence and notices are all here. The
additions come from Andrei Kiralv and his AI collaborators: Coda (six players, prototype
research, the first rules module), Lily (review, maps, voices), a session of Muse Code (the
first version of the new netcode and of the bots) and Red (arenas, network faults, voices,
the move to the current engine). The parts that are useful to everybody are
[offered upstream](docs/handoff.md#offered-upstream).

- The research into the PlayStation prototypes: [OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX),
  and Coda's earlier [article and evidence](docs/psx-prototypes/README.md)
- [An independent rules module](ctf/README.md) for Capture the Flag with a snapshot format for
  the network. The game does not use it.

What follows is the README of the original project.

---

# OpenNeoUA

<img width="1280" height="800" alt="Screenshot 2026-12-10 012744" src="https://github.com/user-attachments/assets/f0447547-df89-4b98-a242-ff5c50139994" />

**OpenNeoUA** is an independent, open-source, non-commercial evolution of **Urban Assault** (derived from [Marisa-Chan/UA_source](https://github.com/Marisa-Chan/UA_source)).

Rather than just a bare source port, OpenNeoUA is shipped as a **unified game and modding suite**:
- **Evolved Engine (`bin/OpenNeoUA_Engine`):** SDL3 + Vulkan (`SDL_GPU`) renderer with dynamic point lights, real-time shadows, bloom, atmospheric filters, ground decals, terrain craters, expanded AI/gameplay systems, and original OpenNeoUA custom units, models, textures, and effects.
- **Unified Launcher (`OpenNeoUA.exe` / `OpenNeoUA`):** The single entry point in the root folder — select or browse your `Data` folder, tweak key `OpenNeoUA.ini` settings, and launch either the game or OpenNeoUA Studio (or both side by side).
- **Integrated OpenNeoUA Studio (`OpenNeoUAStudio/`):** The companion 3D model, wireframe, entity/FX, sector, and map workbench, synchronized 1:1 with the engine in the same repository.

A **legitimate copy of the original Urban Assault** is still required to supply the proprietary vanilla game data (`LEVELS`, `LOCALE`, `SET.BAS`, original scripts, music, and movies).

**License:** GPLv2

---

## Getting OpenNeoUA

There are no prebuilt releases yet: the repository holds source code and OpenNeoUA data only.

1. Download the repository (`git clone https://github.com/TeuZzZ-17/OpenNeoUA.git`, or **Code → Download ZIP** on GitHub).
2. Build it (see [Building from Source](#building-from-source)): this creates `OpenNeoUA.exe`, `bin/` and `OpenNeoUAStudio.exe`.
3. Add your original game data (see [Quick Start](#quick-start-setting-up-your-game-data)).

Unit, weapon and building scripts (`Vehicles.cfg`, `Weapons.cfg`, `Buildings.cfg`, `Bruch.cfg`) and the OpenNeoUA unit icon sheet are derived from original game files, so they are not distributed. Without them the engine uses the original game's units and icons.

---

## Folder Layout

Files marked *(built)* are created by the build and are not in the repository.

```text
OpenNeoUA/
├── OpenNeoUA.exe                  # Unified Launcher (the only executable in root) (built)
├── OpenNeoUA_Tools.bat            # Windows all-in-one build, deploy & Git cleanup tool
├── VERSION                        # Shared version string read by Launcher
├── OpenNeoUA_Parameter_Guide_EN.md
├── README.md
├── License.txt
├── bin/                           # Engine binary + runtime MinGW64 DLLs (Windows) (built)
│   ├── OpenNeoUA_Engine.exe
│   └── *.dll
├── OpenNeoUAStudio/               # Integrated OpenNeoUA Studio (source; OpenNeoUAStudio.exe is built)
└── Data/                          # Game data, engine C++ source (src/), scripts & custom assets
    ├── OpenNeoUA.ini
    ├── Scripts/
    ├── Models/
    └── [your original Urban Assault data merged here]
```

---

## Quick Start (Setting Up Your Game Data)

1. Obtain a legitimate, clean installation of **Urban Assault** (keep your original install untouched in its own folder).
2. Copy the **contents** of your original `Microsoft Urban Assault\DATA\` folder directly into `OpenNeoUA\Data\` (do **not** create `Data\Data\`).
3. Copy the original game's support folders and config into `OpenNeoUA\Data\`: `LEVELS`, `LOCALE`, `ENV`, `SAVE`, `HELP`, `MUSIC`, and `NUCLEUS.INI` (plus `DUNGEON.TTF` into `Data\Fonts\` if supplied).
   - **Recommended SET layout:** `Data\Sets\Set1\`, `Data\Sets\Set2\`, ... (legacy `Data\Set1\` is also supported).
   - **Important:** When merging folders, keep the OpenNeoUA repository files (such as `Data\Scripts\Startup.cfg`, `Data\OpenNeoUA.ini`, `Data\Models\`, `Data\src\`) intact.
4. Run **`OpenNeoUA.exe`** (created by the build) from the `OpenNeoUA\` root folder:
   - Check the **Game Data** status line (or click **Browse...** if your assembled `Data` folder lives elsewhere).
   - Adjust **Quick Settings** (`VSync`, `Max FPS`, `Windowed Mode`, `Text-Only Briefing Units`, `Crash Diagnostics`, `Play All Factions`, `Debug Controls (F1-F12)`) if desired; more options are in the in-game **Options** menu.
   - Click **Play OpenNeoUA** to start the game, or **Open Studio** to launch OpenNeoUA Studio already pointed at your active `Data` folder.

Launcher CLI shortcuts are also available: `OpenNeoUA --play`, `OpenNeoUA --studio`, `OpenNeoUA --data <folder>`, `OpenNeoUA --version`.

---

## Building from Source

### Windows (MSYS2 MinGW64 + Python 3.10+)

The engine uses SDL3 and draws through `SDL_GPU` on **Vulkan** (a Vulkan-capable GPU driver is required).

1. Install [MSYS2](https://www.msys2.org/), open **MSYS2 MSYS**, update (`pacman -Syu`), then install the 64-bit toolchain and dependencies:
   ```bash
   pacman -S --needed mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-sdl3 mingw-w64-x86_64-sdl3-image mingw-w64-x86_64-sdl3-ttf mingw-w64-x86_64-shaderc mingw-w64-x86_64-openal mingw-w64-x86_64-libvorbis mingw-w64-x86_64-ffmpeg mingw-w64-x86_64-lua
   ```
   Install **LLVM with Clang and LLD** in `C:\Program Files\LLVM` or on the MSYS2 PATH. The Windows build uses Clang (tested with 23.1.7), C++20 and the MinGW64 libraries. Use CMake 3.24+ to migrate an existing GCC build cache. Optional speedup: `pacman -S --needed mingw-w64-x86_64-ccache`.
2. Install **Python 3.10+** for Windows (with *"Add python.exe to PATH"*) if you want to build or run **OpenNeoUA Studio** from source.
3. Double-click **`OpenNeoUA_Tools.bat`** in the `OpenNeoUA\` root folder (or run it from a terminal):
   - `OpenNeoUA_Tools.bat all` — builds Launcher + Engine (Ninja), syncs required DLLs into `bin/`, and builds `OpenNeoUAStudio\OpenNeoUAStudio.exe` (PyInstaller).
   - `OpenNeoUA_Tools.bat engine` — builds and deploys Launcher + Engine + `bin\*.dll` only.
   - `OpenNeoUA_Tools.bat studio` — builds and deploys `OpenNeoUAStudio.exe` only.
   - `OpenNeoUA_Tools.bat git-safe` / `git-deep` / `git-analysis` — Git repository space maintenance.

The Launcher (`OpenNeoUA.exe`) is statically linked against the C++ runtime and Win32 APIs, so **no MinGW DLLs are placed in the root folder** — all engine runtime DLLs stay inside `bin\`.

### Linux

1. Install CMake, Ninja, a C++20 compiler and standard library, SDL3 (`sdl3`, `sdl3-image`, `sdl3-ttf`), `shaderc`, `openal`, `libvorbis`, FFmpeg (`libavformat`, `libavcodec`, `libavutil`, `libswscale`, `libswresample`), and `lua`.
2. Build and deploy both Launcher and Engine from the `OpenNeoUA/` root:
   ```bash
   cmake -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -S Data/src -B Data/Build
   ninja -C Data/Build OpenNeoUA_Engine OpenNeoUA
   mkdir -p bin
   cp -f Data/Build/OpenNeoUA ./OpenNeoUA
   cp -f Data/Build/OpenNeoUA_Engine ./bin/OpenNeoUA_Engine
   ```
   This produces `./OpenNeoUA` (Launcher) and `./bin/OpenNeoUA_Engine`.
3. To run OpenNeoUA Studio from source on Linux (creates a private `.venv` on first run):
   ```bash
   bash ./OpenNeoUAStudio/run_OpenNeoUAStudio.sh
   ```
   (Clicking **Open Studio** in the Linux Launcher runs this script automatically with `ONUA_DATA` set.)

---

## OpenNeoUA Parameter Guide

All vanilla (🔵), OpenNeoUA-new (🟢), and extended (🔵🟢) parameters for vehicles, weapons, buildings, buffs, debuffs, fields, super items, ground decals, `OpenNeoUA.ini`, `Nucleus.ini`, `World.ini`, `USER.TXT`, levels, and Studio notes are documented in:

- **[`OpenNeoUA_Parameter_Guide_EN.md`](OpenNeoUA_Parameter_Guide_EN.md)**

---

## Troubleshooting

If startup or a level fails, inspect **`OpenNeoUA\Data\Env\ypa_log.txt`** (rewritten on each launch):
- `missing include ...; skipped` — normal for `Vehicles.cfg`, `Weapons.cfg`, `Buildings.cfg` and `Bruch.cfg` (not distributed, see [Getting OpenNeoUA](#getting-openneoua)); missing original `.scr` means original UA data is incomplete.
- `PARSE ERROR` or `include ... failed` — syntax or asset reference error in the reported script and line.
- `no host robo for squad` — check earlier log errors, `Data\Scripts\Startup.cfg`, original `STARTUP.SCR`, and the level's models.
- Missing files under `Levels`, `Locale`, or `Sets` — verify original UA files were copied directly into `Data\` without `Data\Data\` nesting.

---

## Intellectual Property and Original Game Data

OpenNeoUA is an independent, community-developed, non-commercial open-source project based on the publicly available `UA_source` / OpenUA code lineage. It is not affiliated with, sponsored by, endorsed by, or officially approved by Microsoft, TerraTools, or any other current or former rights holder of Urban Assault.

Urban Assault — including its name, trademarks, original game data, artwork, audio, music, models, textures, levels, cinematics, and other original content — remains the property of its respective rights holders. This repository distributes engine code, Studio source code, and project-original additions only; users must supply a lawfully obtained copy of the original Urban Assault data where required.

The GNU General Public License version 2 applies only to source code and original material distributed under that license in this repository.
