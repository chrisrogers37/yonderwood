"""Report paths changed both locally and on another ref since their merge base."""
import argparse
import os
import subprocess
import sys
import unicodedata


def git(*args):
    env = dict(os.environ, GIT_OPTIONAL_LOCKS='0', GIT_NO_LAZY_FETCH='1',
               GIT_ALLOW_PROTOCOL='', GIT_TERMINAL_PROMPT='0')
    result = subprocess.run(['git', *args], env=env, capture_output=True)
    if result.returncode:
        reason = result.stderr.decode(errors='replace').strip() or 'no common ancestor'
        raise RuntimeError(f"git {' '.join(args)} failed. {reason}")
    return result.stdout.decode(errors='surrogateescape')


def paths(*args):
    return set(git(*args).split('\0')) - {''}


def changed(*revisions):
    # A delete and an add expose both paths of a rename.
    return paths('diff', '--name-only', '-z', '--no-renames', '--no-ext-diff', *revisions, '--')


def key(path):
    return unicodedata.normalize('NFC', path).casefold()


def check(refs):
    pending = changed('--cached') | changed() | paths('ls-files', '-z', '--others', '--exclude-standard')
    found = False
    for ref in refs:
        tip = git('rev-parse', '--verify', '--end-of-options', ref + '^{commit}').strip()
        base = git('merge-base', 'HEAD', tip).strip()
        local = pending | changed(base, 'HEAD')
        remote = changed(base, tip)
        common = {key(p) for p in local} & {key(p) for p in remote}
        if not common:
            print(f'No file overlap with {ref}.')
            continue
        found = True
        print(f'File overlap with {ref}. Review together before merging.')
        for path in sorted(local | remote):
            if key(path) in common:
                print(f'  {path!r}')
    return int(found)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('refs', nargs='*', default=['origin/main'],
                        help='Locally available refs to check (default origin/main).')
    try:
        return check(parser.parse_args().refs)
    except (OSError, RuntimeError) as error:
        print(error, file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.stdout.reconfigure(errors='backslashreplace')
    sys.exit(main())
