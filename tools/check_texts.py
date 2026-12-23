#!/usr/bin/env python3
"""Check the numbers of our own texts.

A text has a name with a number in Data/src/locale/strid.h (OPENUA_STRING), an English
version in Data/src/locale/locale.cpp, and a line with its number in Data/Locale/OpenNeoUA.lng.
Nothing in the program notices when these do not fit: the wrong text appears, or the game ends
where a text has a %s. Texts of the original project (below FIRST) only need a number of their
own; their lines in the file may say something else than the source.

    python3 tools/check_texts.py [ROOT]
"""
import re
import sys
from pathlib import Path

FIRST = 3355  # the first number behind the texts of TeuZzZ-17/OpenNeoUA


def numbers(header):
    """Name -> number, counted the way the compiler does."""
    body = header[header.index('enum OPENUA_STRING'):]
    body = body[:body.index('OUA_STRING_MAX')]
    result, number = {}, 0
    for line in body.splitlines()[1:]:
        m = re.match(r'\s*(OUA_\w+)\s*(?:=\s*(\w+))?\s*,', line)
        if m:
            if m[2]:
                number = 3000 if m[2] == 'OPENUA_STRING_BASE' else int(m[2])
            result[m[1]] = number
            number += 1
    return result


def check(root):
    data = Path(root) / 'Data'
    number = numbers((data / 'src/locale/strid.h').read_text(encoding='utf-8'))
    source = (data / 'src/locale/locale.cpp').read_text(encoding='utf-8')
    texts = dict(re.findall(r'case (OUA_\w+):\s*fallback = "((?:[^"\\]|\\.)*)"; break;', source))
    faults, name_of, lines = [], {}, {}

    for name, n in number.items():
        if n in name_of:
            faults.append(f'{name} and {name_of[n]} are both {n}')
        name_of[n] = name

    for line in (data / 'Locale/OpenNeoUA.lng').read_text(encoding='utf-8').splitlines():
        if re.match(r'(<{7}|={7}|>{7})', line):
            faults.append('OpenNeoUA.lng still has marks of a merge conflict')
        m = re.match(r'(\d+)\s*=\s?(.*)', line)
        if not m:
            continue
        n = int(m[1])
        if n in lines:
            faults.append(f'{n} is in OpenNeoUA.lng twice')
        lines[n] = m[2]
        if n not in name_of:
            faults.append(f'{n} in OpenNeoUA.lng has no name')

    for name, n in number.items():
        if n < FIRST:
            continue
        if name not in texts:
            faults.append(f'{name} has no English text in locale.cpp')
        if n not in lines:
            faults.append(f'{name} ({n}) is not in OpenNeoUA.lng')
        elif lines[n] != texts.get(name):
            faults.append(f'{n} is {name}, "{texts.get(name)}", but the file says "{lines[n]}"')
    return faults


if __name__ == '__main__':
    found = check(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent)
    for fault in found:
        print(fault)
    print(f'{len(found)} faults')
    sys.exit(bool(found))
