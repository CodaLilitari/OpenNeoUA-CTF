# Bots and agentic forks

## Bots

A bot is a copy of the game that joins a network game by itself, plays one faction, and
quits when the match is over. To everybody else it is a player like any other.

```text
bin/OpenNeoUA_Engine -bot Ghorkov:hard
bin/OpenNeoUA_Engine -bot BlackSect:easy -join 192.168.1.20 -name Igor
```

| Flag | |
|---|---|
| `-bot <faction>[:<strength>]` | `Resistance`, `Ghorkov`, `Mykonian`, `Taerkasten`, `BlackSect` or `Sulgogars`; `easy`, `normal` (the default) or `hard` |
| `-join <address>` | Where the game is. The default is this computer. |
| `-name <name>` | Its name in the lobby, at most 20 letters, digits, `-` and `_`. The default is `Bot-Ghorkov` and so on. Two bots cannot have the same name. |

Start one for each bot, before or after you open the game; it tries for five minutes. It takes
the faction you named, or another one if a person has that one or it is not on the map, and
gets ready. If somebody wants the bot's faction, the bot gives way.

Several bots can start at the same moment. The lobby then gives them each other's factions, and
they sort that out by their names: `Bot-Ghorkov` would like Ghorkov. A bot with a `-name` of its
own passes for a person, so the others leave it what it has.

A bot is a small minimized window without sound. As long as it is minimized, it draws nothing
and needs about 4 % of a processor core and 420 MB of memory. Restore it to watch the bot. Its
log and settings are in `Data/Env/Bot-Ghorkov`; those of the player stay as they are.

### How it plays

The station AI of the game plays its Host Station, the one that plays the enemies in the
campaign. In a network game that AI alone is no opponent: most of its squads carry out one
order and then stand around. The levels of the campaign are made for that, so nothing changes
there. The station of a bot (`_roboSkilled`) also does this:

- A squad that has nothing to do takes the next sector by itself. This makes by far the
  biggest difference.
- The station moves to where its power stations give it the most energy.
- It spends its whole energy on what it needs now. The AI puts almost half of it aside for
  attacks on Host Stations. Without a power station it earns nothing, so then it builds one
  before anything else.
- For a job it looks at damage, armour and price of a vehicle, and not only at the values in
  the scripts.
- It remembers where it has seen guns and where it has lost squads, and only sends a squad
  there that is strong enough.
- It keeps four sectors away from the other Host Stations, leaves when one that is about as
  strong is as near as three, and does not go further than three sectors to build a radar
  station.
- When it is attacked and has less than half of its energy, it calls its squads home. The last
  fifth, which it saves otherwise, then goes into defenders, too.

Like the enemies in the campaign it gets about a third more energy than a person. A vehicle
costs it about 60 % of what a person pays at first and more with each one it has; from about
15 vehicles on it pays more.

The three strengths differ in how much the station cares about each kind of job, when it
begins, and how long a squad may stand around (the table `BotSkills` in
[yw_bot.cpp](../Data/src/game/yw_bot.cpp)).

**What it cannot do:** drive a vehicle itself, and take a base that is packed with guns. On a
map with sixteen of them around every Host Station, three stations that did nothing but
defend themselves outlived it. It does not know Capture the Flag, which nobody can play over
the network yet.

### How the rules were found

Two or more kinds of station played each other on six multiplayer maps, 20 minutes at a time
and as fast as the computer can (`-simulate`), with every one of them once in every place, so
that maps and factions cancel out. What counts is the share of all stations, sectors and
units that are left. Only what won is in the code. The [tool for it](../tools/bot-duels/README.md)
is here. The same way, the strengths compared with the AI as it is without these rules, at its
best settings:

| | Share of what was left | Sectors |
|---|---|---|
| hard | 33 % | 164 |
| normal | 33 % | 130 |
| easy | 20 % | 35 |
| the AI without the new rules | 14 % | 31 |

One against one, each side once:

| | Maps | Share of what was left |
|---|---|---|
| hard and the AI without the new rules | ten larger ones, 30 minutes | 81 : 19 |
| | the eleven that allow only 12 or 16 units | 71 : 29 |
| hard and normal | the ten larger ones | 54 : 46 |

