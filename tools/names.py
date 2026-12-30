#!/usr/bin/env python3
"""names.py [target ...]: write workspace/names/<target>.tsv from the link maps of finished builds (default: every target that is built).

Columns: address, function, source file, where the name comes from. The link map gives the first three. The last one is kept
from the present tables by function name; a name they do not have gets "not recorded". Run it after renaming functions.
"""
import glob
import os
import re
import subprocess
import sys

import gate
import stage

OUT = os.path.join(stage.ROOT, 'workspace', 'names')
OPERATORS = {'0': '', '1': '~', '_G': "`scalar deleting destructor'", '_E': "`vector deleting destructor'", '2': 'operator new', '3': 'operator delete',
             '4': 'operator=', '8': 'operator==', '9': 'operator!=', 'A': 'operator[]', 'B': 'operator cast', 'C': 'operator->', 'D': 'operator*',
             'G': 'operator-', 'H': 'operator+', 'Y': 'operator+=', 'Z': 'operator-=', 'X': 'operator*='}
FILES = {os.path.splitext(rel)[0].replace(os.sep, '_'): rel for rel in
         (os.path.relpath(f, os.path.join(stage.ROOT, 'src')) for f in glob.glob(stage.ROOT + '/src/**/*.c*', recursive=True))}


def readable(name):
    """class::function of a name as Visual C++ decorates it, templates without their arguments"""
    if not name.startswith('?'):
        return re.sub(r'@\d+$', '', re.sub(r'^[_@]', '', name))
    before = None
    while before != name:
        before, name = name, re.sub(r'\?\$(\w+)@(?:[A-Z]|_[A-Z]|P[AB][A-Z]|(?:P[AB])?(?:[VU]|W4)(?:\w+@)+@|\$0\w+@?)+@', r'\1@', name)
    if '?$' in name:
        return name
    m = re.match(r'\?\?(_?\w)((?:\w+@)*)@', name)
    if m and m[1] in OPERATORS:
        scope = m[2].split('@')[-2::-1]
        op = OPERATORS[m[1]]
        return '::'.join(scope + [op + scope[-1] if m[1] in '01' else op]) if scope else op
    m = re.match(r'\?(\w+)@((?:\w+@)*)@', name)
    return '::'.join(m[2].split('@')[-2::-1] + [m[1]]) if m else name


def source(obj):
    """file in src/ an object was built from; None for objects of libraries"""
    key = re.sub(r'^build/(gfx/)?l?obj/(src[/_])?', '', obj.replace('\\', '/')).rsplit('.', 1)[0].replace('/', '_')
    return FILES.get(key) or FILES.get('asset_manager_' + key)


def windows(folder, exe):
    """functions in the map of Microsoft's linker"""
    files = {}
    for rsp in glob.glob(folder + '/build/*.rsp') + glob.glob(folder + '/build/x64/build/link.rsp') + glob.glob(folder + '/build/gfx/objs.rsp'):
        if (os.sep + 'gfx' + os.sep in rsp) == (os.sep + 'gfx' + os.sep in exe):
            for obj in re.findall(r'build\S+\.obj', open(rsp).read()):
                files.setdefault(re.split(r'[\\/]', obj)[-1], set()).add(source(obj))
    maps = glob.glob(os.path.splitext(exe)[0] + '.map') + glob.glob(folder + '/build/x64/build/*.map')
    for m in re.finditer(r'^ 0001:\w+\s+(\S+)\s+(\w+)\s+(?:f )?\s*(?:i )?\s*(\S+)\s*$', open(maps[0], errors='replace').read(), re.M):
        paths = files.get(m[3], set()) - {None}
        if paths and m[1][0] != '$' and '@std@@' not in m[1]:  # $L123 is a label
            yield m[2][-8:], readable(m[1]), ' or '.join(sorted(paths))


def linux(folder, exe):
    """functions in the map of GNU ld; the map has only sections, the objects have the names"""
    text = open(folder + '/build/link.map').read()
    for m in re.finditer(r'^ (\.text|\.gnu\.linkonce\.t\.\S+)\s+0x(\w+)\s+0x\w+ (build/obj/\S+)', text, re.M):
        if source(m[3]):
            dump = subprocess.run(['objdump', '-t', '-C', '-j', m[1], os.path.join(folder, m[3])], capture_output=True, text=True).stdout
            for s in re.finditer(r'^(\w{8}) .{7} \S+\s+\w{8}\s+(?:\.hidden )?(.+)$', dump, re.M):
                if not s[2].startswith('.'):
                    yield '%08x' % (int(m[2], 16) + int(s[1], 16)), re.sub(r'\(.*', '', s[2]), source(m[3])


def main():
    origin = {}
    for table in glob.glob(OUT + '/*.tsv'):
        for line in open(table).read().split('\n')[1:]:
            row = line.split('\t')
            if len(row) > 3 and row[3] and row[3] != 'not recorded':
                origin[row[1]] = row[3]
    for target in sys.argv[1:] or gate.TARGETS:
        folder = gate.folder(target)
        exe = os.path.join(folder, *gate.TARGETS[target][2].values())
        if not os.path.isfile(exe):
            print('%-14s not built' % target)
            continue
        rows = sorted(set((linux if target.startswith('lnxded') else windows)(folder, exe)))
        with open(os.path.join(OUT, target + '.tsv'), 'w') as f:
            f.write('address\tfunction\tsource file\tname from\n')
            f.writelines('%s\t%s\t%s\t%s\n' % (*row, origin.get(row[1], 'not recorded')) for row in rows)
        print('%-14s %d functions' % (target, len(rows)))


if __name__ == '__main__':
    main()
