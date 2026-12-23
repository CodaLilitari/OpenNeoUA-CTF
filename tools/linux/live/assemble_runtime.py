#!/usr/bin/env python3
"""Assemble one OpenNeoUA Linux runtime directory from retail data + the repo's Data folder.

Layout produced (the folder layout of the README):
  OUT/bin/OpenNeoUA_Engine copied engine binary
  OUT/run-openneoua.sh     starts the engine from OUT, as the launcher does
  OUT/Data/...             retail DATA contents + retail LEVELS/LOCALE/ENV/HELP/SAVE/MUSIC
                           + NUCLEUS.INI, then the repo's Data on top (without src; it wins)

Linux specifics handled here:
  * The engine VFS (Data/src/system/fsmgr.cpp _scanDir) only indexes DT_REG/DT_DIR entries,
    so symlinks are invisible: everything is copied as real files.
  * The VFS matches names case-insensitively but returns the FIRST match, so retail
    SCRIPTS/SOUNDS/LEVELS/LOCALE/ENV and repo Scripts/Sounds/Levels/Locale/Env must be
    merged into ONE directory each.  Directory casing of the repo overlay wins.
  * Unattended INI edits: gfx.movie_player=no, menu.windowed=on, game.new.debug=no
    (normal F5-F8 bindings), game.crash_diagnostics=yes.
  * Retail DATA/MOV is left out unless --keep-movies: the first load of the retail
    SDU7 profile resets the options and writes gfx.movie_player=yes back into
    NUCLEUS.INI, and with intro.mpg present the engine then sits in the intro for
    about a minute before the menu (and the agent bridge) appear.

Each running instance needs its own copy (Env, Save and the INI files are written):
assemble one base, then copy it per instance with real files (cp -a, no symlinks).
Inputs are only read.  OUT must not exist.
"""
import argparse
import os
from pathlib import Path
import shutil
import sys

NOT_GAME_DATA = ('src', 'build')         # parts of the repo's Data the game does not read
RETAIL_SUPPORT = ('LEVELS', 'LOCALE', 'ENV', 'HELP', 'SAVE', 'MUSIC')
LAUNCHER = '#!/usr/bin/env bash\nset -euo pipefail\ncd -- "$(dirname -- "${BASH_SOURCE[0]}")"\nexec ./bin/OpenNeoUA_Engine "$@"\n'


def repo_overlay(data):
    """(file, path under Data) for everything of the repo's Data folder the game reads."""
    for p, rel in walk_files(data):
        if rel.split('/', 1)[0].lower() not in NOT_GAME_DATA:
            yield p, rel


class Tree:
    """Canonical, case-insensitive destination tree under OUT/Data."""

    def __init__(self, root):
        self.root = root
        self.dirs = {'': ''}          # lower relative dir -> canonical relative dir
        self.files = {}               # lower relative file -> canonical relative file

    def register_dir(self, rel):
        parts = [p for p in rel.split('/') if p]
        canon = ''
        for part in parts:
            key = (canon + '/' + part).lower().lstrip('/')
            if key not in self.dirs:
                self.dirs[key] = (canon + '/' + part).lstrip('/')
            canon = self.dirs[key]
        return canon

    def put(self, src, rel):
        parent, name = os.path.split(rel)
        parent = self.register_dir(parent)
        dst_rel = (parent + '/' + name).lstrip('/')
        old = self.files.get(dst_rel.lower())
        if old is not None and old != dst_rel:
            (self.root / old).unlink()            # same name, other case: overlay wins
        dst = self.root / dst_rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if dst.is_symlink():
            raise SystemExit('refusing symlink in output: ' + str(dst))
        shutil.copyfile(src, dst)
        self.files[dst_rel.lower()] = dst_rel


def walk_files(base):
    for cur, dirs, files in os.walk(base, followlinks=False):
        dirs.sort()
        for f in sorted(files):
            p = Path(cur) / f
            if p.is_symlink() or not p.is_file():
                continue
            yield p, p.relative_to(base).as_posix()


