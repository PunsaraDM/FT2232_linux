#!/usr/bin/env python3
"""Build an offline archive without redistributing D2XX binaries or FTDI PDFs."""
from pathlib import Path
import tarfile,hashlib,json
root=Path(__file__).resolve().parents[1]
out=root.parent/'FTCJTAG_Linux_offline.tar.gz'
selected=[]
for folder in ['src','include','scripts','tests','upstream','LICENSES']:
    selected.extend(p for p in (root/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts)
selected.extend(p for p in root.glob('*.md'))
selected.append(root/'DEPENDENCIES.json')
selected.append(root/'Makefile')
selected.extend(p for p in (root/'third_party/d2xx/include').glob('*.h'))
selected.extend(root/'build'/p for p in ['release/libftcjtag.so','debug/libftcjtag.so','environment.txt','verification.log','sanitizers.log','offline-package.log'])
selected.extend(root/'build'/p for p in ['test_ftcjtag','test_jtag_idcode','test_d2xx','test_mpsse','test_smoke'])
selected.extend(root/'docs'/p for p in ['DUT_VERIFICATION.md','ACQUISITION.md','d2xx-extracted-hashes.json','upstream-port.diff'])
records={p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(set(selected))}
manifest=root/'PACKAGE_SHA256.json';manifest.write_text(json.dumps(records,indent=2)+'\n');selected.append(manifest)
with tarfile.open(out,'w:gz') as tar:
    def permissions(info):
        relative=info.name[len('FTCJTAG_Linux/'):]
        executable=relative.startswith('build/test_') or relative.endswith(('.sh','.py','.so'))
        info.mode=0o755 if executable else 0o644
        info.uid=info.gid=0;info.uname=info.gname=''
        return info
    for p in sorted(set(selected)):
        tar.add(p,arcname='FTCJTAG_Linux/'+p.relative_to(root).as_posix(),recursive=False,filter=permissions)
with tarfile.open(out) as tar:
    for path,hash_value in records.items():
        data=tar.extractfile('FTCJTAG_Linux/'+path).read()
        assert hashlib.sha256(data).hexdigest()==hash_value,path
    assert not any('/third_party/d2xx/lib/' in n for n in tar.getnames())
checksum=hashlib.sha256(out.read_bytes()).hexdigest()
out.with_suffix(out.suffix+'.sha256').write_text(checksum+'  '+out.name+'\n')
print(str(out));print('SHA256 '+checksum);print('%d verified files; D2XX binaries and reference PDFs excluded'%len(selected))