On the larger maps the hard bot won 8 of the 20 matches in that time and lost none. On most of
the small ones the side decides more than the player: on Under the Gun the Taerkasten won all
14 matches we let two hard bots play.

**Hard and normal are too close together.** Making `normal` slower in `BotSkills` is the next
thing to do here; the tool shows how much that changes.

What takes most away when it is missing: that squads look for work themselves (the share
falls from 33 to 15 %), and spending the purse for attacks on everything (from 36 to 20 %).
What sounded just as good and did not help or did harm: more scouts, a standing reserve for
attacks, all squads striking together, stronger vehicles where the number of units is limited.

These matches cannot show everything, because both sides play by the same rules. Matches over
the network against the earlier bot showed two blunders: the station walked up to another one,
whose cannons need only seconds, and it crossed the map to build a radar station at the front.
That is where the rules about distance come from.

### Code and tests

| File | |
|---|---|
| [world/bot.h](../Data/src/world/bot.h) | The command line, and which button a bot presses in the lobby. Works without the engine; `Data/src/world/tests/bot_test.cpp` tests it. |
| [game/yw_bot.cpp](../Data/src/game/yw_bot.cpp) | The bot in the engine: joining, the strengths, the end of the match |
| [game/yparobo_ai_skilled.cpp](../Data/src/game/yparobo_ai_skilled.cpp) | What only the station of a bot does |

This bot replaced an earlier one that planned with the what-if model below and turned the
wishes of the station AI up and down, with a character for each faction and lines of chat
(until `efb464d`). In six network matches against it, 20 minutes on three maps with each side
once, the new one was ahead in all six and never lost its station:

| Map | Sectors, new and old | With the sides swapped |
|---|---|---|
| Devastators (104) | 752 : 24 | 723 : 38 |
| Clashing (142) | 65 : 33 | 75 : 24 |
| Friedrich II (101) | 180 : 16 | 178 : 18 |

## Station buildings in network games

The native station AI builds radar, power and flak buildings (`buildRadar`,
`buildPower`, `buildSafe` in `Data/src/game/yparobo_ai.cpp`). Before there were bots
it never ran in a network game, and these paths started a construction without
telling the peers: they got the building's guns when it completed
(`UAMSG_BUILDINGVHCL`) but never the building. Every building a station
starts, by its AI or by the player's build command, now goes through
`NC_STACK_yparobo::StartBuilding`: once the local `ypaworld_func148` has
started the construction, a network game broadcasts `UAMSG_STARTBUILD`
(owner, building, cell) reliably, and each peer starts the same construction
with its own `ypaworld_func148`. Only the station's own process runs these
paths; the world updates every other station with `NetUpdate()`, which runs
neither the station AI nor player commands.

A peer checks the building against its own copy of the world and can refuse
what the owner started (`World::BuildStart::Check` in
`Data/src/world/build_start.h` lists the reasons; sector ownership is not one of
them). A refusal is final: nothing retries it and no message carries sector
state, so that peer keeps the cell as it was and later gets only the guns.
When a construction completes, each process that runs it destroys the units
the new building covers, in a network game only its own
(`DestroyUnitsCoveredByBuilding`): a unit's owner
sends the `UAMSG_DEAD` the others apply, and a peer leaves alone the
builder's guns, which can reach it before its own copy of the construction
completes. A peer that refused the building destroys none of its units
there, so they stay alive on every process.

The builder logs each broadcast, and every peer each STARTBUILD that reaches
its message handler, applied or refused, in `env/ypa_log.txt`;
`collect_logs.sh` copies the lines into `net-summary.txt`:

```text
netlog: STARTBUILD sent: owner <o> proto <b> cell <x>,<y> (t=<ms> ms)
netlog: STARTBUILD sent FAILED: owner <o> proto <b> cell <x>,<y> (t=<ms> ms)
netlog: STARTBUILD from <sender> applied: owner <o> proto <b> cell <x>,<y> (t=<ms> ms)
netlog: STARTBUILD from <sender> refused: owner <o> proto <b> cell <x>,<y> (t=<ms> ms): <reason>
```

