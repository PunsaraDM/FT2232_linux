#!/usr/bin/env python3
from pathlib import Path
import difflib
root=Path(__file__).resolve().parents[1]
changes=[]
for name in ['FTCJTAG.cpp','FTCJTAG.h','FT2232c.cpp','FT2232c.h','FT2232h.cpp','FT2232h.h','FT2232hMpsseJtag.cpp','FT2232hMpsseJtag.h']:
    folder='include' if name=='FTCJTAG.h' else 'src'
    changes.extend(difflib.unified_diff((root/'upstream/ftcjtag'/name).read_text(encoding='cp1252').splitlines(True),(root/folder/name).read_text(encoding='utf8').splitlines(True),fromfile='upstream/ftcjtag/'+name,tofile=folder+'/'+name))
(root/'docs/upstream-port.diff').write_text(''.join(changes),encoding='utf8')
