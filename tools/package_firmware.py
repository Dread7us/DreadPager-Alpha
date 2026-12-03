"""Package only clean, source-built firmware; never device readbacks or settings."""
from pathlib import Path
import hashlib,json,re,subprocess
root=Path(__file__).resolve().parents[1]
assert not (root/'src/AppLocal.h').exists(),'Private configuration must not enter public firmware packages'
build=root/'.pio/build/tlora_pager_sx1262';out=root/'dist-firmware'
app=(build/'firmware.bin').read_bytes();factory=(build/'firmware.factory.bin').read_bytes()
version=re.search(r'^#define DREAD_VERSION "([0-9.]+)"', (root/'src/AppConfig.h').read_text(),re.M)[1]
assert factory[0x10000:]==app and ('ALPHA / '+version).encode() in app
assert len(factory)<16*1024*1024 and factory[0]==0xe9 and app[0]==0xe9
files={name:(build/name).read_bytes() for name in ('firmware.bin','firmware.factory.bin','firmware.elf','bootloader.bin','partitions.bin')}
files['boot_app0.bin']=factory[0xe000:0x10000]
out.mkdir(exist_ok=True)
assert not any(p.name not in {*files,'BUILD.json','SHA256SUMS'} for p in out.iterdir()),'Unexpected file in package output'
manifest={'version':version,'target':'tlora_pager_sx1262','source_commit':subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],text=True).strip(),'artifacts':{}}
for name,data in files.items():
 (out/name).write_bytes(data)
 manifest['artifacts'][name]={'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
(out/'BUILD.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
(out/'SHA256SUMS').write_text(''.join(v['sha256']+'  '+name+'\n' for name,v in manifest['artifacts'].items()),encoding='utf8')
print('Packaged clean firmware for',manifest['target'],'at',manifest['source_commit'])
