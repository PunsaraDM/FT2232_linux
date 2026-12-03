#!/usr/bin/env bash
set -euo pipefail
archive=$(realpath "${1:?offline archive required}")
headers=$(realpath "${2:?existing D2XX headers directory required}")
driver=$(realpath "${3:?existing D2XX library directory required}")
temp=$(mktemp -d /tmp/ftcjtag-offline.XXXXXX)
trap 'rm -rf -- "$temp"' EXIT
tar -xzf "$archive" -C "$temp"
cd "$temp/FTCJTAG_Linux"
python3 - <<'PY'
import hashlib,json
from pathlib import Path
for path,digest in json.loads(Path('PACKAGE_SHA256.json').read_text()).items():
    assert hashlib.sha256(Path(path).read_bytes()).hexdigest()==digest,path
assert not Path('third_party/d2xx/lib/libftd2xx.so').exists()
print('PASS: offline archive file checksums and exclusion of third-party binaries')
PY
# A fresh build uses only the supplied source and the explicitly selected external driver/header pair.
make clean
make release hardware test D2XX_INCLUDE="$headers" D2XX_LIB="$driver" D2XX_RUNPATH="\$\$ORIGIN:$driver"
echo 'PASS: extracted offline package rebuilt and tested without dependency downloads'
