# Integration notes for the pinned OpenNeoUA source

> **December 2026:** the game has a Capture the Flag mode against the AI now, built
> differently from what is proposed here ([docs/psx-ctf.md](../docs/psx-ctf.md)). The
> sections about the network are still the plan for a match between people. All paths and
> line numbers belong to the source of September 2026, before the large files were split
> and `src/` became `Data/src/`.

Inspected source: `e9a3c7880f7a3a3689ab4fcfbb9a6b39b6a18014`.
References below identify existing engine code. Proposed adapters are not yet
implemented. Read `README.md` and `RULES_TESTS.md` for the candidate module's
actual capability and its missing session/entity generation contract.

## Level configuration must survive menu discovery safely

`src/world/parsers.cpp:6339` is `LevelDataParser`; `src/yw.h:1502` is
`TLevelDescription`. Put authored CTF configuration in the description, reset
it when entering a new level scope, and validate all fields before activating it.

The same parser is used during menu map discovery in `src/yw_funcs.cpp:658`.
Setting a live world CTF flag directly while parsing a map would allow merely
scanning the menu to switch gameplay rules. Activate configuration only for the
actual selected map through `LevelCommonLoader` (`src/yw_game.cpp:166`, parse
at approximately314), after validating map dimensions, bases and participating
Host Stations. A normal/replay selector already exists and must stay separate
from objective rules.

`BeginLevelTeardown` (`src/yw.cpp:5145`) is an explicit place to clear objective
state, pending configuration, match identity, peer readiness and presentation.
Resetting score/sequence alone cannot reject a delayed previous-match packet.

## World tick and complete entity enumeration

The non-frozen unit update completes at `src/yw.cpp:2279-2292`; the world-voice
block around2358 is a candidate for a defined post-unit objective tick. Respect
the existing pause/freeze condition. Network output already flushes around2305,
so a later objective send may otherwise wait for the next frame.

Enumerate all sector `unitsList` entries and deduplicate by stable ID. The root
`_unitsList` alone is insufficient for all preplaced or detached units. Likewise,
`FindLiveBactByGid` (`src/yw_game.cpp:3552`) traverses known roots/children and
should not be assumed to cover every eligible map unit without verification.

The engine adapter must reject dead, creating, beaming, hidden/removed units,
invalid positions and noncarrier unit types. Use explicit allowed mobile types;
exclude Host Stations, fixed guns and missiles if those are the selected rules.
Check energy, status and death/removal flags, not just one death callback.

The rules module expects a complete frame snapshot. A missing carrier means it
has been lost. Feeding a partial visibility list would therefore drop flags
incorrectly. Do not reuse a carrier ID within a match; assign a generation-aware
adapter identity if engine IDs can be recycled. Possession is separate from the
vehicle, owner, squad command ID and CTF team.

Candidate radius contacts currently use full XYZ distance. The engine's height
convention is negative upwards; author a reachable contact height and validate
terrain. A fixed sphere is a new rule. The PSX scoring routine instead compares
packed map cells of carrier and friendly entity, which merits further study.

## Host Station and victory behavior

Protecting Host Stations is only a candidate design. If adopted, route it through
`NC_STACK_ypabact::IsInvulnerableToDamage` (`src/ypabact.cpp:14976`) and audit
direct damage paths. Host environmental drain at `src/yparobo.cpp:6082` checks
only debug invulnerability; it would bypass a newly added generic protection
unless updated to call the common predicate.

`UAMSG_HOSTDIE` (`src/yw_net.cpp:2177`) removes subordinate units and can issue
the surviving-faction victory presentation around2245-2272. CTF must define how
that path interacts with protected/destructible hosts, participant loss, flag
removal and score-limit victory. The banner is not proof of complete level exit.

The rules module's `Won` or `Aborted` phase remains active for presentation.
The world adapter must stop objective simulation and perform a deliberate end
transition/reset. Ordinary campaign and elimination behavior remain the default
when a map does not explicitly select CTF.

