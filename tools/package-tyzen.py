"""Build the wrapped ProsperoStore archive from a clean application build."""
from pathlib import Path
import json,zipfile,hashlib
root=Path(__file__).resolve().parents[1]
meta=json.loads((root/'sce_sys/param.json').read_text())
tid=meta['titleId']
app=root/'dist'/tid
assert tid=='PPSA97425' and meta['contentVersion']=='01.038.000'
assert meta['applicationCategoryType']==65536
assert all(x['titleName']=='TyzenTube' for x in meta['localizedParameters'].values() if isinstance(x,dict))
for name in ('sce_sys/param.json','sce_sys/icon0.png','sce_sys/pic0.dds','sce_sys/pic1.dds','assets/icons/textures.bin','assets/icons/logo.png','assets/icons/cinema.png'):
    assert (app/name).read_bytes()==(root/name).read_bytes(),name
for name in ('eboot.bin','sce_module/libc.prx'):assert (app/name).is_file()
archive=root/'dist/wrapped/PPSA97425.zip'
archive.parent.mkdir(exist_ok=True)
def files(base):
    return [p for p in sorted(base.rglob('*')) if p.is_file()]
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=3) as z:
    def add(f,name):
        assert not f.is_symlink() and f.name not in {'auth.json','settings.bin','yt-token.json','resume.txt','.env'}
        assert not f.name.startswith(('export-','profile-')) and f.suffix not in {'.log','.pem','.key'}
        entry=zipfile.ZipInfo(tid+'/'+name)
        entry.create_system=3
        entry.external_attr=0o100777<<16
        z.writestr(entry,f.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=3)
    for f in files(app):
        name=f.relative_to(app).as_posix()
        assert name=='eboot.bin' or name.startswith(('sce_sys/','sce_module/','assets/')),name
        add(f,name)
    for name in ('LICENSE','LICENSE-VacuumTube.txt','THIRD_PARTY_NOTICES.md','README.md','release/NOTES.md'):
        add(root/name,'notices/'+Path(name).name)
    notices=root/'release/third-party'
    for f in files(notices):add(f,'notices/'+f.relative_to(notices).as_posix())
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
    assert all(x.filename.startswith(tid+'/') and (x.external_attr>>16)&511==511 for x in z.infolist())
    b=z.read(tid+'/eboot.bin')
    assert all(x in b for x in (b'TyzenTube',b'v1.38.0',b'Profile exported',b'Audio visualizer',b'Watch queue'))
    assert b'TizenTube' not in b
    print(len(z.namelist()),'files',hashlib.sha256(archive.read_bytes()).hexdigest(),archive)
