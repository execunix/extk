#!/usr/bin/env python3
# Copyright (C) 2007 C.H Park <execunix@gmail.com>
# SPDX-License-Identifier: MPL-2.0
"""Check ELF dependencies, PE imports and archive references without running the target."""

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

# Only Windows components are leaves. A DLL in the deployment takes precedence.
WINDOWS = set("""
advapi32 bcrypt cabinet cfgmgr32 comctl32 comdlg32 crypt32 d2d1 d3d11 dnsapi
dwmapi dwrite dxgi gdi32 gdiplus icu imm32 iphlpapi kernel32 kernelbase mpr msvcrt
netapi32 normaliz ntdll ole32 oleaut32 opengl32 powrprof propsys psapi rpcrt4
secur32 setupapi shell32 shlwapi user32 userenv usp10 ucrtbase uxtheme version
winhttp winmm winspool wintrust ws2_32 wtsapi32
""".split())
HB_SYMBOL = re.compile(r'\b(?:__imp_)?_?hb_\w+')


def output(*cmd):
    return subprocess.check_output(cmd, env=dict(os.environ, LC_ALL='C'), text=True, errors='replace')


def check(root, args):
    queue = [(root, [root.name])]
    seen = set()
    found = incomplete = False
    system = None
    windows = {}
    while queue:
        path, chain = queue.pop(0)
        if path in seen:
            continue
        seen.add(path)
        trace = ' -> '.join(chain)
        if args.verbose:
            print(trace, '=', path)
        try:
            with path.open('rb') as stream:
                magic = stream.read(8)
            if magic in (b'!<arch>\n', b'!<thin>\n'):
                imports = []
                symbols = output(os.environ.get('NM', 'nm'), '-u', str(path))
            elif magic.startswith(b'MZ'):
                symbols = output(os.environ.get('OBJDUMP', 'objdump'), '-p', str(path))
                if 'file format pei-' not in symbols:
                    raise ValueError('unsupported PE format')
                imports = re.findall(r'DLL Name:\s*([^\r\n]+)', symbols)
                if not windows:
                    for folder in [root.parent, *args.lib_dir]:
                        for entry in folder.iterdir():
                            if entry.is_file():
                                windows.setdefault(entry.name.lower(), entry)
            elif magic.startswith(b'\x7fELF'):
                symbols = output(os.environ.get('READELF', 'readelf'), '-W', '-d', '--dyn-syms', str(path))
                imports = re.findall(r'\(NEEDED\).*?\[(.*?)\]', symbols)
                search = list(args.lib_dir)
                for value in re.findall(r'\((?:RUNPATH|RPATH)\).*?\[(.*?)\]', symbols):
                    for item in value.split(':'):
                        item = item.replace('${ORIGIN}', str(path.parent)).replace('$ORIGIN', str(path.parent))
                        if item.startswith('/') and (not args.isolated or Path(item).resolve().is_relative_to(root.parent)):
                            search.append(Path(item))
                if system is None:
                    system = {}
                    if not args.isolated and shutil.which('ldconfig'):
                        for row in output('ldconfig', '-p').splitlines():
                            if ' => ' in row:
                                name, location = row.split(' => ', 1)
                                system.setdefault(name.split()[0], Path(location))
            else:
                raise ValueError('expected an ELF, PE or archive file')
        except (OSError, ValueError, subprocess.CalledProcessError) as err:
            print('INCOMPLETE', trace, err, file=sys.stderr)
            incomplete = True
            continue

        symbol = HB_SYMBOL.search(symbols)
        if symbol or 'harfbuzz' in path.name.lower():
            print('HARFBUZZ', trace, symbol.group() if symbol else '')
            found = True
        for name in imports:
            if 'harfbuzz' in name.lower():
                print('HARFBUZZ', trace, '->', name)
                found = True
                continue
            if magic.startswith(b'MZ'):
                key = name.lower()
                child = windows.get(key)
                if child is None and (key.startswith(('api-ms-', 'ext-ms-')) or Path(key).stem in WINDOWS):
                    continue
            else:
                child = next((p / name for p in search if '/' not in name and (p / name).is_file()), system.get(name))
            if child and args.isolated:
                if not any(child.resolve().is_relative_to(folder.resolve())
                           for folder in [root.parent, *args.lib_dir]):
                    child = None
            if child:
                queue.append((child.resolve(), chain + [name]))
            else:
                print('UNRESOLVED', trace, '->', name, file=sys.stderr)
                incomplete = True
    print(root, len(seen), 'files checked', 'HarfBuzz found' if found else 'incomplete' if incomplete else 'OK')
    return 1 if found else 2 if incomplete else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files', nargs='+', type=Path)
    parser.add_argument('-L', '--lib-dir', type=Path, action='append', default=[], help='add a target library directory')
    parser.add_argument('--isolated', action='store_true', help='ignore the host ELF cache and external runpaths')
    parser.add_argument('-v', '--verbose', action='store_true', help='print resolved files')
    args = parser.parse_args()
    for folder in args.lib_dir:
        if not folder.is_dir():
            parser.error(f'not a library directory: {folder}')
    results = [check(path.resolve(), args) for path in args.files]
    return 1 if 1 in results else max(results)


if __name__ == '__main__':
    sys.exit(main())
