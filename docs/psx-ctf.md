# Capture the Flag from the PlayStation prototype

The cancelled PlayStation version of Urban Assault had a Capture the Flag mode. It was
finished in the build of 14 May 1999 and is still there in the last known one of 15 June
1999. This page gives its rules, tells how they are built into this engine, and lists
every point where the two differ.

The research behind it is in a repository of its own,
[OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX): which build
has what, where in the program each rule sits, and how each one was checked. This engine
contains none of the prototype's code or data. The arenas are the PC game's own
multiplayer maps.

## Playing it

**Arena** on the title screen opens the new menu. Choose a map, Capture the Flag or
Deathmatch, your faction, the strength of the opponents and the number of flags to win.
The AI plays the other factions. The first sixteen maps are the prototype's arenas; all
other multiplayer maps with two factions or more follow on the next pages.

- Shoot at the ground around an enemy flag. The vehicle that fired the shot has the flag.
- Bring that vehicle into the sector your own Host Station is in. That is one point.
- Lose the vehicle and the flag is back home at once.
- Your own flag does not have to be at home for you to score.
- A vehicle that carries your flag shows on your map and radar wherever it is.

The scores are in the top right corner. A flag next to a name is at home; it blinks while
somebody has it.

In Deathmatch a faction gets a point for every enemy unit it destroys. There is no limit.
The last Host Station wins.

## The prototype's rules

"Seen" means observed in the running prototype, "helped" that something was changed first to
see it, "read" that it is taken from the program only.
[OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX/blob/main/docs/ctf.md)
has the addresses and what was changed, and a tool that repeats it all on your own disc.

| Rule | |
|---|---|
| Every Host Station has one flag. Its home is the sector the Host Station starts in. | seen |
| A shot that hits the ground of the home sector takes the flag. The unit that fired it has the flag. | seen |
| Only a unit that is still alive and belongs to another faction can take it. | helped |
| While the flag is at home, that sector takes no damage from shots. | seen |
| A carrier that enters the sector of its own Host Station scores one point. | helped |
| That is the sector the Host Station is in at that moment. There is no fixed base. | helped |
| The carrier's own flag does not have to be at home. | helped |
| When the carrier is destroyed, the flag is home again at once. It never lies on the ground. | seen |
| Ten captures win the match. | helped |
| The match also ends when only one faction still has a Host Station. | helped |
| Kills give no points in Capture the Flag. | read |
| The flag of a destroyed faction stays and can still be taken. | read |

The complete way from the shot to the point was seen in runs in which the carrier could
not be destroyed. Without that help every thief was shot down before it got home.

The computer opponents play for the flag. They value the home of an enemy flag above
every other sector, go straight home once they have it, always know who has their own
flag, and do not turn back for repairs. All of this is read from the program. That AI
units take flags, head home with them and are shot down on the way was also seen.

### When it was made

| Build | Capture the Flag |
|---|---|
| 18 December 1998 to 31 March 1999 | An entry in the menu, nothing behind it |
| 7 May 1999 | The rules are there, with the programmers' messages, but the game switches the mode off before the level loads |
| 14 May 1999 | Playable from the menu. Whatever arena you choose, the first one is loaded |
| 15 June 1999 | Every arena loads its own map, and the flags are on the map screen |

### The sixteen arenas

They are maps of the PC game: terrain, ownership of the sectors and the factions agree.

| Prototype | PC map | Factions |
|---|---|---|
| FRIED_RICH_II | 101 FRIEDRICH II | Resistance, Ghorkov |
| TWO_SIDES | 102 Two Sides | Resistance, Ghorkov |
| MERRY_CHRISTMAS | 106 MERRY CHRISTMAS | Resistance, Taerkasten, Ghorkov |
| FUNERAL_MARCH | 108 FUNERAL MARCH | Resistance, Mykonian, Taerkasten, Ghorkov |
| ARTIFICAL | 100 THE ARTIFICIAL | Resistance, Mykonian, Taerkasten, Ghorkov |
| TEMPLAR_KNIGHTS | 110 Templar Knights | Resistance, Mykonian, Taerkasten, Ghorkov |
| ALL_VS_ME | 113 All VS ME ! | Resistance, Taerkasten, Ghorkov |
| FOUR_POWER_TALKS | 117 FOUR POWER TALKS | Resistance, Mykonian, Taerkasten, Ghorkov |
| AIRFIGHT | 123 AIRFIGHT | Resistance, Mykonian, Taerkasten, Ghorkov |
| UNDER_THE_GUN | 132 UNDER THE GUN | Resistance, Taerkasten |
| CROSSHILL | 140 Kreuzberg | Resistance, Mykonian, Taerkasten, Ghorkov |
| FORT_BRAVO | 143 Fort Bravo | Resistance, Mykonian, Taerkasten, Ghorkov |
| DOGFIGHT | 145 Dogfight | Resistance, Ghorkov |
| CRYBABY | 147 CryBaby | Resistance, Ghorkov |
| THE_RACE | 87 The Race | Resistance, Mykonian, Taerkasten, Ghorkov |
| CROSS_OVER | 89 CROSS OVER | Resistance, Mykonian, Taerkasten, Ghorkov |

