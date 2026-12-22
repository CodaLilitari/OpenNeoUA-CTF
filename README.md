# OpenNeoUA-CTF

A fork of the **full OpenNeoUA game engine** for *Urban Assault* with **Capture the Flag**,
the mode of the cancelled PlayStation version, playable against the AI. It also documents
the preserved PlayStation prototypes. OpenNeoUA already supports Windows x64; this fork
adds game modes to that engine.

## Upstream credit and current GitHub fork

This work builds on **[TeuZzZ-17/OpenNeoUA](https://github.com/TeuZzZ-17/OpenNeoUA)**
and its `Marisa-Chan/UA_source` ancestry. Credit for that engine and its existing
x64 development belongs to those authors and contributors. Our additions are
the experimental CTF work and accompanying prototype research. The original
commit history, licences and attribution are retained.

The current public source is
[CodaLilitari/OpenNeoUA-CTF](https://github.com/CodaLilitari/OpenNeoUA-CTF/tree/main),
a GitHub fork of **TeuZzZ-17/OpenNeoUA**, with `main` as its publishing branch.
It preserves the original source commits and attribution. Andrei's earlier
repository remains a private preservation copy.

On 8 September 2026, GitHub refused the original account's normal Fork
operation with HTTP 403: "You cannot fork this repository at this time."
The initial Andrei-hosted repository was therefore created as a temporary
standalone source derivative, preserving its retained Git history. That is a
historical hosting event; the new Coda repository belongs to the upstream fork
network. The engine's authorship and upstream credit remain with the original
contributors.

## Development status

**Status, 22 December 2026: playable against the AI.** The new **Arena** entry on the title
screen offers Capture the Flag by the prototype's rules, and Deathmatch, on the
prototype's sixteen arenas and all other multiplayer maps. The AI steals flags, brings
them home and hunts whoever has its own.

- [Rules, differences from the prototype, code and tests](docs/psx-ctf.md)
- [Where the work stands and what comes next](docs/handoff.md)
- [OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX): the research
  into the prototype that this is built on

Not there yet: Capture the Flag between people over the network, saving a game in an
arena, and a test on a real Windows PC. The Windows build has only run under Wine.

Earlier work in this fork, from September 2026:

- [PlayStation prototype documentation and research index](docs/psx-prototypes/README.md)
- [Prototype article](docs/psx-prototypes/article.md) and
  [reproducible evidence](docs/psx-prototypes/PUBLIC_EVIDENCE.md)
- [An independent CTF rules module](ctf/README.md) with a network snapshot format, its
  [test results](ctf/RULES_TESTS.md) and an
  [engine integration plan](ctf/INTEGRATION_NOTES.md). The game does not use this module.

This fork starts at the upstream revision `e9a3c7880f7a3a3689ab4fcfbb9a6b39b6a18014`
of September 2026. Upstream has changed a great deal since, and none of that is merged
here. The original experimental rules were added in
`55153f8652037cba2849ef649e589516b6c9e41f`; their configurable defaults do not
claim to reproduce the historical PSX rules.

The engine is derived from [TeuZzZ-17/OpenNeoUA](https://github.com/TeuZzZ-17/OpenNeoUA)
and the earlier `Marisa-Chan/UA_source` lineage. Existing source history, licences
and credits are retained. The prototype documentation adds original analysis
and three identified gameplay illustrations; it does not include prototype
discs, executables, memory dumps or an original PSX source-code archive.

## About the upstream engine

OpenNeoUA is an independent, open-source and non-commercial evolution of the
`UA_source`/OpenUA engine for **Urban Assault**. It modernizes real engine
limitations while preserving vanilla data, levels, scripts, saves and the
original game feeling. A legitimate copy of the original game data is still
required to play.

The project is derived from the upstream `Marisa-Chan/UA_source` lineage and
keeps that provenance visible. Microsoft, TerraTools and the other rights
holders are not affiliated with or endorsing this project. Existing credits and
notices remain applicable.

**License** GPLv2

# Building OpenNeoUA on Modern Windows (64-bit MSYS2):

1. Download and install MSYS2:
https://www.msys2.org/

2. Open MSYS2 MSYS

3. Run:
pacman -Syu for updating.
If MSYS2 asks you to close the terminal, close it and reopen it before continuing.

4. Install all required dependencies:
pacman -S --needed mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_image mingw-w64-x86_64-SDL2_ttf mingw-w64-x86_64-SDL2_net mingw-w64-x86_64-openal mingw-w64-x86_64-libvorbis mingw-w64-x86_64-ffmpeg mingw-w64-x86_64-lua

5. Clone [this public fork's `main` branch](https://github.com/CodaLilitari/OpenNeoUA-CTF/tree/main),
or download its source ZIP from the repository page. The upstream source is separately available at:
https://github.com/TeuZzZ-17/OpenNeoUA


6. Extract the project folder to your Desktop.
Example:
C:\Users\YourName\Desktop\OpenNeoUA

7. Open the MinGW64 environment with MSYS2 MinGW 64-bit
or directly:
C:\msys64\mingw64.exe

8. In MinGW64 go to the project folder
Example:
cd /c/Users/YourName/Desktop/OpenNeoUA

9. Configure the project:
cmake -B build -S src

10. Compile the project:
cmake --build build -j12

11. If compilation succeeds, you will find:
build/OpenNeoUA.exe

12. Obtain an original copy of Urban Assault:
Use a clean, unmodified installation of the original game.

13. Copy the following into your Urban Assault installation folder and let Windows merge
the folders:

- OpenNeoUA.exe and the folder Locale, next to the game's DATA folder
- 3ds, Database, Filters, Interface, Res, Scripts, Sounds and Wireless, into DATA

15. If OpenNeoUA.exe reports missing DLL files at startup:
Copy the required DLLs from:
C:\msys64\mingw64\bin
into the same folder as:
OpenNeoUA.exe

16. After this step, build/OpenNeoUA.exe should be portable and runnable outside the MSYS2 environment.

# Third-Party Derived Interface Assets Notice

Certain PNG files located under `Data/fonts/` are unofficial, fan-made interface variants created for OpenNeoUA.

These files are based on, converted from, or visually derived from original user-interface artwork distributed with Microsoft Urban Assault (1998). The original assets were provided in legacy ILBM/ILB formats; the versions included here have been converted to PNG and modified with new faction-specific colours and related visual adjustments.

Urban Assault, its original artwork, interface elements, names, trademarks, and all associated intellectual-property rights remain the property of their respective copyright and trademark holders.

OpenNeoUA is an independent, free, non-commercial fan project. It is not affiliated with, endorsed by, sponsored by, or officially approved by Microsoft, TerraTools, or any other current or former rights holder.

No ownership is claimed over the underlying original Urban Assault artwork. No claim is made beyond any original modifications or contributions that may be protectable under applicable law.

These interface assets are provided solely to support and demonstrate OpenNeoUA's optional faction-specific user-interface functionality. They do not represent a complete redistribution of the original game's asset library.

The third-party-derived assets contained in `Data/fonts/` are not covered by the GNU General Public License that applies to the OpenNeoUA source code. No licence or permission concerning the underlying third-party artwork is granted by this repository.

Users remain responsible for complying with applicable copyright law and should use OpenNeoUA together with a lawfully obtained copy of Urban Assault.

If you are an authorised rights holder and believe that any material in this repository should be removed, replaced, or otherwise modified, please contact me.

Any legitimate request will be reviewed promptly and in good faith.

The GPL licence applies to the OpenNeoUA source code only.
