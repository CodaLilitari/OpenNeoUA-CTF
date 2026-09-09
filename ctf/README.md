# OpenNeoUA CTF development

This branch starts from the retained OpenNeoUA source download at
`e9a3c7880f7a3a3689ab4fcfbb9a6b39b6a18014`. It is a full game engine branch.
The x64 engine already existed upstream; this work is an additional game mode.

## Current capability

The original engine is buildable for Windows x64. The new independent CTF rules
module is compiled with the engine and has standalone tests. It is **not yet
connected to gameplay**: this branch does not yet expose a playable CTF mode,
objective HUD, map definition, authoritative network session, save or replay.
The retained May 2026 binary is a comparison build, not a proven binary of this
source revision.

`src/world/ctf_rules.h` and `.cpp` contain original experimental rules and a
versioned snapshot codec. They contain no recovered PSX code or game assets.
The initial two-team rules are candidates for integration, not claims about
every rule used by the historical prototype.

## Test the independent rules

From the repository root, with a C++14 compiler and CMake:

```sh
cmake -S tests -B tests/build
cmake --build tests/build
ctest --test-dir tests/build --output-on-failure
```

The test program requires no game files or engine dependencies. The full game
still builds from `src/CMakeLists.txt` and requires the original engine SDK and
legitimately available game data. Retain upstream licensing and attribution.

## Candidate rules and network boundary

Each of two configured factions has an explicit base and one flag. An eligible
enemy vehicle can pick up a flag; the vehicle's stable ID remains its carrier
independently of player possession. A lost or ineligible carrier drops the flag
at its last known valid position. Friendly contact or a configurable timeout
returns it. Capturing requires the carrier at its own base with its own flag
home. Reaching the configured score limit ends the rules match.

Eligibility, world traversal, alive/dead/beam state and faction assignment must
come from the engine adapter; the pure module does not infer them. Host Station
protection is a proposed integration choice and is not implemented by this
module. The default score limit of 3 is an experimental convenience. The May
PSX scoring code separately contains a threshold of 10; do not confuse the two.

The fixed 76-byte little-endian codec checks version, exact length, configuration
fingerprint and state invariants. A fingerprint detects incompatible rules; it
does not authenticate a peer. The engine must authenticate the session authority,
check actual sender identity, negotiate support and send authoritative snapshots.
The existence of this codec does not establish multiplayer support.

## Historical evidence affecting design

The local May 14, 1999 PSX experiment selected Capture the Flag, reached its
arena setup, and loaded cockpit gameplay with faction scores. Its persistent
mode byte differs from both Deathmatch and Campaign. Compiled PSX code contains
a mode-specific objective/scoring path. A complete naturally played pickup,
drop, return, capture and victory cycle has not yet been demonstrated.

These findings justify continuing PSX gameplay and compiled-code analysis.
They do not establish that a public PSX source release exists or that the new
module reproduces historical behavior. The repository's
[prototype documentation](../docs/psx-prototypes/README.md) includes the article,
reproducible evidence, build metadata and three selected emulator captures.
Raw discs, overlays, RAM and the remaining runtime artifacts stay in the separate
local research corpus.

## Integration acceptance

Before describing a build as playable CTF, connect and verify all of:

1. Authored arena metadata and a normal native game-entry path.
2. Complete live vehicle enumeration, contact/height rules, death/removal and
   possession changes, with flag and base presentation.
3. Host Station behavior and CTF victory distinct from existing elimination.
4. Authoritative two-peer networking, compatibility checks, objective snapshot
   recovery, disconnect handling and clean restart.
5. Explicitly supported or visibly unavailable save/load and replay behavior.
6. A complete capture/return/score-limit match and ordinary-game regression.

Objective-aware bots, additional teams and historical rule fidelity need their
own demonstrated acceptance. Build success and pure-module tests alone do not
meet these gates.