## What is different here

**Rules**

- A flag's home sector is protected for the whole match, not only while the flag is there,
  and nothing can be built on it. In the prototype an AI that conquers the empty sector
  never goes for that flag again, because it skips sectors it already owns.
- Only vehicles can carry a flag. In the prototype a gun can as well, so a Host Station
  whose guns reach a flag scores with every shot.
- If a vehicle dies while its shot is still in the air, the leader of its squad gets the
  flag. The engine passes a dead unit's shots on like that. In the prototype nobody gets it.
- A carrier that is shot down loses the flag at once. In the prototype it keeps the flag
  until its wreck is on the ground.
- The home sector belongs to its faction from the start. On a few maps a Host Station
  starts on somebody else's ground.
- The number of flags can be chosen. The prototype always plays to ten.

Two things are as in the prototype and may surprise. A vehicle in the sector of its own Host
Station scores with every shot that reaches a flag from there. And the flag of a faction
that is out of the match is an easy point for everybody else.

**Opponents**

- The strength of the AI is this project's own. The multiplayer maps say nothing about it,
  and the prototype's numbers were not copied.
- In Capture the Flag the AI does not set out to destroy Host Stations. When it did, most
  matches between four factions were over within five minutes, before anybody had scored.
  A Host Station can still be destroyed, and its faction is then out.
- One squad goes after a thief, and the others go on playing. In the prototype a Host
  Station picks no other target until its flag is home.

**Around it**

- You can play any faction the map has, and any multiplayer map. The prototype gives the
  player the Resistance and has the sixteen arenas.
- The end names the real winner. In the build of 14 May the loser reads "You Are
  Victorious" as well.
- The match closes ten seconds after it is decided. It is also over when the player's Host
  Station is gone, in Spectator Mode too.
- In Deathmatch a destroyed Host Station is one point. The units that go down with it do
  not count.

**The flag**