`sent FAILED` means the transport did not take the message (this process was
kicked or has no connection), so no peer starts that building. A STARTBUILD
dropped before the handler leaves no STARTBUILD line on that peer, only the
line of the drop, which `net-summary.txt` keeps as well:
`Rejected malformed network message from <sender>: invalid building
prototype` (or `sector`, when the peers' game data differ), after which the
rest of that packet is dropped too (`rejected message was number ...`);
`Ignored message 1012 from <sender>: no level is loaded` (1012 is
`UAMSG_STARTBUILD`; such lines are written for the 1st, 2nd, 4th, 8th...
ignored message only); and the framing errors that drop the rest of a packet
(`Strange Number of Messages`, `invalid message offset`, `truncated network
message header`, `has strange size`).

## Agentic forks

A what-if model of a match for [AI agents](agent-control.md): an agent takes a picture of the
running game, copies it, tries orders on the copy and reads what comes of them. It never
touches the network, the picture or the sound. The bots do not use it.

Headers (all SDL-free, covered by standalone tests):

| File | Contents |
| --- | --- |
| [fork_rng.h](../Data/src/world/fork_rng.h) | Per-world splitmix64 RNG; state is one `uint64_t`, serialized with the snapshot |
| [fork_snapshot.h](../Data/src/world/fork_snapshot.h) | `WorldState` (sector grid + gid-sorted units), strict binary encode/decode, FNV-1a hash |
| [fork.h](../Data/src/world/fork.h) | `Fork::Create/ForkFrom/Capture/Restore/Step/Observe/Diff/TryCommit/Discard`, `ForkConfig` limits, `ForkRegistry` budget and fog checks (`UnitVisibleTo`, `SensorView`) |
| [fork_protocol.h](../Data/src/agent/fork_protocol.h) | `fork_create/step/observe/commit/discard` on the existing bounded agent line protocol |

Semantics:

- **Snapshot/restore**: `Capture()` returns hash + timestamps; `Restore()`
  only accepts states with the same map dimensions and clears the action
  log. Encoded snapshots round-trip bit-exactly (`EncodeState`/`DecodeState`).
- **Fork/step**: children are deep copies — stepping a child never disturbs
  the parent. `Step` validates the whole batch first (controller may only
  order its own units; create/build must be affordable in an owned,
  non-border sector) and applies nothing when any action is illegal.
- **Diff**: gid-merged created/destroyed/changed units plus sector
  owner/energy deltas, in wire-friendly shape.
- **Merge/commit**: commit-by-replay only. `TryCommit` re-validates the
  fork's recorded action log against the destination (on a copy first) and
  replays it; with the default `RejectIfStale` policy a destination whose
  hash moved on is refused — state bytes are never copied into an
  authoritative world, so net CRC checks still guard divergence.
- **Observe**: fog-filtered per owner — own units in full; enemy units only
  inside a visible sector or within sensor range of an own unit. Fork
  states use the map plane: `x` east, `y` = engine `-z` (sector rows), `z` =
  engine altitude (`EnginePositionToPlane`). Capturing raw engine axes would
  test sensor range against altitude and leak units along a whole column.
  In a network match the agent bridge always observes as the local player's
  owner, whatever owner the request names.
- **Limits**: fixed step (40 ms default), per-call tick budget, unit cap
  (`MaxWorldUnits`, 4096 units in the whole world, the same cap as the
  engine capture; the network's 1024-record snapshot caps apply per owner),
  snapshot byte ceiling, and a live fork budget (8 per registry; discarded
  forks free their slot).
- **Cost**: the fog checks go through `SensorView`, which files the observer's
  units by sector once and keeps their bounding box per sector; a check then
  tests only the own units near each enemy and returns exactly what
  `UnitVisibleTo` returns.

Engine bridge: `ForkBridge::CaptureWorldState` / `ValidateActions`
(`Data/src/game/yw_fork.cpp`) translate the live `NC_STACK_ypaworld` (sectors via
`Sectors()`, unit hierarchy via `_unitsList`/`_kidList`) into fork state.
`Fork::Step` is an abstract planning model (move, attack, create, build on
sector energy), not the engine's physics or combat; forks rank options, they
do not predict the live simulation. Discarded agent forks are retained in
memory until the process exits (the registry frees the slot, not the state).

The tests are `world_fork` in `tests/` (snapshots, isolation of the copies, atomic illegal
batches, limits, fog, differences, commits, the agent protocol, and `SensorView` against
`UnitVisibleTo` for every unit and owner of random worlds) and `net_messages` and
`build_start` for the buildings.
