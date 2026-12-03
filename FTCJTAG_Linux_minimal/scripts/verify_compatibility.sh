#!/usr/bin/env bash
set -euo pipefail
lib=${1:-build/release/libftcjtag.so}
driver=${2:-third_party/d2xx/lib/libftd2xx.so}
for binary in "$lib" "$driver"; do
  echo "=== $binary ==="
  file "$binary"
  readelf -h "$binary"
  readelf -d "$binary"
  readelf --version-info "$binary"
  nm -D --defined-only "$binary"
  result=$(ldd -r "$binary" 2>&1)
  printf '%s\n' "$result"
  if grep -Eq 'not found|undefined symbol|version .* not found' <<<"$result"; then exit 1; fi
  python3 - "$binary" <<'PY'
import re,subprocess,sys
p=sys.argv[1]
h=subprocess.check_output(['readelf','-h',p],universal_newlines=True)
assert 'ELF64' in h and 'Advanced Micro Devices X86-64' in h,p
v=subprocess.check_output(['readelf','--version-info',p],universal_newlines=True)
for prefix,limit in [('GLIBC',(2,28)),('GLIBCXX',(3,4,25)),('CXXABI',(1,3,11))]:
    versions=[tuple(map(int,x.split('.'))) for x in re.findall(r'Name: '+prefix+r'_([0-9.]+)',v)]
    highest=max(versions) if versions else None
    print('%s maximum required: %s (Rocky 8 baseline %s)'%(prefix,highest,limit))
    assert highest is None or highest<=limit,(p,prefix,highest)
PY
done
readelf -d "$lib" | grep -q 'Shared library: \[libftd2xx.so\]'
readelf -d "$lib" | grep -F RUNPATH | grep -F '$ORIGIN'
bash scripts/verify_exports.sh "$lib"
echo 'PASS: x86-64 ELF, dependencies resolved, symbol versions within Rocky 8 baseline, origin RUNPATH'
