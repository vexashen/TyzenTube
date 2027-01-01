"""Run alongside the application ZIP before submitting to the catalog."""
import argparse,hashlib,json,re
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('repository',help='GitHub owner/repository')
p.add_argument('author',help='Public developer credit')
p.add_argument('--artifact',type=Path,default=Path('PPSA97425.zip'))
args=p.parse_args()
if not re.fullmatch(r'[A-Za-z0-9-]+/[A-Za-z0-9_.-]+',args.repository) or not args.author.strip():p.error('Invalid repository or author')
base='https://github.com/'+args.repository
record=dict(titleid='PPSA97425',name='TyzenTube',kind='app',category='video',
    description="A native premium YouTube client for PS5 homebrew featuring personalized profiles, SponsorBlock, a floating video player and an audio visualizer for music and podcast streaming. Inspired by SmartTube.",
    license='GPL-3.0',author=args.author,version='1.38.0',source_repo=base,
    artifact_url=base+'/releases/download/v1.38.0/'+args.artifact.name,
    sha256=hashlib.sha256(args.artifact.read_bytes()).hexdigest(),
    icon_url='https://raw.githubusercontent.com/'+args.repository+'/v1.38.0/sce_sys/icon0.png')
print(json.dumps(record,indent=2,ensure_ascii=False))
