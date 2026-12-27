"""Review a local design export, freeze its scope once or compare later edits.

Exit 0 for a clear review, including revision-only changes, 1 for blockers
or design changes and 2 for invalid input or storage errors. No checkout.
"""
import argparse
from graphlib import CycleError, TopologicalSorter
import hashlib
import json
import os
from pathlib import Path
import sys
from tempfile import NamedTemporaryFile
from uuid import UUID


LINKS = ('contains', 'requires', 'references')
TEXT = ('title', 'revision', 'content')


def unique_keys(pairs):
    record = dict(pairs)
    if len(record) != len(pairs):
        raise ValueError('Duplicate JSON field')
    return record


def read(path):
    return json.loads(path.read_text(encoding='utf-8'), object_pairs_hook=unique_keys)


def page_id(value):
    if isinstance(value, str):
        uid = UUID(value)
        if uid.int and value.lower() in (uid.hex, str(uid)):
            return str(uid)
    raise ValueError('Expected a nonzero page UUID')


def text(value, field):
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f'Expected nonempty text for {field}')
    return value


def normalize(row):
    if not isinstance(row, dict) or row.keys() - {*TEXT, *LINKS, 'id', 'unresolved'}:
        raise ValueError('Expected a page with only version 1 fields')
    page = dict(id=page_id(row.get('id')))
    for field in TEXT:
        page[field] = text(row.get(field), field)
    for field in (*LINKS, 'unresolved'):
        items = row.get(field, [])
        if not isinstance(items, list):
            raise ValueError(f'Expected a list for {field}')
        page[field] = sorted({page_id(v) if field in LINKS else text(v, field) for v in items})
    return page


def review(export):
    if (not isinstance(export, dict) or export.keys() != {'version', 'root', 'pages'}
            or type(export['version']) is not int or export['version'] != 1
            or not isinstance(export['pages'], list)):
        raise ValueError('Expected a version 1 export with root and pages')
    root = page_id(export['root'])
    pages = {}
    for row in export['pages']:
        page = normalize(row)
        if page['id'] in pages:
            raise ValueError(f"Duplicate page {page['id']}")
        pages[page['id']] = page

    graph = {}
    blockers = []
    pending = [root] if root in pages else []
    if not pending:
        blockers.append(f'missing root {root}')
    while pending:
        uid = pending.pop()
        if uid in graph:
            continue
        page = pages[uid]
        graph[uid] = []
        blockers.extend(f'{uid} unresolved: {issue}' for issue in page['unresolved'])
        for field in ('contains', 'requires'):
            for target in page[field]:
                if target in pages:
                    graph[uid].append(target)
                    pending.append(target)
                else:
                    blockers.append(f'{uid} {field} missing page {target}')
    try:
        TopologicalSorter(graph).prepare()
    except CycleError as error:
        blockers.append('cycle: ' + ' -> '.join(error.args[1]))
    scope = dict(version=1, root=root, pages=[pages[uid] for uid in sorted(graph)])
    return scope, sorted(blockers)


def digest(scope):
    data = json.dumps(scope, sort_keys=True, separators=(',', ':'), ensure_ascii=False)
    return hashlib.sha256(data.encode('utf-8')).hexdigest()


def freeze(scope, path):
    project = Path(__file__).resolve().parents[1]
    directory = path.parent.resolve()
    if directory.is_relative_to(project) and not directory.is_relative_to(
            project / 'Evidence' / 'build-plans'):
        raise ValueError('Keep snapshots in Evidence/build-plans/ or outside the project')
    # Publish only a complete file. A concurrent writer or existing path wins.
    with NamedTemporaryFile(dir=directory, mode='w', encoding='utf-8') as output:
        json.dump(dict(scope=scope, sha256=digest(scope)), output, ensure_ascii=False,
                  sort_keys=True, indent=2)
        output.write('\n')
        output.flush()
        os.fchmod(output.fileno(), 0o400)
        os.fsync(output.fileno())
        os.link(output.name, path)


def compare(scope, path, expected_sha256):
    snapshot = read(path)
    if not isinstance(snapshot, dict) or snapshot.keys() != {'scope', 'sha256'}:
        raise ValueError('Expected a frozen snapshot')
    before, blockers = review(snapshot['scope'])
    if blockers or before != snapshot['scope'] or snapshot['sha256'] != digest(before):
        raise ValueError('Damaged or incomplete snapshot')
    if snapshot['sha256'] != expected_sha256:
        raise ValueError('Snapshot digest does not match the approved version')
    if before['root'] != scope['root']:
        raise ValueError('Root does not match snapshot')
    old = {page['id']: page for page in before['pages']}
    new = {page['id']: page for page in scope['pages']}
    changed, revision_only = [], []
    for uid in sorted(old.keys() & new.keys()):
        if old[uid] != dict(new[uid], revision=old[uid]['revision']):
            changed.append(uid)
        elif old[uid]['revision'] != new[uid]['revision']:
            revision_only.append(uid)
    return dict(snapshot_sha256=snapshot['sha256'], added=sorted(new.keys() - old.keys()),
                removed=sorted(old.keys() - new.keys()), changed=changed,
                revision_only=revision_only)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='action', required=True)
    for action in ('review', 'freeze', 'compare'):
        command = commands.add_parser(action)
        command.add_argument('export', type=Path)
        if action != 'review':
            command.add_argument('snapshot', type=Path)
        if action == 'compare':
            command.add_argument('--expected-sha256', required=True, metavar='DIGEST',
                                 help='SHA-256 recorded with the approved plan version')
    args = parser.parse_args()
    try:
        scope, blockers = review(read(args.export))
        summary = [{k: v for k, v in page.items() if k != 'content'} for page in scope['pages']]
        report = dict(scope, pages=summary, blockers=blockers, sha256=digest(scope))
        if args.action == 'freeze' and not blockers:
            freeze(scope, args.snapshot)
        if args.action == 'compare':
            report.update(compare(scope, args.snapshot, args.expected_sha256))
        print(json.dumps(report, sort_keys=True, ensure_ascii=False, indent=2))
        return int(any(report.get(k) for k in ('blockers', 'added', 'removed', 'changed')))
    except (ValueError, OSError, RecursionError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    sys.exit(main())
