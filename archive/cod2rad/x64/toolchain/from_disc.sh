#!/bin/sh
# Make vs8/ (64-bit compiler, C library, Windows SDK) from the Visual Studio 2005 Team Suite Beta 2 disc.
#   from_disc.sh MS-VisualStudio2005TeamSuite-Beta2.iso
# The disc is on archive.org, see ../README.md. Needs docker and about 2 GB of free space.
set -e
[ $# = 1 ] || { sed -n 2,4p "$0"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
docker run --rm -i -v "$(realpath "$1"):/disc.iso:ro" -v "$here:/out" debian:bookworm-slim sh -e <<'EOF'
apt-get update -qq && apt-get install -y -qq p7zip-full cabextract msitools python3 >/dev/null 2>&1
mkdir /w && cd /w
7z x -y -odisc /disc.iso vs/vs_setup.msi vs/msvcr80.dll vs/msvcp80.dll >/dev/null
for t in File Component Directory Media; do msiinfo export disc/vs/vs_setup.msi $t > $t.tsv; done
cat > plan.py <<'PY'
# which cabinet holds which file, and where the installer puts it
import re
def table(n):
    return [l.rstrip("\r\n").split("\t") for l in open(n + ".tsv", encoding="latin1")][3:]
long = lambda s: s.split("|")[-1]
comp = {r[0]: r[2] for r in table("Component")}
dirs = {r[0]: (r[1], long(r[2].split(":")[0])) for r in table("Directory")}
media = sorted((int(r[1]), r[3]) for r in table("Media"))  # "#x" is stored inside the installer, "" means loose files
def path(d):
    parts = []
    while d in dirs and dirs[d][0] not in ("", d):
        if dirs[d][1] != ".": parts.append(dirs[d][1])
        d = dirs[d][0]
    return "/".join(parts[::-1])
want = re.compile(r"/VC/(bin/(?!.*ia64)|include|lib/amd64)|PlatformSDK/(Include|Lib/AMD64)|Common7/IDE/ms[^/]*80|Common7/IDE/mspdb", re.I)
with open("plan.tsv", "w") as out:
    for r in table("File"):
        p = path(comp[r[1]]) + "/" + long(r[2])
        if want.search("/" + p):
            cab = next(c for last, c in media if int(r[7]) <= last)
            if cab: print(cab, r[0], p.split("Microsoft Visual Studio 8/")[-1].lower(), r[3], sep="\t", file=out)
PY
python3 plan.py
cut -f1 plan.tsv | sort -u > cabs.txt
grep -v '^#' cabs.txt | sed 's|^|vs/|' > names.txt
7z x -y -odisc /disc.iso @names.txt >/dev/null
grep '^#' cabs.txt | tr -d '#' | while read -r c; do msiinfo extract disc/vs/vs_setup.msi "$c" > "disc/vs/#$c"; done
mkdir x
xargs -P4 -I{} cabextract -q -d "x/{}" "disc/vs/{}" < cabs.txt
[ ! -e /out/vs8 ] || { echo 'vs8/ is already there'; exit 1; }
python3 - <<'PY'
import os, shutil
n = bad = 0
for l in open("plan.tsv"):
    cab, key, path, size = l.rstrip("\n").split("\t")
    src, dst = "x/%s/%s" % (cab, key), "/out/vs8/" + path
    if not os.path.exists(src) or os.path.getsize(src) != int(size):
        bad += 1; print("missing:", path); continue
    os.makedirs(os.path.dirname(dst), exist_ok=True); shutil.copyfile(src, dst); n += 1
print("files:", n, "missing:", bad)
PY
# the x64 compiler looks for these next to itself
b=/out/vs8/vc/bin/x86_amd64
cp disc/vs/msvcr80.dll disc/vs/msvcp80.dll $b/
cp /out/vs8/common7/ide/mspdb80.dll /out/vs8/common7/ide/msobj80.dll /out/vs8/common7/ide/mspdbsrv.exe $b/
chown -R --reference=/out /out/vs8
EOF
