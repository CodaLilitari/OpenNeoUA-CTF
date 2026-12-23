#!/usr/bin/env python3
"""Lets kinds of Host Station play each other in arenas, as fast as the computer can.

    duel.py ENGINE GAME OUT MINUTES LEVELS NAME=NUMBERS NAME=NUMBERS ...

ENGINE   a build with station-duels.patch
GAME     a complete game folder; copied with hard links, so OUT has to be on the same disk
OUT      gets results.txt and the log of each match; what is in there is not played again
LEVELS   for example 104,142,149
NUMBERS  a line of BotSkills in yw_bot.cpp, for example
         98,98,92,88,95,40,65,80,5000,90000,1500
         Without the last one it is the station AI without the rules for bots.

Every kind plays every place once, so that maps and factions cancel out: a level takes as
many matches as there are kinds. Needs Linux and Xvfb.
"""
import argparse
import os
import re
import shutil
import subprocess
import time
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from queue import Queue
from statistics import mean, stdev


def owners_of(game, level):
    name = f"l{level}{level}.ldf"
    path = next(p for p in (game / "Data").glob("*/*/*") if p.name.lower() == name)
    stations = path.read_text("latin-1").lower().split("begin_robo")[1:]
    return sorted({int(m[1]) for s in stations if (m := re.search(r"owner\s*=\s*(\d)", s))})


def make_lane(game, folder, display):
    """A game folder of its own: hard links, but copies of what the game writes to."""
    shutil.rmtree(folder, ignore_errors=True)
    subprocess.run(["cp", "-al", game, folder], check=True)
    for item in (folder / "Data").iterdir():
        source = game / "Data" / item.name
        if item.name.lower() in ("env", "save"):
            shutil.rmtree(item)
            shutil.copytree(source, item)
        elif item.suffix.lower() == ".ini":
            item.unlink()
            shutil.copy2(source, item)
    ini = folder / "Data" / "OpenNeoUA.ini"
    lines = [l for l in ini.read_text("latin-1").splitlines() if not l.startswith("game.spectator_mode")]
    ini.write_text("\n".join(lines + ["game.spectator_mode = yes", ""]), "latin-1")
    screen = subprocess.Popen(["Xvfb", display, "-screen", "0", "640x480x24", "-nolisten", "tcp"],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return folder, display, screen


def play(args, lane, level, who, kinds):
    folder, display, _ = lane
    log = next(p for p in (folder / "Data").iterdir() if p.name.lower() == "env") / "ypa_log.txt"
    log.unlink(missing_ok=True)
    env = dict(os.environ, DISPLAY=display, SDL_AUDIO_DRIVER="dummy", ALSOFT_DRIVERS="null",
               DUEL=";".join(f"{owner}={kinds[kind]}" for owner, kind in who.items()))
    try:
        code = subprocess.run([args.engine, "-arena", str(level), "dm", "hard", "-simulate", str(args.minutes)],
                              cwd=folder, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                              timeout=args.limit).returncode
    except subprocess.TimeoutExpired:
        code = "timeout"
    lines = log.read_text("latin-1").splitlines() if log.exists() else []
    lines = [l for l in lines if l.startswith(("Duel:", "Arena:"))]
    name = f"{level}-" + "".join(f"{owner}{kind}" for owner, kind in who.items())
    (args.out / f"{name}.log").write_text("\n".join(lines) + "\n")

    last = {}
    winner = "-"
    for line in lines:
        if m := re.match(r"Duel: minute (\d+) owner (\d) alive (\d) sectors (\d+) units (\d+) army (\d+)", line):
            last[int(m[2])] = m.group(3, 4, 5, 6)
        elif m := re.match(r"Arena: \d+ decided, owner (\d) wins", line):
            winner = who.get(int(m[1]), "-")
    rows = [f"{owner}:{kind}:" + ":".join(last.get(owner, "0000")) for owner, kind in who.items()]
    return f"{name} level={level} exit={code} winner={winner} " + " ".join(rows)


def evaluate(results):
    """The share of the stations, sectors and units that are left, and what a station has on average."""
    shares = defaultdict(lambda: defaultdict(list))
    sums = defaultdict(lambda: [0] * 4)
    wins = Counter()
    failed = [r.split()[0] for r in results if " exit=0 " not in r]
    for result in results:
        name, level, code, winner, *rows = result.split()
        wins[winner.split("=")[1]] += 1
        stations = defaultdict(list)
        for row in rows:
            owner, kind, *values = row.split(":")
            alive, sectors, units, army = map(int, values)
            stations[kind].append((alive, sectors * alive, army * alive))
            for i, value in enumerate((1, alive, sectors * alive, units * alive)):
                sums[kind][i] += value
        left = {kind: [mean(values) for values in zip(*own)] for kind, own in stations.items()}
        for kind, own in left.items():
            totals = [sum(v[i] for v in left.values()) for i in range(3)]
            shares[kind][level].append(mean(own[i] / totals[i] if totals[i] else 1 / len(left) for i in range(3)))
    print(f"{len(results)} matches, {sum(wins.values()) - wins['-']} decided" +
          (", FAILED: " + " ".join(failed) if failed else ""))
    for kind in sorted(shares):
        levels = [mean(s) for s in shares[kind].values()]
        error = stdev(levels) / len(levels) ** 0.5 if len(levels) > 1 else 0
        n, alive, sectors, units = sums[kind]
        print(f"  {kind:10} {100 * mean(levels):5.1f} % (+-{100 * error:.1f})  won {wins[kind]}, "
              f"station alive {100 * alive / n:.0f} %, sectors {sectors / n:.0f}, units {units / n:.0f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("engine", type=lambda p: Path(p).resolve())
    parser.add_argument("game", type=lambda p: Path(p).resolve())
    parser.add_argument("out", type=lambda p: Path(p).resolve())
    parser.add_argument("minutes", type=int)
    parser.add_argument("levels")
    parser.add_argument("kinds", nargs="+", metavar="NAME=NUMBERS")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1, help="matches at once, 500 MB each")
    parser.add_argument("--limit", type=int, default=1200, help="seconds a match may take")
    parser.add_argument("--display", type=int, default=7400, help="number of the first X display")
    args = parser.parse_args()
    kinds = dict(k.split("=", 1) for k in args.kinds)
    names = list(kinds)

    args.out.mkdir(parents=True, exist_ok=True)
    results_file = args.out / "results.txt"
    results = results_file.read_text().splitlines() if results_file.exists() else []
    done = {r.split()[0] for r in results}

    jobs = []
    for level in args.levels.split(","):
        owners = owners_of(args.game, level)
        for turn in range(len(names)):
            who = {owner: names[(i + turn) % len(names)] for i, owner in enumerate(owners)}
            if f"{level}-" + "".join(f"{o}{k}" for o, k in who.items()) not in done:
                jobs.append((level, who))

    lanes = Queue()
    made = [make_lane(args.game, args.out / f"lane{i}", f":{args.display + i}")
            for i in range(min(args.jobs, len(jobs)))]
    for lane in made:
        lanes.put(lane)
    time.sleep(1)

    def run(job):
        lane = lanes.get()
        try:
            return play(args, lane, *job, kinds)
        finally:
            lanes.put(lane)

    try:
        with ThreadPoolExecutor(max(1, len(made))) as pool:
            for result in pool.map(run, jobs):
                results.append(result)
                with results_file.open("a") as file:
                    file.write(result + "\n")
    finally:
        for folder, _, screen in made:
            screen.terminate()
            shutil.rmtree(folder, ignore_errors=True)
    evaluate(results)


if __name__ == "__main__":
    main()
