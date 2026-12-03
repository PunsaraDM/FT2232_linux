#!/usr/bin/env python3
"""Restore two separate ELF libraries from copied text parts (Python 3.6+)."""
import argparse
import base64
import binascii
import gzip
import hashlib
from pathlib import Path
import re
import sys
import zlib

LIBRARIES = []  # populated by make_vnc_transfer.py


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_part(directory, library, part):
    path = directory / part['filename']
    if not path.is_file():
        raise ValueError('Missing text part: ' + str(path))
    text = path.read_text(encoding='utf-8-sig').replace('\r\n', '\n').strip()
    pattern = (r'FTCJTAG-VNC-TEXT 1\s+File: ([^\n]+)\s+'
               r'Part: ([0-9]+)/([0-9]+)\s+BEGIN BASE64 GZIP\s+'
               r'([A-Za-z0-9+/=\s]+)\s+END BASE64 GZIP')
    match = re.fullmatch(pattern, text)
    if not match:
        raise ValueError('Invalid text format in ' + path.name + '; copy the complete block')
    name, number, total, payload = match.groups()
    if (name.strip() != library['filename'] or int(number) != part['number']
            or int(total) != len(library['parts'])):
        raise ValueError('Wrong library or part number in ' + path.name)
    payload = ''.join(payload.split())
    if len(payload) != part['characters'] or sha(payload.encode('ascii')) != part['sha256']:
        raise ValueError('Copy/checksum error in ' + path.name + '; copy that part again')
    return payload


def restore(input_dir, output_dir):
    # Validate both libraries completely before creating output files.
    decoded = []
    for library in LIBRARIES:
        payload = ''.join(read_part(input_dir, library, part) for part in library['parts'])
        compressed = base64.b64decode(payload.encode('ascii'), validate=True)
        if sha(compressed) != library['gzip_sha256']:
            raise ValueError('Compressed data checksum failed: ' + library['filename'])
        data = gzip.decompress(compressed)
        if len(data) != library['bytes'] or sha(data) != library['sha256']:
            raise ValueError('Restored binary checksum failed: ' + library['filename'])
        if not data.startswith(b'\x7fELF'):
            raise ValueError('Restored file is not ELF: ' + library['filename'])
        dest = output_dir / library['filename']
        if dest.exists() and dest.read_bytes() != data:
            raise ValueError('Refusing to overwrite different existing file: ' + str(dest))
        decoded.append((dest, data))
    output_dir.mkdir(parents=True, exist_ok=True)
    for dest, data in decoded:
        if not dest.exists():
            with dest.open('xb') as out:
                out.write(data)
            dest.chmod(0o755)
        if sha(dest.read_bytes()) != sha(data):
            raise ValueError('Output verification failed: ' + str(dest))
        print('Verified: {} ({} bytes, SHA-256 {})'.format(dest, len(data), sha(data)))
    print('Done: restored two separate shared libraries. No existing system driver was replaced.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input-dir', type=Path, default=Path(__file__).resolve().parent,
                        help='directory containing all five copied .txt parts')
    parser.add_argument('--output-dir', type=Path, default=Path.cwd() / 'restored_libs',
                        help='destination directory (default: ./restored_libs)')
    args = parser.parse_args()
    try:
        restore(args.input_dir, args.output_dir)
    except (OSError, ValueError, UnicodeError, EOFError, binascii.Error, zlib.error) as error:
        print('ERROR: ' + str(error), file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