def set_ini(path, key, value):
    lines = path.read_text(encoding='latin-1').splitlines() if path.exists() else []
    out, done = [], False
    for line in lines:
        head = line.split(';', 1)[0].split('=', 1)[0].strip().lower()
        if head == key.lower():
            if not done:
                out.append(f'{key} = {value}')
                done = True
            continue
        out.append(line)
    if not done:
        out.append(f'{key} = {value}')
    path.write_text('\n'.join(out) + '\n', encoding='latin-1')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--retail', required=True, type=Path, help='retail package root (has DATA/, LEVELS/, NUCLEUS.INI)')
    ap.add_argument('--repo', type=Path, default=Path(__file__).resolve().parents[3],
                    help='clean OpenNeoUA checkout; default: this one')
    ap.add_argument('--binary', required=True, type=Path, help='built engine binary')
    ap.add_argument('--out', required=True, type=Path)
    ap.add_argument('--extra-levels', type=Path, help='generated map package (has Levels/Multi/*.ldf)')
    ap.add_argument('--movie-player', default='no')
    ap.add_argument('--new-debug', default='no')
    ap.add_argument('--menu-windowed', default='on', help='windowed shell')
    ap.add_argument('--crash-diagnostics', default='yes', help='Data/Env/Diagnostics/<session>/ hang+crash reports')
    ap.add_argument('--low-cpu', action='store_true', help='disable the costly effects for a software Vulkan driver, at most 30 frames a second')
    ap.add_argument('--keep-movies', action='store_true', help='also copy retail DATA/MOV (see the note above)')
    a = ap.parse_args()
    out = a.out.resolve()
    if out.exists():
        sys.exit('output exists: ' + str(out))
    data = out / 'Data'
    data.mkdir(parents=True)
    tree = Tree(data)
    overlay = list(repo_overlay(a.repo / 'Data'))
    if not overlay:
        sys.exit('no Data folder in the checkout: ' + str(a.repo))
    for _, rel in overlay:                    # register repo casing first
        tree.register_dir(os.path.dirname(rel))
    retail_data = next((a.retail / n for n in ('DATA', 'Data', 'data') if (a.retail / n).is_dir()), None)
    if retail_data is None:
        sys.exit('retail DATA directory not found')
    skipped = 0
    for p, rel in walk_files(retail_data):
        if not a.keep_movies and rel.split('/', 1)[0].lower() == 'mov':
            skipped += 1
            continue
        tree.put(p, rel)
    for name in RETAIL_SUPPORT:
        src = next((a.retail / n for n in os.listdir(a.retail) if n.lower() == name.lower()), None)
        if src is not None and src.is_dir():
            for p, rel in walk_files(src):
                tree.put(p, src.name + '/' + rel)
    nucleus = next((a.retail / n for n in os.listdir(a.retail) if n.lower() == 'nucleus.ini'), None)
    if nucleus is not None:
        tree.put(nucleus, 'NUCLEUS.INI')
    for p, rel in overlay:
        tree.put(p, rel)
    if a.extra_levels:
        for p, rel in walk_files(a.extra_levels / 'Levels'):
            tree.put(p, 'Levels/' + rel)
    tree.register_dir('Save')                 # profiles go to Data/Save when it exists
    (data / tree.dirs['save']).mkdir(parents=True, exist_ok=True)
    engine = out / 'bin/OpenNeoUA_Engine'
    engine.parent.mkdir()
    shutil.copyfile(a.binary, engine)
    os.chmod(engine, 0o755)
    (out / 'run-openneoua.sh').write_text(LAUNCHER)
    os.chmod(out / 'run-openneoua.sh', 0o755)
    nuc = data / tree.files.get('nucleus.ini', 'NUCLEUS.INI')
    set_ini(nuc, 'gfx.movie_player', a.movie_player)
    set_ini(nuc, 'menu.windowed', a.menu_windowed)
    ini = data / 'OpenNeoUA.ini'
    set_ini(ini, 'game.new.debug', a.new_debug)
    set_ini(ini, 'game.crash_diagnostics', a.crash_diagnostics)
    if a.low_cpu:
        for k, v in (('gfx.horizon_fog_enable', 'no'), ('gfx.horizon_dark_enable', 'no'),
                     ('gfx.atmosphere_strength', '0'), ('gfx.palette_filter_strength', '0'),
                     ('gfx.vhs_filter_strength', '0'), ('gfx.particles.limit', '1000'),
                     ('gfx.ground_decal_limit', '32'), ('gfx.ground_decal_effect_limit', '32'),
                     ('gfx.dynamic_lights', 'no'), ('gfx.shadow_distance', '0'), ('gfx.bloom', '0.00'),
                     ('gfx.mipmaps', 'no'), ('gfx.vsync', '0'), ('gfx.maxfps', '30')):
            set_ini(ini, k, v)
    missing = [n for n in ('set46', 'mc2res', 'set1', 'fonts') if n not in tree.dirs]
    if not any(f.startswith('locale/') and f.endswith('.dll') for f in tree.files):
        missing.append('locale/*.dll')
    print(f'files={len(tree.files)} dirs={len(tree.dirs)} movies_left_out={skipped} out={out}')
    if missing:
        print('WARNING: the runtime lacks', ', '.join('Data/' + m.upper() for m in missing),
              '- the engine stops at init without them; supply the complete retail package.')


if __name__ == '__main__':
    main()
