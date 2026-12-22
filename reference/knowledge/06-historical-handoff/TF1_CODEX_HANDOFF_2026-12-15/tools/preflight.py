#!/usr/bin/env python3
"""Read-only environment and original EU fingerprint check. Never builds or mutates a repo."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys

EXPECTED = '6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91'


def run(cmd, cwd=None):
    try:
        r = subprocess.run(cmd, cwd=cwd, text=True, capture_output=True, timeout=30)
        return r.returncode, r.stdout.strip(), r.stderr.strip()
    except (OSError, subprocess.TimeoutExpired) as e:
        return 1, '', str(e)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repo', required=True, type=Path)
    p.add_argument('--prx', type=Path)
    args = p.parse_args()
    blockers = []
    for tool in ('git', 'gh', 'g++', 'python3'):
        path = shutil.which(tool)
        print(f'{tool}: {path or "MISSING"}')
        if not path:
            blockers.append(f'Missing {tool}')
    repo = args.repo.resolve()
    for rel in ('docs/DECOMP.md', 'decomp/common/swap.h', 'decomp/libduel_eng'):
        if not (repo / rel).exists():
            blockers.append(f'Repo missing {rel}')
    if repo.is_dir():
        for cmd in (['git', 'rev-parse', 'HEAD'], ['git', 'status', '--short'], ['git', 'remote', '-v']):
            code, out, err = run(cmd, repo)
            print(' '.join(cmd), '\n', out or '(empty)', err)
            if code:
                blockers.append('Git command failed: ' + ' '.join(cmd))
            if cmd[1] == 'status' and out:
                blockers.append('Working tree dirty: preserve user changes and use a separate worktree')
        if not (repo / 'gen').is_dir():
            blockers.append('No local gen directory; follow upstream source setup with owned game')
    else:
        blockers.append('Repository directory not found')
    code, login, err = run(['gh', 'api', 'user', '--jq', '.login'])
    print('GitHub login:', login or err)
    if code or login.lower() != 'syruskyury':
        blockers.append('GitHub login unavailable or not SyrusKyury; do not write remotely')
    if args.prx and args.prx.is_file():
        actual = hashlib.sha256(args.prx.read_bytes()).hexdigest()
        print('Original PRX SHA-256:', actual)
        if actual != EXPECTED:
            blockers.append('EU original fingerprint mismatch; stop native validation')
    else:
        blockers.append('Supply local original EU libduel_eng.prx')
    print('\nBLOCKERS / ACTIONS:')
    for x in blockers:
        print('-', x)
    if not blockers:
        print('Basic checks passed; this does NOT prove build/runtime capability.')
    print('Always read the current upstream setup, claim and replay guide.')
    return bool(blockers)


if __name__ == '__main__':
    sys.exit(main())