| | Here | The prototype of 14 May 1999 |
|---|---|---|
| At home | ![The Resistance's flag at home](images/ctf-flag.jpg) | ![The Resistance's flag at home in the prototype](https://raw.githubusercontent.com/CodaLilitari/OpenUrbanAssaultPSX/main/docs/screenshots/may14-flag.png) |
| Stolen | ![A Ghorkov vehicle with the stolen flag](images/ctf-stolen-flag.jpg) | ![A Ghorkov aircraft with the stolen flag, shot down](https://raw.githubusercontent.com/CodaLilitari/OpenUrbanAssaultPSX/main/docs/screenshots/may14-thief.png) |

The prototype's flag is nine polygons in a pale tint of the faction's color. It does not move
and always points the same way. Ours is a model of its own, 2.5 times as tall. It waves, has
the full color of its faction and trails behind the vehicle that carries it. The size is a few
constants at the top of `yw_arena_draw.cpp`. (For the pictures on the left the camera was
placed by hand.)

**Not there yet**

- Capture the Flag between people over the network. The prototype has none either.
- Saving a game in an arena. Restart begins the match again.

## Four things about the maps

- A few maps name the wrong Host Station: The Race gives everybody the Resistance's. The
  network game never uses that number, so nobody noticed. Arenas give each faction its own,
  as the network game does and as the prototype's copy of that map has it.
- On map 142 both key sectors of the Stoudson Bomb are homes of flags. A home cannot be
  conquered, so in Capture the Flag nobody can arm that bomb. It is not one of the
  prototype's sixteen.
- Fort Bravo has a Stoudson Bomb with a countdown of thirty minutes, and the Resistance
  holds it from the start. Whoever leaves it alone has lost when it goes off.
- On All VS ME ! the AI's Taerkasten aircraft often hang on a ridge. That is how the
  original AI finds its way, and it is the same in every mode.

## In the code

| File, under `Data/` | |
|---|---|
| `src/world/flagmatch.*` | The rules, without anything of the engine. Tested alone by `tests/test_flagmatch.cpp` |
| `src/world/arena.h` | What the engine knows of a match: the setup, the state, the strengths of the AI |
| `src/game/yw_arena.cpp` | The match: Host Stations, carriers, scores, the end |
| `src/game/yw_arena_draw.cpp` | Flags in the world, marks for the map and the radar, scores |
| `src/game/yw_arena_menu.cpp` | The menu |
| `Graphics/Map/Markers/flag.svg` | The icon |

The rest of the engine calls these in a few places, each a line or two:

| Where, under `Data/src/` | What |
|---|---|
| `game/yw_sectors.cpp`, `ypaworld_func129` | A shot at the ground can take a flag |
| `game/yw_world_query.cpp` | Nobody builds on a flag's home |
| `game/yw.cpp`, `Process` | The match goes on once per simulated frame |
| `game/yparobo_ai_world.cpp`, `game/yparobo_ai_production.cpp` | The AI's planner: flags to take, the thief of its own flag to stop |
| `game/ypabact_ai_path.cpp`, `game/ypabact_ai_combat.cpp` | An AI unit sees the thief; squads do not turn back for repairs |
| `game/yw_render.cpp`, `game/yw_ui_render.cpp`, `game/yw_ui_map_window.cpp` | Drawing |
| `game/yw_game_cleanup.cpp`, `game/yw_level_teardown.cpp` | Kills, the end of a level |
| `game/yw_shell.cpp`, `game/yw_shell_input.cpp`, `game/yw_shell_session.cpp` | The menu, the Host Stations of the map |
| `main.cpp` | Starting an arena, restarting it, going back to its menu |

`Data/src/world/ctf_rules.*` is the earlier, independent rules module of this fork. It has
other rules (fixed bases, a flag that stays where it falls) and a snapshot format for the
network. The game does not use it.

### Trying it without playing

```
bin/OpenNeoUA_Engine -arena LEVEL [ctf|dm] [easy|normal|hard] [-simulate MINUTES]
```

`-arena` skips the menu. `-simulate` plays that much of the match without drawing it, as
fast as the computer can, and quits. With `game.spectator_mode = yes` in `Data/OpenNeoUA.ini` the
AI plays every side. Everything that happens is in `Data/Env/ypa_log.txt`, in lines that begin
with `Arena:`.

## How it was checked

On 22 and 23 December 2026, with the computer playing every side, on Linux without a graphics
card.

- **All sixteen arenas, Capture the Flag, at all three strengths, an hour of game time
  each.** No crash. Flags were taken in 45 of the 48 matches and brought home in 32.
  20 matches were decided within the hour, 13 of them by the ten flags.
- **All sixteen arenas, Deathmatch, at all three strengths, an hour each.** No crash. 23 of
  the 48 matches were over within the hour.
- **All 54 multiplayer maps, both modes, three minutes each.** They load, every faction has
  its own Host Station, and nothing crashed.
- **The map for six factions, both modes, at all three strengths, an hour each.** No
  crash. Two of the three matches of Capture the Flag were won by ten flags.
- **Six arenas, six minutes each, under the address checker.** Nothing found.
- **The rules module.** Its test repeats what was recorded from the prototype on its first
  arena, goes through the special cases one by one, and plays 200 random matches in which
  no flag may get lost and no point may come from nowhere.
- **On the screen.** The menu, a flag at home, a flag on its way, the marks on the map, a
  capture, the end of a match, leaving and restarting a match, and the way back to the
  menu.
- **The campaign.** The first mission starts the same with and without an arena before it.
  The settings file gains two buildings that nobody can build. They belong to the
  multiplayer maps' unit data, which a network game loads as well.
- **The Windows build**, under Wine 11, draws the menu and an arena and plays whole matches
  against itself.
- **A second pair of eyes** went through the first version of all this without having seen it
  being written. What it found is fixed or described above.

Not done: a match on a real Windows PC, and an evening of a person playing it. The
strengths of the AI are set by numbers, not by feel.

### Two older faults that turned up

Both were in the engine of September. TeuZzZ has fixed most of them himself since.

- **Eleven of the 54 multiplayer maps wrote over memory while loading**, in network games
  too. The game's `inetrobo.scr` describes a Host Station's gun without saying which gun
  it means, and the engine then wrote to gun number -1. Fixed in his version of 24 October
  (`5ce4460`).
- **The menu crashed on a display that does not offer 640x480.** The engine then takes the
  largest mode it knows, but the buttons were laid out for that mode and drawn into an
  interface 480 lines high. The title menu is fixed in the same version. In his other menus
  the buttons are missing in such a mode; that is
  [pull request 1](https://github.com/TeuZzZ-17/OpenNeoUA/pull/1), and it is in this fork.
