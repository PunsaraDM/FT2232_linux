#!/usr/bin/env bash
# Run on an internet-connected Linux machine. Source builds and tests do not call this script.
set -euo pipefail
cd "$(dirname "$0")/.."
references=0
if [[ ${1:-} == --references ]]; then references=1; elif [[ $# != 0 ]]; then echo 'Usage: bash scripts/download_dependencies.sh [--references]' >&2; exit 2; fi
while IFS=$'\t' read -r path url hash; do
  if [[ $path == docs/* && $references == 0 ]]; then continue; fi
  mkdir -p "$(dirname "$path")"
  if [[ ! -f $path ]]; then
    curl --fail --location --retry 2 --connect-timeout 15 --max-time 180 "$url" -o "$path.part"
    printf '%s  %s\n' "$hash" "$path.part" | sha256sum --check -
    mv "$path.part" "$path"
  fi
  printf '%s  %s\n' "$hash" "$path" | sha256sum --check -
done < scripts/download_catalog.tsv
python3 - <<'PY'
from pathlib import Path
import zipfile,tarfile,shutil
root=Path.cwd()
with zipfile.ZipFile('downloads/ftcjtag-source.zip') as z:
    assert z.testzip() is None
    for name in z.namelist():
        p=Path(name)
        if p.is_absolute() or '..' in p.parts:raise SystemExit('Unsafe archive path')
        if name.endswith('/'):continue
        dest=root/'upstream/ftcjtag'/p.name
        data=z.read(name)
        if dest.exists() and dest.read_bytes()!=data:raise SystemExit('Refusing to overwrite changed upstream file: '+str(dest))
        dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
with tarfile.open('downloads/d2xx-1.4.33.tgz') as t:
    for member,dest in [('linux-x86_64/ftd2xx.h','include/ftd2xx.h'),('linux-x86_64/WinTypes.h','include/WinTypes.h'),('linux-x86_64/libftd2xx.so.1.4.33','lib/libftd2xx.so.1.4.33'),('linux-x86_64/release-notes.txt','release-notes.txt'),('linux-x86_64/README.pdf','README.pdf')]:
        p=root/'third_party/d2xx'/dest;p.parent.mkdir(parents=True,exist_ok=True)
        data=t.extractfile(member).read()
        if p.exists() and p.read_bytes()!=data:raise SystemExit('Refusing to overwrite different D2XX file: '+str(p))
        p.write_bytes(data)
    link=root/'third_party/d2xx/lib/libftd2xx.so'
    target='libftd2xx.so.1.4.33'
    if not link.exists():link.symlink_to(target)
print('Verified official archives; extracted original source and matched D2XX 1.4.33 headers/library locally.')
PY
