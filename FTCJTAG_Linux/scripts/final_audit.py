#!/usr/bin/env python3
"""Validate delivered bytes and source provenance without running hardware."""
import hashlib,json,tarfile,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
archive=root.parent/'FTCJTAG_Linux_offline.tar.gz'
with zipfile.ZipFile(root/'downloads/ftcjtag-source.zip') as source:
    for name in source.namelist():
        if not name.endswith('/'):
            assert source.read(name)==(root/'upstream/ftcjtag'/Path(name).name).read_bytes(),name
print('PASS: retained upstream source is byte-identical to the official acquired ZIP')
with tarfile.open(archive) as package:
    files=package.getnames()
    manifest=json.load(package.extractfile('FTCJTAG_Linux/PACKAGE_SHA256.json'))
    for path,digest in manifest.items():
        assert hashlib.sha256(package.extractfile('FTCJTAG_Linux/'+path).read()).hexdigest()==digest,path
    assert 'FTCJTAG_Linux/Makefile' in files
    assert not any('/third_party/d2xx/lib/' in p or p.endswith('.pdf') or '/build/mock' in p for p in files)
    for path in ['build/test_smoke','build/test_ftcjtag','scripts/check_offline.sh']:
        assert package.getmember('FTCJTAG_Linux/'+path).mode&0o111,path
digest=hashlib.sha256(archive.read_bytes()).hexdigest()
assert archive.with_suffix(archive.suffix+'.sha256').read_text().split()[0]==digest
print('PASS: final package manifest, source/Makefile inclusion, permissions and binary/PDF exclusions')
print('Package SHA256: '+digest)
