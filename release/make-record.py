"""Run alongside the application ZIP before submitting to the catalog."""
import argparse,hashlib,json,re
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('repository',help='GitHub owner/repository')
p.add_argument('author',help='Public developer credit')
p.add_argument('--artifact',type=Path,default=Path('TyzenTube-PS5-1.36.1.zip'))
args=p.parse_args()
if not re.fullmatch(r'[A-Za-z0-9-]+/[A-Za-z0-9_.-]+',args.repository) or not args.author.strip():p.error('Invalid repository or author')
base='https://github.com/'+args.repository
record=dict(titleid='PPSA97425',name='TyzenTube',kind='app',category='video',
    description='Native video client with profile layouts, a watch queue, a floating player and an audio spectrum.',
    license='GPL-3.0',author=args.author,version='1.36.1',source_repo=base,
    artifact_url=base+'/releases/download/v1.36.1/'+args.artifact.name,
    sha256=hashlib.sha256(args.artifact.read_bytes()).hexdigest(),
    icon_url='https://raw.githubusercontent.com/'+args.repository+'/v1.36.1/sce_sys/icon0.png')
print(json.dumps(record,indent=2,ensure_ascii=False))
