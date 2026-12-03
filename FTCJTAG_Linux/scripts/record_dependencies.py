#!/usr/bin/env python3
"""Record hashes of locally acquired files; never substitutes for downloading."""
import hashlib,json,zipfile,tarfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
base='https://www.ftdichip.cn/Support/Documents/'
items=[
 ('downloads/ftcjtag-source.zip','https://www.ftdichip.cn/Support/SoftwareExamples/MPSSE/FTCJTAG/FTCJTAG_Source.zip','FTCJTAG 2.0 (official page release 2.0.0)','Source; modification and redistribution permitted with intact FTDI copyright'),
 ('downloads/d2xx-1.4.33.tgz','https://www.ftdichip.cn/Drivers/D2XX/Linux/libftd2xx-linux-x86_64-1.4.33.tgz','D2XX 1.4.33, README dated 2025-03-18','FTDI parts only; preserve license. Binary embeds libusb; excluded from deployment archive pending LGPL compliance'),
 ('docs/references/AN_110.pdf',base+'AppNotes/AN_110_Programmers_Guide_for_High_Speed_FTCJTAG_DLL.pdf','AN_110 1.2, 2009-03-18','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/AN_108.pdf',base+'AppNotes/AN_108_Command_Processor_for_MPSSE_and_MCU_Host_Bus_Emulation_Modes.pdf','AN_108 1.5, 2011-09-09','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/AN_135.pdf',base+'AppNotes/AN_135_MPSSE_Basics.pdf','AN_135 1.1, 2010-03-12','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/AN_129.pdf',base+'AppNotes/AN_129_FTDI_Hi_Speed_USB_To_JTAG_Example.pdf','AN_129 1.1, 2011-09-02','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/AN_220.pdf',base+'AppNotes/AN_220_FTDI_Drivers_Installation_Guide_for_Linux.pdf','AN_220 2.1, 2017-06-07','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/D2XX_Programmers_Guide.pdf',base+"ProgramGuides/D2XX_Programmer's_Guide(FT_000071).pdf",'D2XX Guide 1.4, 2019-06-24','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/DS_FT2232H.pdf',base+'DataSheets/ICs/DS_FT2232H.pdf','FT2232H datasheet 2.9','Copyright FTDI; no document redistribution grant established'),
 ('docs/references/Original_FTCJTAG_Guide.html','https://www.ftdichip.cn/Support/Knowledgebase/jtagintroduction.htm','Original FTCJTAG guide introduction; HTML has no stated revision','Copyright FTDI; only introductory page acquired, older standalone PDF unavailable'),
 ('downloads/mirror-evaluated-unused.zip','https://codeload.github.com/abrahanlp/FTCJTAG-by-FP/zip/refs/heads/main','Mirror evaluated, NOT used for the port','Contains FTDI source license plus repository MIT license; no mirror code in production'),
]
records=[]
for path,url,version,license_text in items:
    p=root/path
    if not p.is_file():raise SystemExit('Missing acquisition: '+str(p))
    data=p.read_bytes()
    if path.endswith('.zip'):
        with zipfile.ZipFile(p) as z:
            assert z.testzip() is None
            members=z.namelist()
    elif path.endswith('.tgz'):
        with tarfile.open(p) as t:members=t.getnames()
    else:
        assert data.startswith(b'%PDF') if path.endswith('.pdf') else b'<html' in data.lower()
        members=[]
    records.append(dict(path=path,url=url,version=version,sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),license=license_text,members=members))
(root/'DEPENDENCIES.json').write_text(json.dumps(records,indent=2)+'\n')
lines=['# Dependency manifest','','Acquired on 2026-12-03. `DEPENDENCIES.json` also records sizes, licensing notes and complete archive contents. SHA-256 values identify acquired bytes; no independent FTDI archive signatures were available.','','| File | Version | SHA-256 |','|---|---|---|']
for r in records:lines.append('| '+r['path']+' | '+r['version']+' | `'+r['sha256']+'` |')
lines+=['','See [docs/ACQUISITION.md](docs/ACQUISITION.md) for verification details, unavailable acquisitions and redistribution decisions.','','## Exact source URLs','']
for r in records:lines.append('- '+r['path']+': '+r['url'])
(root/'DEPENDENCIES.md').write_text('\n'.join(lines)+'\n')
with (root/'scripts/download_catalog.tsv').open('w',newline='\n') as f:
    for r in records:
        if 'mirror-' in r['path']:continue
        f.write('\t'.join([r['path'],r['url'],r['sha256']])+'\n')
derived=[]
for p in sorted((root/'third_party/d2xx').rglob('*')):
    if p.is_file():derived.append({'path':p.relative_to(root).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'from':'downloads/d2xx-1.4.33.tgz'})
(root/'docs/d2xx-extracted-hashes.json').write_text(json.dumps(derived,indent=2)+'\n')
header=(root/'third_party/d2xx/include/ftd2xx.h').read_text()
(root/'LICENSES/FTDI-D2XX.txt').write_text(header[:header.index('Module Name:')].replace('/*++','').strip()+'\n')
