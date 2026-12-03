#!/usr/bin/env python3
"""Prepare or seal a deliberately small deployment package; no development-tree deletion."""
import argparse,hashlib,json,shutil,subprocess,sys,tarfile
from pathlib import Path

root=Path(__file__).resolve().parents[1]
stage=root.parent/'FTCJTAG_Linux_minimal'
archive=root.parent/'FTCJTAG_Linux_offline_minimal.tar.gz'
files=[
    'src/FT2232c.cpp','src/FT2232c.h','src/FT2232h.cpp','src/FT2232h.h',
    'src/FT2232hMpsseJtag.cpp','src/FT2232hMpsseJtag.h','src/FTCJTAG.cpp',
    'src/linux_platform.cpp','src/linux_platform.h','src/stdafx.h',
    'include/FTCJTAG.h','third_party/d2xx/include/WinTypes.h',
    'third_party/d2xx/include/ftd2xx.h','LICENSES/FTDI-FTC-MPSSE.txt',
    'LICENSES/FTDI-D2XX.txt','scripts/exports.map','scripts/verify_exports.sh',
    'scripts/verify_compatibility.sh','tests/test_api_link.c','tests/test_smoke.c',
    'tests/test_ftcjtag.c','tests/test_jtag_idcode.c',
    'build/release/libftcjtag.so','build/test_smoke',
    'Makefile','README.md','DEPENDENCIES.txt','LICENSES/libusb-LGPL-2.1.txt',
    'vnc_transfer/README.txt','vnc_transfer/restore_libraries.py',
    'vnc_transfer/libftcjtag.so.part001.txt',
    'vnc_transfer/libftd2xx.so.part001.txt','vnc_transfer/libftd2xx.so.part002.txt',
    'vnc_transfer/libftd2xx.so.part003.txt','vnc_transfer/libftd2xx.so.part004.txt']

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

parser=argparse.ArgumentParser()
parser.add_argument('action',choices=['prepare','seal'])
args=parser.parse_args()
if args.action=='prepare':
    if stage.exists():raise SystemExit('Staging directory exists; refusing to overwrite it: '+str(stage))
    for name in files:
        if name=='DEPENDENCIES.txt' or name.startswith('vnc_transfer/'):continue
        src=root/'packaging/minimal'/name if name in ['Makefile','README.md'] else root/name
        dest=stage/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dest)
    deps=json.loads((root/'DEPENDENCIES.json').read_text())
    lines=['FTCJTAG 2.0 original source (official high-speed release 2.0.0)',
           'Linux port source retains original FTDI copyright notices; see LICENSES/.']
    for entry in deps:
        if entry['path'] in ['downloads/ftcjtag-source.zip','downloads/d2xx-1.4.33.tgz']:
            lines+=['','Version: '+entry['version'],'URL: '+entry['url'],'Archive SHA-256: '+entry['sha256']]
    lines+=['','Bundled D2XX 1.4.33 headers:']
    for name in ['ftd2xx.h','WinTypes.h']:
        p=stage/'third_party/d2xx/include'/name;lines.append(name+' SHA-256: '+sha(p))
    lines+=['','D2XX 1.4.33 is included as gzip/Base64 text for the requested copy to your own server.',
            'The decoded driver is unchanged. Use the existing verified driver by default.',
            'D2XX is for FTDI products only. Its downloaded package embeds libusb; complete',
            'LGPL materials for further binary redistribution were not established from that package.',
            'FTDI and libusb license notices are retained in LICENSES/.',
            'libusb 1.0.27 license source: https://raw.githubusercontent.com/libusb/libusb/v1.0.27/COPYING',
            'The source license permits modification/redistribution with intact FTDI notice.']
    (stage/'DEPENDENCIES.txt').write_text('\n'.join(lines)+'\n',encoding='utf8')
    print('Prepared '+str(stage));print('Strip only the staged shared library and smoke executable before sealing.')
else:
    subprocess.check_call([sys.executable,str(root/'scripts/make_vnc_transfer.py')])
    actual={p.relative_to(stage).as_posix() for p in stage.rglob('*') if p.is_file()}
    assert actual==set(files) or actual==set(files)|{'SHA256SUMS'},actual^set(files)
    sums=''.join(sha(stage/name)+'  '+name+'\n' for name in sorted(files))
    with (stage/'SHA256SUMS').open('w',encoding='ascii',newline='\n') as out:out.write(sums)
    names=sorted(files+['SHA256SUMS'])
    def permissions(info):
        name=info.name[len(stage.name)+1:]
        info.mode=0o755 if name.endswith(('.sh','.py','.so')) or name=='build/test_smoke' else 0o644
        info.uid=info.gid=0;info.uname=info.gname=''
        return info
    with tarfile.open(archive,'w:gz') as out:
        for name in names:out.add(stage/name,arcname=stage.name+'/'+name,filter=permissions,recursive=False)
    with tarfile.open(archive) as out:
        assert out.getnames()==[stage.name+'/'+name for name in names]
        for name in names:assert out.extractfile(stage.name+'/'+name).read()==(stage/name).read_bytes()
    with archive.with_suffix(archive.suffix+'.sha256').open('w',encoding='ascii',newline='\n') as out:
        out.write(sha(archive)+'  '+archive.name+'\n')
    print(str(archive));print(str(len(names))+' essential files, '+str(archive.stat().st_size)+' bytes')
    print('SHA-256: '+sha(archive))
