# Building and packaging on Linux

The short way is in the [README](../README.md#linux). This page is about the scripts of
this fork, which also run the tests and make packages. They need no original game data.

## Build, test, package

Use a clean checkout, not a folder with the original game's files merged into it. On
Ubuntu 24.04:

```sh
sudo apt-get install --no-install-recommends build-essential cmake ninja-build pkg-config \
    binutils python3 git xvfb libshaderc-dev libopenal-dev libvorbis-dev liblua5.4-dev \
    libavcodec-dev libavformat-dev libavutil-dev libswscale-dev libswresample-dev \
    libfreetype-dev libharfbuzz-dev libpng-dev libjpeg-dev \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev \
    libxtst-dev libxkbcommon-dev libdbus-1-dev libudev-dev libpulse-dev libasound2-dev
bash tools/linux/sdl3.sh /var/tmp/sdl3 /var/tmp/sdl3-build     # only where SDL3 is not packaged
SDL3_PREFIX=/var/tmp/sdl3 bash tools/linux/build.sh /var/tmp/openneoua-build-lab
```

Ubuntu 24.04 has no SDL3, so `sdl3.sh` builds SDL 3.4.22, SDL_image 3.4.10 and SDL_ttf
3.2.2 from their releases. Leave both out on a distribution that has the three packages.

Everything that is built stays outside of the checkout:

| | |
|---|---|
| `engine/OpenNeoUA_Engine`, `engine/OpenNeoUA` | The game and the launcher |
| `logs/` | Everything the compiler and the tests said |
| `package/OpenNeoUA-linux.tar.gz` | A clean checkout with both programs in their places, `run-openneoua.sh`, and `BUILD-INFO.json` with the compiler, the libraries it needs and the hashes of all files |

`JOBS` is 1 or 2. `SOURCE_DATE_EPOCH` sets the dates in the archive; the same source and
programs make the same archive.

The package needs the libraries of the system it was built on. For another system there is a
[bundle that brings them along](linux-runtime-bundle.md).

The workflow **Linux build and source package** does the same on GitHub. It is started by
hand and keeps its packages for fourteen days.

## Running it

Unpack the archive, add the original game's data as the
[README](../README.md#quick-start-setting-up-your-game-data) says, and start
`./OpenNeoUA` or `./run-openneoua.sh`. File names that differ only in case (`SCRIPTS` and
`Scripts`) have to become one folder.

A graphics card with Vulkan is needed. Without one, `mesa-vulkan-drivers` has a driver that
computes the picture (`lvp_icd.json`), and Xvfb is enough of a screen:

```sh
VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json ALSOFT_DRIVERS=null \
    xvfb-run -a -s '-screen 0 1280x720x24' ./run-openneoua.sh
```

## Several instances on one machine

`tools/linux/live/` runs scripted network matches on one Linux box: every
instance gets its own virtual display and runtime copy, all of them inside a
private network namespace, and the [unattended lobby flags](agent-control.md#unattended-lobby-flags)
walk the lobby. It needs Xvfb, `unshare` and `nsenter`
(util-linux), Python 3.10 or newer, a software Vulkan driver (`mesa-vulkan-drivers`) and a complete retail package: the engine
stops at init without `LOCALE/*.DLL`, `DATA/SET1`..`SET6`, `DATA/SET46`,
`DATA/FONTS` and `DATA/MC2RES`.

One command starts a three-player match (host, client and a `-bot` client),
waits until all three passed the start barrier, collects the logs and stops
everything again:

```sh
python3 -B tools/linux/live/drive.py match \
    --retail "/path/to/OpenUA Standalone Package" \
    --binary /var/tmp/openneoua-build-lab/engine/OpenNeoUA_Engine \
    --lab /var/tmp/openneoua-live --level 100 \
    --host HOST1:taerkasten --client C1:mykonian --bot Bot-Ghorkov:ghorkov:hard
```

The exit code is 0 only when every instance reached the game. The run
directory (outside any Git checkout) keeps the runtimes, `logs/`, `pids/`,
one agent directory per instance and `collected-<stamp>/`, whose
`net-summary.txt` has the netauto, connection, roster, READY and STARTBUILD
lines of every instance, and the lines of the network messages it dropped
unapplied. Options: `--transport enet` (set for every instance), `--keep` to
leave the match running for drills, `--sample 10` for a CPU/RSS log
(`logs/resources.csv`), and `--fresh` to assemble the runtimes again (after a
change of the retail package or the repository's data; the binary under test
is copied into every runtime on each run). Levels 200 and 201 are the
generated six-start maps; `match` generates them from the retail levels into
`maps/` of the run directory on first use, and on every run copies the levels
there into runtimes assembled before, so one run directory serves any level.
`drive.py status --lab DIR` prints every instance's lobby, seat, bot and flag
state; `drive.py stop --lab DIR` stops a kept match.

What these tools do, and what any other multi-instance setup must do too:

* **One runtime copy per instance** (`assemble_runtime.py`, then real copies).
  The engine writes `Data/Env`, `Data/Save` and its INI files. Its file system
  ignores symlinks and takes the first case-insensitive match, so retail
  `SCRIPTS`, `LEVELS`, `LOCALE`, ... and the repository's `Scripts`, `Levels`,
  `Locale`, ... are merged into one directory each.
* **Unattended settings**: `gfx.movie_player = no`, `menu.windowed = on` and
  `game.new.debug = no`. Retail `DATA/MOV` is left out by default: the first
  load of the retail SDU7 profile resets the options and writes
  `gfx.movie_player = yes` back, after which the intro would hold the menu,
  and the agent bridge, for about a minute.
* **One Xvfb per instance** (`launch_instance.sh`): focus changes on a shared
  display cancel agent requests. Software rendering with `LP_NUM_THREADS=1`
  and null audio.
* **A private network namespace** (`ns_holder.sh`; enter it with
  `nsenter -t PID -n`). UDP port 61234 is fixed, so a second match or another
  program on the box would collide, and the namespace keeps `iptables`
  partition drills off the host network.
* **Unique callsigns** without spaces, at most 20 characters.
* **Logs**: the engine truncates `Data/Env/ypa_log.txt` (log and netlog; a bot's is in
  `Data/Env/<name>`) at every start; `launch_instance.sh` archives the previous one in `logs/`
  before it starts an instance again.

Drills on a match started with `--keep` (`LAB` is the run directory):

* Freeze a client: `kill -STOP $(cat LAB/pids/C1.pid)`, later `kill -CONT`.
* Partition it: `python3 -I tools/linux/live/udp_ports.py $(cat LAB/pids/C1.pid)`
  prints its UDP port; then
  `nsenter -t $(cat LAB/pids/netns.bgpid) -n iptables -I INPUT -p udp --sport PORT -j DROP`
  (and the same with `--dport`); delete both rules with `-D` to heal it.
* Crash and relaunch it: `kill -9 $(cat LAB/pids/C1.pid)`, then
  `nsenter -t $(cat LAB/pids/netns.bgpid) -n bash tools/linux/live/launch_instance.sh C1 $(cat LAB/pids/C1.display) LAB/rt-C1 LAB -net-join 127.0.0.1 -net-name C1 -net-ready`.
  The instance's Xvfb and transport are reused (without `OPENNEOUA_TRANSPORT`
  the relaunch takes the one in `pids/C1.transport`, so an ENet match stays on
  ENet; set the variable to override it), and the crashed engine's log is
  archived in `logs/` first. Rejoining a running match does not exist yet (the
  rejoin work in the netcode design): today the relaunched client enters the
  still open session as a new player, and a client without a loaded level can
  crash on the first in-game sector message. Leave out `-net-join` to bring
  it back to the menu only.

Measured on a shared 2-vCPU, 8 GB box on 2026-11-02 with the retail package:
about 160 MB resident per instance in the menu. Two instances on level 132
(ZNDNet and ENet), and three (host, client, `-bot` client) on level 100
(ZNDNet and ENet) and on the generated levels 200 and 201 (ZNDNet), reached
the game about ten seconds after launch. These runs stop at the start; they
are not played matches. Six instances need a bigger machine.