## Network adapter remains required

Existing gameplay messages are declared in `src/yw_net.h`. `UAMSG_SCORE` is
ordinary gameplay statistics, not objective state. Add new versioned message
types to both `yw_netValidateNormMsg` (`src/yw_net.cpp:1039`) and the validated
dispatch near1245/1330. Fixed-size outer structs must be zero-initialized and
use explicit byte serialization rather than raw C++ objective objects.

The 76-byte candidate payload needs an authenticated outer session envelope,
including a new match/epoch identity. Its configuration fingerprint does not
authenticate the sender or distinguish two matches with the same rules. Require
the actual transport sender to be the negotiated authority. Packet `owner` alone
is not identity. Reject old epochs before `ApplySnapshot`.

Local host state is `_GameShell->isHost`. A lobby player record has no equivalent
host flag. The sender of the engine's load/start message is a useful authority
selection hook, but the existing protocol's trust assumptions need validation.
Use actual `senderName`, lobby ownership and session start state together.

Network owners are factions: Resistance1, Ghorkov6, Mykonian3 and Taerkasten4.
They are not the lobby array index. `NetPlaceRobos` around3714 maps faction bits
to owners and assigns network unit IDs. Separate the CTF team mapping explicitly.

Before the match runs, negotiate CTF protocol, build/map identity, complete rules
and supported capabilities with every participant. A legacy peer cannot infer
this feature from an unfamiliar LDF or snapshot. Reconnect, authority migration
and late join are not supported merely because the engine has generic events.

Participant destruction at3459 and host reassignment at3517 need controlled CTF
termination or a verified state transfer. A first version may terminate cleanly
on authority loss, but must say so and return flags/results consistently.

## Native entry, HUD and map markers

The engine already scans both `levels:single` and `levels:multi`. Its filename
parser in `src/yw_funcs.cpp:632` accepts level numbers1-255. Every entry in those
directories is scanned, so keep documentation outside the level directory.
An arbitrary high-numbered single-player LDF may have no campaign-region button;
do not mistake discovery for a usable menu entry.

The native game-entry path is `ACTION_PLAY` (`src/main.cpp:335-359`), which saves
settings, closes the shell, preserves prototype state and calls the normal world
loader. A dedicated experimental command-line entry can reuse this lifecycle
without simulating campaign completion or rewriting the campaign map.

Marker patterns are available in `yw_RenderCustomMapMarkers`
(`src/yw_game_ui.cpp:2262`), the strategic map around4435, and radar around16586.
Objective markers must not depend on a user's personal-marker visibility toggle.
Use distinct faction colors and state text; an invisible carrier flag is not
usable gameplay even when the rules module is correct.

World-space projection exists in `yw_ProjectWorldSelectionPoint` around10361.
It rejects points behind/too close to the camera and outside the screen. The
ordinary HUD command stream around13486 provides text/score rendering patterns,
but its early returns need review before appending always-visible CTF status.

## Save, restart and replay cannot be left implicit

`SaveGame` (`src/yw.cpp:10732`) mutates files near its start. Reject unsupported
CTF saves before any mutation, or implement a versioned objective save block and
resolve carrier identities after entity loading.

However, normal level startup in `ypaworld_func183` around11354 also calls
`SaveGame` to create the restart snapshot. Globally disabling saves for CTF can
silently break restart. A deliberate authored-map restart path or complete CTF
save/load support is required.

`recorder_startrec` (`src/yw_game.cpp:7332`) begins replay state/file work. If
objective replay is unsupported, reject it visibly before those side effects.
Recording only unit motion cannot reconstruct carrier changes, scores or timers.

## Evidence still needed before gameplay integration is accepted

The exact built baseline needs ordinary mission and two-peer play validation.
Then test one authored CTF arena with pickup, carrier death, return, capture,
score-limit victory, disconnect and restart. Add possession switching and ID
reuse/session-restart cases. Objective-aware AI is a separate feature; existing
combat AI does not automatically learn attack/defend/return roles.
