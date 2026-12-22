# The independent CTF rules module

**This is not the Capture the Flag mode of the game.** That one follows the PlayStation
prototype's rules and is described in [docs/psx-ctf.md](../docs/psx-ctf.md). It uses
`src/world/flagmatch.*` and the arena files next to it.

This page is about the module that came first, in September 2026, before the prototype's
rules were known. It has rules of its own and a snapshot format for the network. The
engine compiles it and nothing calls it. The parts about the network are still the plan
for a match between people.

This work started from the retained OpenNeoUA source download at
`e9a3c7880f7a3a3689ab4fcfbb9a6b39b6a18014`.

## What the module is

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

## What became of the open questions

When this page was first written, on 8 September 2026, nobody had seen a flag change hands
in the prototype. Coda saw one taken and lost four days later, and since December the whole
cycle is known. The rules differ from this module's in every point that matters: there is no base, only the sector the Host Station is in; a flag is
taken with a shot; it never lies on the ground; and the scorer's own flag may be away.
[OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX) has the
evidence.

## For a match over the network

The arena mode covers the map data, the menu, the vehicles, the Host Stations, the scores
and the regression of the ordinary game. What this list asked for and is still open:

1. Two peers with one authority, compatibility checks, recovery of the objective state
   from snapshots, disconnects and a clean restart.
2. Saving and loading, which an arena does not offer, and replays, which record the units
   but no flags.

`World::FlagMatch::GetState` holds everything a snapshot has to carry.
