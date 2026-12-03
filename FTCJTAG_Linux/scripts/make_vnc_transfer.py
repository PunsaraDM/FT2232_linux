#!/usr/bin/env python3
"""Generate lossless clipboard-sized text parts and their standalone decoder."""
import base64,gzip,hashlib,io,json,pprint,shutil,textwrap
from pathlib import Path

root=Path(__file__).resolve().parents[1]
stage=root.parent/'FTCJTAG_Linux_minimal'
dest=stage/'vnc_transfer'
dest.mkdir(exist_ok=True)
libraries=[]
for name,source in [
        ('libftcjtag.so',stage/'build/release/libftcjtag.so'),
        ('libftd2xx.so',root/'third_party/d2xx/lib/libftd2xx.so.1.4.33')]:
    data=source.read_bytes()
    buffer=io.BytesIO()
    with gzip.GzipFile(fileobj=buffer,mode='wb',filename='',mtime=0,compresslevel=9) as out:
        out.write(data)
    compressed=buffer.getvalue()
    encoded=base64.b64encode(compressed).decode('ascii')
    chunks=[encoded[i:i+49152] for i in range(0,len(encoded),49152)]
    record={'filename':name,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest(),
            'gzip_sha256':hashlib.sha256(compressed).hexdigest(),'parts':[]}
    for index,chunk in enumerate(chunks,1):
        partname='{}.part{:03d}.txt'.format(name,index)
        content='FTCJTAG-VNC-TEXT 1\nFile: {}\nPart: {}/{}\nBEGIN BASE64 GZIP\n{}\nEND BASE64 GZIP\n'.format(
            name,index,len(chunks),'\n'.join(textwrap.wrap(chunk,76)))
        with (dest/partname).open('w',encoding='ascii',newline='\n') as out:out.write(content)
        assert (dest/partname).stat().st_size<50*1024
        record['parts'].append({'filename':partname,'number':index,'characters':len(chunk),
                                'sha256':hashlib.sha256(chunk.encode('ascii')).hexdigest()})
    libraries.append(record)
decoder=(root/'packaging/minimal/restore_libraries.py').read_text(encoding='utf8')
marker='LIBRARIES = []  # populated by make_vnc_transfer.py'
assert decoder.count(marker)==1
decoder=decoder.replace(marker,'LIBRARIES = '+pprint.pformat(libraries,width=100))
with (dest/'restore_libraries.py').open('w',encoding='utf8',newline='\n') as out:out.write(decoder)
shutil.copyfile(root/'packaging/minimal/VNC_README.txt',dest/'README.txt')
shutil.copyfile(root/'LICENSES/libusb-LGPL-2.1.txt',stage/'LICENSES/libusb-LGPL-2.1.txt')
print(json.dumps(libraries,indent=2))
