"""Report case-insensitive path collisions between retail data and the repo's Data folder (read-only)."""
import os, sys
from collections import defaultdict
retail, repo = sys.argv[1], sys.argv[2]
NOT_GAME_DATA = ('src', 'build')
entries = defaultdict(list)
def add(src_root, rel_dst_prefix, origin):
    for cur, dirs, files in os.walk(src_root):
        rel = os.path.relpath(cur, src_root)
        for f in files:
            dst = os.path.normpath(os.path.join(rel_dst_prefix, rel, f))
            entries[dst.lower()].append((origin, dst))
# retail DATA/* -> Data/*
add(os.path.join(retail, 'DATA'), 'Data', 'retail')
for d in ('LEVELS','LOCALE','ENV','HELP'):
    add(os.path.join(retail, d), os.path.join('Data', d), 'retail')
entries['data/nucleus.ini'].append(('retail', 'Data/NUCLEUS.INI'))
for name in sorted(os.listdir(os.path.join(repo, 'Data'))):
    if name.lower() in NOT_GAME_DATA:
        continue
    if os.path.isdir(os.path.join(repo, 'Data', name)):
        add(os.path.join(repo, 'Data', name), os.path.join('Data', name), 'repo')
    else:
        entries[os.path.join('data', name).lower()].append(('repo', os.path.join('Data', name)))
coll = {k: v for k, v in entries.items() if len(v) > 1}
dirs = defaultdict(set)
for k, v in entries.items():
    for origin, dst in v:
        parts = dst.split('/')
        for i in range(1, len(parts)):
            dirs['/'.join(parts[:i]).lower()].add('/'.join(parts[:i]))
dircase = {k: sorted(v) for k, v in dirs.items() if len(v) > 1}
print('files:', len(entries), 'file collisions (same path ignoring case):', len(coll))
for k, v in sorted(coll.items())[:40]:
    print('  ', v)
print('directories with case variants:', len(dircase))
for k, v in sorted(dircase.items()):
    print('  ', v)
