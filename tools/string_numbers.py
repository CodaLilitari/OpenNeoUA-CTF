#!/usr/bin/env python3
"""Write our own texts in Data/Locale/OpenNeoUA.lng anew, with the numbers they have now.

The numbers come from the order of the names in Data/src/locale/strid.h (OPENUA_STRING), the
texts from Data/src/locale/locale.cpp. Two branches that both add names at the end always
conflict there. Keep both sides in strid.h, then run this script. Lines below FIRST belong to
the original project and are left alone. With --check nothing is written; the exit code is 1
if the file is out of date.
"""
import re
import sys
from pathlib import Path

FIRST = 3355  # the first number behind the texts of TeuZzZ-17/OpenNeoUA
DATA = Path(__file__).resolve().parent.parent / 'Data'


def numbers(header):
    """Name -> number, counted the way the compiler does."""
    body = header[header.index('enum OPENUA_STRING'):]
    body = body[:body.index('OUA_STRING_MAX')]
    result, number = {}, 0
    for line in body.splitlines()[1:]:
        m = re.match(r'\s*(\w+)\s*(?:=\s*(\d+))?\s*,', line)
        if m:
            number = int(m[2]) if m[2] else number
            result[m[1]] = number
            number += 1
    return result


def main():
    header = (DATA / 'src/locale/strid.h').read_text(encoding='utf-8')
    if re.search(r'^(<{7}|={7}|>{7})', header, re.M):
        sys.exit('strid.h still has marks of a merge conflict')
    source = (DATA / 'src/locale/locale.cpp').read_text(encoding='utf-8')
    texts = dict(re.findall(r'case (\w+):\s*fallback = "((?:[^"\\]|\\.)*)"; break;', source))
    ours = sorted((n, name) for name, n in numbers(header).items() if n >= FIRST)
    missing = [name for _, name in ours if name not in texts]
    if missing:
        sys.exit('no English text in locale.cpp: ' + ', '.join(missing))

    path = DATA / 'Locale/OpenNeoUA.lng'
    old = path.read_text(encoding='utf-8')
    keep = []
    for line in old.splitlines():
        m = re.match(r'(\d+)\s*=', line)
        if m and int(m[1]) >= FIRST or re.match(r'(<{7}|={7}|>{7})', line):
            continue
        keep.append(line)
    while keep and not keep[-1].strip():
        keep.pop()
    new = '\n'.join(keep + [f'{n} = {texts[name]}' for n, name in ours]) + '\n'
    if '--check' in sys.argv[1:]:
        sys.exit(0 if new == old else 1)
    path.write_text(new, encoding='utf-8')
    print(f'{len(ours)} texts, {ours[0][0]} to {ours[-1][0]}')


if __name__ == '__main__':
    main()
