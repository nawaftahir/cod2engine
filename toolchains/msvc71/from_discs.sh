#!/bin/sh
# Make msvc710.tar.gz (compiler, MFC 7.1, Windows SDK) and binaries/mfclib/ (for asset_manager) from the two Visual Studio .NET 2003 discs.
#   from_discs.sh VSPROD1.7z VSPROD2.7z [disc 1 of Visual Studio .NET 2002, for the vc70 folders of mp-1.3 and sp-1.3]
# The files are the ones on archive.org, see README.md. Needs docker and about 4 GB of free space.
set -e
[ $# = 2 ] || [ $# = 3 ] || { sed -n 2,4p "$0"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
top=$(cd "$here/../.." && pwd)
mkdir -p "$top/binaries/mfclib" "$top/targets/mp-1.3/vc70" "$top/targets/sp-1.3/vc70"
docker run --rm -i -v "$(realpath "$1"):/1.7z:ro" -v "$(realpath "$2"):/2.7z:ro" -v "$here:/out" -v "$top/binaries/mfclib:/mfclib" -v "$top/targets:/targets" \
    ${3:+-v "$(realpath "$3"):/3.7z:ro"} debian:bookworm-slim sh -e <<'EOF'
apt-get update -qq && apt-get install -y -qq p7zip-full cabextract msitools python3 >/dev/null 2>&1
mkdir /w && cd /w
for n in 1 2 3; do
    [ -e /$n.7z ] || continue
    7z x -y -o$n /$n.7z >/dev/null
    # raw CD image: every 2448-byte sector holds 2048 bytes of data after a 16-byte header
    python3 -c 'import sys
with open(sys.argv[1], "rb") as i, open(sys.argv[2], "wb") as o:
    while s := i.read(2448): o.write(s[16:2064])' $n/*/image/*.mdf $n.iso
    7z x -y -odisc$n $n.iso >/dev/null
    rm -rf $n $n.iso
done
vs="Program Files/Microsoft Visual Studio .NET 2003"
mkdir msvc710
cp -r "disc1/$vs/Vc7" msvc710/
cp "disc1/$vs/Common7/IDE/mspdb71.dll" "disc2/$vs/Common7/IDE/msobj71.dll" "disc1/$vs/Common7/IDE/msvcr71.dll" disc1/msvcp71.dll msvc710/Vc7/bin/
cp "disc2/$vs/Vc7/atlmfc/lib/mfc71.lib" "disc2/$vs/Vc7/atlmfc/lib/mfcs71.lib" /mfclib/
if [ -d disc3 ]; then
    old="disc3/Program Files/Microsoft Visual Studio .NET"
    for t in mp-1.3 sp-1.3; do
        for f in cl.exe c1.dll c1xx.dll c2.dll lib.exe link.exe; do cp "$old/Vc7/bin/$f" /targets/$t/vc70/; done
        cp "$old/Common7/IDE/mspdb70.dll" /targets/$t/vc70/
        chown -R --reference=/targets /targets/$t/vc70
    done
fi
# the Windows SDK is in the installer: cabinets with files named by key, and tables with the real paths
mkdir streams flat
(cd streams && 7z x -y ../disc1/vs_setup.msi >/dev/null)
find streams -type f | while read -r f; do
    [ "$(head -c4 "$f" | tr -d '\0')" = MSCF ] && cabextract -q -d flat "$f" >/dev/null 2>&1 || true
done
for t in File Component Directory; do msiinfo export disc1/vs_setup.msi $t > $t.tsv; done
python3 - <<'PY'
import pathlib, shutil
def table(n):
    return [l.rstrip("\r\n").split("\t") for l in open(n + ".tsv", encoding="latin1")][3:]
long = lambda s: s.split("|")[-1]
comp = {r[0]: r[2] for r in table("Component")}
dirs = {r[0]: (r[1], long(r[2].split(":")[0])) for r in table("Directory")}
def path(d):
    parts = []
    while d in dirs and dirs[d][0] not in ("", d):
        if dirs[d][1] != ".": parts.append(dirs[d][1])
        d = dirs[d][0]
    return parts[::-1]
flat = {p.name.lower(): p for p in pathlib.Path("flat").rglob("*") if p.is_file()}
fix = {"include": "Include", "lib": "Lib"}  # the installer spells them both ways
n = 0
for r in table("File"):
    p = path(comp[r[1]])
    if "PlatformSDK" in p and r[0].lower() in flat:
        p = p[p.index("PlatformSDK"):]
        p = [fix.get(x, x) if i == 1 else x for i, x in enumerate(p)]
        out = pathlib.Path("msvc710/Vc7", *p, long(r[2])); out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(flat[r[0].lower()], out); n += 1
print("Windows SDK files:", n)
PY
tar czf /out/msvc710.tar.gz msvc710 && chown --reference=/out /out/msvc710.tar.gz /mfclib/*.lib
EOF
ls -l "$here/msvc710.tar.gz" "$top/binaries/mfclib" "$top/targets/mp-1.3/vc70"
