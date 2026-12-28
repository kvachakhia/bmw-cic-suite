"""One FAT32 USB installer: CFW + the apps.

python make_installer.py CFW-usb.zip notices_dir out.zip app.zip [app.zip ...]
Every app ZIP may hold plugins/<id>/... or <id>/... at its root. Nothing is deployed.
"""
import sys, zipfile
from pathlib import Path

cfw, notices, out = map(Path, sys.argv[1:4])
apps = [Path(p) for p in sys.argv[4:]]
seen = set()
def add(z, name, data, mode=0o100644):
    if name in seen: raise SystemExit('duplicate: ' + name)
    seen.add(name)
    info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0)); info.create_system = 3
    info.external_attr = mode << 16
    z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED)

with zipfile.ZipFile(out, 'w') as z:
    with zipfile.ZipFile(cfw) as a:
        for i in a.infolist():
            if not i.is_dir(): add(z, i.filename, a.read(i), (i.external_attr >> 16) or 0o100644)
    for app in apps:
        with zipfile.ZipFile(app) as a:
            for i in a.infolist():
                if i.is_dir() or i.filename == 'receipt.json': continue
                name = i.filename if i.filename.startswith('plugins/') else 'plugins/' + i.filename
                add(z, name, a.read(i), (i.external_attr >> 16) or 0o100644)
    for f in sorted(Path(notices).rglob('*')):
        if f.is_file(): add(z, 'NOTICES/' + f.relative_to(notices).as_posix(), f.read_bytes())
print(out, len(seen), 'files')
