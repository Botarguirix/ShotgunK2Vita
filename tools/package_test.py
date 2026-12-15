"""Package only executable VPKs, symbols and review evidence; never game data."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import uuid
import zipfile
from validate_vpk import validate
from iteration_manifest import finalize

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--vpk-only',action='store_true',required=True)
p.add_argument('--steam-build',type=Path,default=None)
p.add_argument('--legacy-build',type=Path,default=None,help='Retired APK 1.5 variant; omit')
p.add_argument('--private-patches',action='store_true',help='Allow the owner-only embedded code patches; the delivery must never be published')
p.add_argument('--output',type=Path,help='New, nonexistent delivery directory')
a=p.parse_args()
version=re.search(r'set\(SG_BUILD_VERSION "([^"]+)"\)',(root/'CMakeLists.txt').read_text()).group(1)
steam_build=a.steam_build or root/'build-iterations'/version
items=[('steam',steam_build,'ShotgunKing2Vita-steam.vpk','SGKV00002')]
if a.legacy_build:items.append(('1.5',a.legacy_build,'ShotgunKing2Vita-performance.vpk','SGKV00001'))
checks={}
for variant,build,name,title in items:
    record=validate(build/name,require_art=True)
    if record['sfo'].get('TITLE_ID')!=title or record['sfo'].get('APP_VER')!=version:raise ValueError('Unexpected SFO identity')
    header=build/'generated/code_patches.h'
    if variant=='steam' and not a.private_patches and (not header.is_file() or '#define SG_CODE_PATCH_COUNT 0' not in header.read_text()):
        raise ValueError('Public packaging requires zero private code patches (use --private-patches for an owner-only delivery)')
    record['private_patches']=header.read_text().split('SG_CODE_PATCH_COUNT')[1].split()[0] if header.is_file() else 'unknown'
    with zipfile.ZipFile(build/name) as z:
        allowed={'eboot.bin','sce_sys/param.sfo','sce_sys/icon0.png','sce_sys/pic0.png','sce_sys/livearea/contents/bg0.png','sce_sys/livearea/contents/startup.png','sce_sys/livearea/contents/template.xml','performance.cfg','loader.bin'}
        if not set(z.namelist())<=allowed:raise ValueError('Unexpected VPK content')
        if z.read('eboot.bin')[:4]!=b'SCE\0':raise ValueError('Invalid SELF header')
    # Steam art is the owner's local, git-ignored extraction: valid for private delivery, never for GitHub.
    for asset in ['icon0.png','pic0.png','livearea/contents/bg0.png','livearea/contents/startup.png','livearea/contents/template.xml']:
        with zipfile.ZipFile(build/name) as z:
            if z.read('sce_sys/'+asset)!=(root/('private/livearea_steam' if variant=='steam' else 'private/livearea')/asset).read_bytes():raise ValueError('Artwork differs from the local LiveArea source')
    checks[variant]=record
out=a.output or root/'artifacts/iterations'/version
out.mkdir(parents=True,exist_ok=False)
for variant,build,name,title in items:
    shutil.copy2(build/name,out/name)
    debug=out/'debug'/variant;debug.mkdir(parents=True)
    for source,target in [('ShotgunKing2Vita','ShotgunKing2Vita.elf'),('ShotgunKing2Vita.map','ShotgunKing2Vita.map')]:shutil.copy2(build/source,debug/target)
snapshot=out/'source';snapshot.mkdir()
git=['git','-c','safe.directory='+root.as_posix(),'-C',str(root)]
if subprocess.check_output([*git,'status','--porcelain'],text=True).strip():
    raise ValueError('Commit the clean release tree before packaging')
tracked=subprocess.check_output([*git,'ls-files','-z']).decode().split('\0')
for name in filter(None,tracked):
    source=root/name
    if not source.is_file():raise ValueError('Missing tracked source file: '+name)
    target=snapshot/name;target.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(source,target)
(out/'validation.json').write_text(json.dumps(checks,indent=2),encoding='utf-8')
(out/'iteration.json').write_text(json.dumps({'version':version,'release':'iteration '+version,'upload_only':[item[2] for item in items],'private_patches':a.private_patches,'publishable':not a.private_patches},indent=2))
finalize(root,out,version,evidence_dir=root/'reports/iterations'/version)
print(str(out))
