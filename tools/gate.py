#!/usr/bin/env python3
"""gate.py [-j N] [target ...]: build the targets (default: all) and compare each binary with checksums.yml.

Your own copies of the retail files and SDK libraries go in binaries/ (see README.md). Exit code 0 only when
every binary is identical. Targets nothing changed for are skipped unless -f is given.
"""
import argparse
import concurrent.futures
import hashlib
import os
import re
import subprocess
import time

import stage

BIN = os.path.join(stage.ROOT, 'binaries')
TARGETS = {
    # target: (make goals, make arguments, {binary: path in the target folder})
    'lnxded-1.3': (['all'], {}, {'cod2_lnxded_1_3': 'build/cod2_lnxded_1_3'}),
    'mp-1.3': (['release'], {'ANCHOR': 'CoD2MP_s.exe', 'DXSDK': 'dxsdk_sum2004'},
               {'CoD2MP_s.exe': 'build/release/CoD2MP_s.exe'}),
    'mp-1.3-gfx': (['-f', 'gfx.mk', 'release'], {'ANCHOR': 'gfx_d3d_mp_x86_s.dll', 'DXSDK': 'dxsdk_sum2004'},
                   {'gfx_d3d_mp_x86_s.dll': 'build/gfx/release/gfx_d3d_mp_x86_s.dll'}),
    'sp-1.3': (['release'], {'ANCHOR': 'CoD2SP_s.exe', 'DXSDK': 'dxsdk_sum2004'},
               {'CoD2SP_s.exe': 'build/release/CoD2SP_s.exe'}),
    'sp-1.3-gfx': (['-f', 'gfx.mk', 'release'], {'DXSDK': 'dxsdk_sum2004'},
                   {'gfx_d3d_x86_s.dll': 'build/gfx/release/gfx_d3d_x86_s.dll'}),
    'gfxtools': (['release'], {'ANCHOR': 'gfx_d3d_tools.dll', 'DXSDK': 'dxsdk_sum2004'},
                 {'gfx_d3d_tools.dll': 'build/release/gfx_d3d_tools.dll'}),
    'cod2radiant': (['all'], {'ANCHOR': 'CoD2Radiant.exe', 'P4API': 'p4api'}, {'CoD2Radiant.exe': 'build/CoD2Radiant.exe'}),
    'effectsed': (['all'], {'ANCHOR': 'CoD2_EffectsEd.exe'}, {'CoD2_EffectsEd.exe': 'build/CoD2_EffectsEd.exe'}),
    'cod2rad': (['all'], {'ANCHOR': 'cod2rad.exe'}, {'cod2rad.exe': 'build/cod2rad.exe'}),
    'cod2rad64': (['all'], {'ANCHOR': 'cod2rad64.exe'}, {'cod2rad64.exe': 'build/cod2rad64.exe'}),
    'cod2map': (['all'], {'ANCHOR': 'cod2map.exe', 'D3DX9_LIB': 'd3dx9_aug2005.lib'}, {'cod2map.exe': 'build/cod2map.exe'}),
    'asset_manager': (['all'], {'ANCHOR': 'asset_manager.exe', 'MFCLIB': 'mfclib'}, {'asset_manager.exe': 'build/asset_manager.exe'}),
    'converter': (['all'], {'ANCHOR': 'converter.exe', 'P4API': 'p4api', 'VC6': 'vc6'}, {'converter.exe': 'build/converter.exe'}),
}


def folder(name):
    return os.path.join(stage.ROOT, 'targets', name.replace('-gfx', ''))


def tree_hash(name):
    """Hash of everything the target is built from: its staged tree, Makefile and lists."""
    h = hashlib.sha256()
    d = folder(name)
    for rel, full in sorted(stage.files(os.path.join(d, 'build', 'cod2src'))):
        if os.path.isfile(full) and not re.search(r'/(Release|p4)/', rel):
            h.update(rel.encode() + b'\0' + open(full, 'rb').read())
    for f in ('Makefile', 'gfx.mk', 'srcs.mk', 'x64/helpers.json'):
        if os.path.isfile(os.path.join(d, f)):
            h.update(open(os.path.join(d, f), 'rb').read())
    return h.hexdigest()


def run(name, force):
    d = folder(name)
    goals, args, outs = TARGETS[name]
    stamp = os.path.join(d, 'build', '.identical-' + name)
    start = time.time()
    if not force and os.path.isfile(stamp) and open(stamp).read() == tree_hash(name):
        return name, True, 'identical (unchanged)'
    log = os.path.join(d, 'build', name + '.gate.log')
    for path in outs.values():
        if os.path.isfile(os.path.join(d, path)):
            os.unlink(os.path.join(d, path))
    with open(log, 'w') as f:
        code = subprocess.run(['make', *goals, *('%s=%s' % (k, os.path.join(BIN, v)) for k, v in args.items())],
                              cwd=d, stdout=f, stderr=subprocess.STDOUT).returncode
    text = open(os.path.join(d, 'checksums.yml')).read()
    result = []
    for binary, path in outs.items():
        path = os.path.join(d, path)
        want = re.search(re.escape(binary) + r':\n(?:  .*\n)*?  sha256: (\w+)', text).group(1)
        if not os.path.isfile(path):
            result.append('NOT BUILT (make %d), see %s' % (code, os.path.relpath(log, stage.ROOT)))
        elif hashlib.sha256(open(path, 'rb').read()).hexdigest() != want:
            result.append('DIFFERENT')
    if not result:
        open(stamp, 'w').write(tree_hash(name))
    return name, not result, '%s (%.0f s)' % (', '.join(result) or 'identical', time.time() - start)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('targets', nargs='*', default=list(TARGETS))
    ap.add_argument('-j', type=int, default=2, help='targets built at the same time')
    ap.add_argument('-f', action='store_true', help='build even when nothing changed')
    a = ap.parse_args()
    for d in {folder(t) for t in a.targets}:
        os.makedirs(os.path.join(d, 'build'), exist_ok=True)
        stage.stage(d)
    # an exe and its renderer build in one folder, and staging would delete the other's temporary files: one after the other
    groups = {}
    for t in a.targets:
        groups.setdefault(folder(t), []).append(t)

    def build(names):
        bad = 0
        for t in names:
            name, ok, text = run(t, a.f)
            bad += not ok
            print('%-14s %s' % (name, text), flush=True)
        return bad

    with concurrent.futures.ThreadPoolExecutor(a.j) as pool:
        bad = sum(pool.map(build, groups.values()))
    raise SystemExit(bad != 0)


if __name__ == '__main__':
    main()
