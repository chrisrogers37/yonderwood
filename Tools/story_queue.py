"""One persistent story checkout per local Git repository and its worktrees.

Exit 1 on storage or record errors, 2 on invalid arguments, 3 if busy,
4 on release without the matching owner. Only a successful claim grants work.
"""
import argparse
import fcntl
import json
import os
from pathlib import Path
import stat
import subprocess
import sys
from uuid import UUID, uuid4


def page_id(value):
    uid = UUID(value)
    if not uid.int or value.lower() not in (uid.hex, str(uid)):
        raise ValueError('Invalid page UUID')
    return str(uid)


def run_id(value):
    uid = UUID(value)
    if uid.version != 4 or str(uid) != value:
        raise ValueError('Invalid run UUID')
    return value


def read_owner(path):
    try:
        mode = path.lstat().st_mode
    except FileNotFoundError:
        return None
    if not stat.S_ISREG(mode):
        raise ValueError(f'Expected a regular checkout record at {path}')
    data = path.read_bytes()
    try:
        fields = json.loads(data)
        owner = dict(page_id=page_id(fields['page_id']), run_id=run_id(fields['run_id']))
        # Require the exact format we write, including unique keys.
        if json.dumps(owner).encode() == data:
            return owner
    except (ValueError, KeyError, TypeError, AttributeError, RecursionError):
        pass
    raise ValueError(f'Invalid checkout record at {path}. Reconcile before proceeding.')


def checkout(args, directory):
    record = directory / 'yonderwood-story.json'
    # Keep the guard inode stable across release and reclaim. The JSON record
    # survives process exit, including interrupted writes that require review.
    with (directory / 'yonderwood-story.lock').open('a') as guard:
        fcntl.flock(guard, fcntl.LOCK_EX)
        owner = read_owner(record)
        if args.action == 'status':
            print(json.dumps(dict(status='active', **owner) if owner else dict(status='idle')))
            return 0
        if args.action == 'claim':
            if owner:
                print(f"Busy with story {owner['page_id']}", file=sys.stderr)
                return 3
            owner = dict(page_id=args.page_id, run_id=str(uuid4()))
            with record.open('x') as output:
                json.dump(owner, output)
                output.flush()
                os.fsync(output.fileno())
            status = 'claimed'
        else:
            if owner != dict(page_id=args.page_id, run_id=args.run_id):
                print('No matching checkout', file=sys.stderr)
                return 4
            record.unlink()
            status = 'released'
        fd = os.open(directory, os.O_RDONLY)
        try:
            os.fsync(fd)
        finally:
            os.close(fd)
        print(json.dumps(dict(status=status, **owner)))
        return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='action', required=True)
    commands.add_parser('status')
    commands.add_parser('claim').add_argument('page_id', type=page_id)
    release = commands.add_parser('release')
    release.add_argument('page_id', type=page_id)
    release.add_argument('run_id', type=run_id)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    # A caller running inside a Git hook can inherit another repository.
    env = os.environ.copy()
    for key in ('GIT_DIR', 'GIT_WORK_TREE', 'GIT_COMMON_DIR'):
        env.pop(key, None)
    try:
        common = subprocess.check_output(['git', 'rev-parse', '--git-common-dir'],
                                         cwd=root, env=env, text=True).rstrip('\n')
        return checkout(args, root / common)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
