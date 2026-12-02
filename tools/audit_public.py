"""Fail closed on private/device artifacts and common credential formats.
Use alongside a dedicated secret scanner; this is an additional publication guard.
"""
from pathlib import Path
import re,subprocess
root=Path(__file__).resolve().parents[1]
if (root/'.git').exists():
 paths=[root/p for p in subprocess.check_output(['git','-C',str(root),'ls-files'],text=True).splitlines()]
else:
 paths=[p for p in root.rglob('*') if p.is_file() and not any(x in p.relative_to(root).parts for x in ('.git','.pio','vendor','build','__pycache__'))]
if not paths:raise SystemExit("No tracked files to audit; stage the public tree first.")
errors=[]
for p in paths:
 rel=p.relative_to(root).as_posix()
 if (p.name!='partitions.csv' and p.suffix.lower() in ('.bin','.elf','.img','.pcap','.csv','.log','.cache','.zip')) or p.name in ('AppLocal.h','.env') or any(x in p.relative_to(root).parts for x in ('recovery','private','captures','logs')):errors.append(rel+': private artifact')
 if p.stat().st_size>2000000:errors.append(rel+': unexpected large file')
 if p.suffix.lower() in ('.png','.jpg','.jpeg'):continue
 text=p.read_text(errors='replace')
 for pattern in (r'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----',r'gh[pousr]_[A-Za-z0-9]{30,}',r'github_pat_[A-Za-z0-9_]{40,}',r'AKIA[0-9A-Z]{16}',r'C:\\Users\\'):
  if re.search(pattern,text):errors.append(rel+': prohibited credential or local path pattern')
if errors:raise SystemExit('Public audit failed:\n'+'\n'.join(errors))
print('PASS: '+str(len(paths))+' public files; no private artifacts or prohibited credential patterns.')
