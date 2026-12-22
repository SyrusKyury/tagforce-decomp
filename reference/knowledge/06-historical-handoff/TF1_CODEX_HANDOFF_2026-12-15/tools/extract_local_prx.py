#!/usr/bin/env python3
"""Extract a single known member from the user's own local private archive; no network."""
import argparse
import hashlib
from pathlib import Path
import zipfile

EXPECTED = '6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'
MEMBER = 'originals/gmodule/libduel_eng.prx'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive', type=Path)
    p.add_argument('output', type=Path)
    a = p.parse_args()
    if a.output.exists():
        p.error('Output already exists; refusing to overwrite')
    if any((parent / '.git').exists() for parent in a.output.resolve().parents):
        p.error('Output is inside a Git working tree; choose a private location outside the repo')
    with zipfile.ZipFile(a.archive) as z:
        data = z.read(MEMBER)
    actual = hashlib.sha256(data).hexdigest()
    if actual != EXPECTED:
        p.error(f'Unexpected original SHA-256: {actual}')
    a.output.parent.mkdir(parents=True, exist_ok=True)
    with a.output.open('xb') as f:
        f.write(data)
    print('Verified EU original:', a.output, actual)
    print('Keep local; never commit or upload this file.')


if __name__ == '__main__':
    main()
