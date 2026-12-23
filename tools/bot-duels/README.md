# Duels between Host Stations

This is how the rules and strengths of the [bots](../../docs/bots-and-forks.md#how-the-rules-were-found)
were compared: kinds of station play each other in arenas, without drawing, as fast as the
computer can. Twenty minutes take 5 to 20 seconds on a small map and up to two minutes on a
large one. It runs on Linux and needs Xvfb.

```text
git apply tools/bot-duels/station-duels.patch
(build the engine, see docs/linux-build.md)
git apply -R tools/bot-duels/station-duels.patch

tools/bot-duels/duel.py BUILD/OpenNeoUA_Engine GAME_FOLDER OUT_FOLDER 20 126,131,132,145 \
    hard=98,98,92,88,95,40,65,80,5000,90000,1500 \
    normal=95,95,88,82,92,35,55,70,20000,150000,5000 \
    before=98,98,92,88,95,40,65,20,5000,90000
```

The numbers are a line of `BotSkills` in [yw_bot.cpp](../../Data/src/game/yw_bot.cpp). Without
the last one it is the station AI without the rules for bots. To compare a new rule, let the
patched engine ask `DuelStations()` whether a station has it.

The patch is not part of the game. It reads the numbers from the environment, writes what
everybody has into the log once a minute, and gives an arena the rules of a network game: a
quarter of the energy, a hard unit limit, and technology for everybody who takes it.

The levels behind the numbers in the document:

| | |
|---|---|
| Four players | 108, 110, 117, 123, 143, 89 |
| For two, 12 or 16 units | 125, 126, 131, 132, 133, 134, 144, 145, 146, 147, 149 |
| For two, larger | 101, 102, 103, 104, 116, 119, 130, 142, 80, 96 |

**What to keep in mind.** The number behind +- is the standard error over the levels; what
differs by less than twice that may be chance. And both sides play by the same rules, so a
blunder that only another opponent punishes does not show. Play a few real network matches
before you believe a result.
