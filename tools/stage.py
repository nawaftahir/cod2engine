#!/usr/bin/env python3
"""stage.py <target dir>: lay the source tree out in <target>/build/cod2src, the folder the retail paths start from.

The retail tree had the TOP folders next to src, so src/radiant is staged as radiant, src/qcommon as src/qcommon.

Only files whose content changed are written, so make rebuilds exactly what an edit touches. build/files.lst is the file list build/deps.awk reads.
"""
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOP = ('libwww', 'common', 'libs', 'radiant', 'cod2rad', 'cod2map', 'EffectsEd', 'asset_manager')


def files(top, sub=''):
    for path, _, names in os.walk(os.path.join(top, sub)):
        for name in names:
            full = os.path.join(path, name)
            yield os.path.relpath(full, top), full


def tree(top):
    """The files below top/src under their retail paths."""
    return {rel[4:] if rel.split('/')[1] in TOP else rel: full for rel, full in files(top, 'src')}


def stage(target):
    dst = os.path.join(target, 'build', 'cod2src')
    want = tree(ROOT)
    changed = 0
    for rel, full in want.items():
        out = os.path.join(dst, rel)
        data = open(full, 'rb').read()
        if not os.path.isfile(out) or open(out, 'rb').read() != data:
            os.makedirs(os.path.dirname(out), exist_ok=True)
            with open(out, 'wb') as f:
                f.write(data)
            changed += 1
    for rel, full in list(files(dst)):
        if rel not in want:
            os.unlink(full)
    with open(os.path.join(target, 'build', 'files.lst'), 'w') as f:
        f.writelines('build/cod2src/%s\n' % rel for rel in sorted(want))
    shutil.copy(os.path.join(ROOT, 'tools', 'deps.awk'), os.path.join(target, 'build'))
    return changed


if __name__ == '__main__':
    stage(os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else '.'))
