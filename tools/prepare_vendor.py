"""Fetch immutable official hardware library and apply checksum-guarded overlays."""
import hashlib,json,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
manifest=json.loads((root/'patches/manifest.json').read_text())
dest=root/'vendor/LilyGoLib'
if not dest.exists():
 dest.parent.mkdir(exist_ok=True)
 subprocess.run(['git','clone','--no-checkout','--filter=blob:none',manifest['upstream'],str(dest)],check=True)
 subprocess.run(['git','-C',str(dest),'checkout','--detach',manifest['commit']],check=True)
head=subprocess.check_output(['git','-C',str(dest),'rev-parse','HEAD'],text=True).strip()
if head!=manifest['commit']:raise SystemExit('Unexpected hardware library commit; refusing to overwrite.')
for relative,item in manifest['files'].items():
 target=dest/relative;current=hashlib.sha256(target.read_bytes()).hexdigest()
 if current not in (item['before_sha256'],item['after_sha256']):raise SystemExit('Unexpected vendor modification: '+relative)
 data=(root/item['overlay']).read_bytes()
 if hashlib.sha256(data).hexdigest()!=item['after_sha256']:raise SystemExit('Overlay checksum mismatch: '+relative)
 target.write_bytes(data)
print('Official LilyGoLib commit and both overlays verified.')
