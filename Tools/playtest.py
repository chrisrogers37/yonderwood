"""Run one catalog walk and bind reusable evidence to the exact verifier and app."""
import hashlib
import json
import sys
import time

from build import ROOT, version
from check_catalog import catalog
from install import fingerprint
from probe import CODES, app_at, check, run


def receipt(output, name, walk, package):
    digest = hashlib.sha256()
    for label in ('result', *walk.expected):
        path = output / (label + '.json')
        check(not path.is_symlink(), 'Linked walk evidence')
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return dict(name=name, harness=catalog().loaded_id, package=package, evidence=digest.hexdigest())


def test(name, app=None, output=None, *, shortcut=False, package=None):
    checks = catalog()
    case = checks.case(name)
    walk = checks.walk(name)
    if app is None:
        app = app_at(ROOT / 'Builds' / version())
    if output is None:
        output = ROOT / 'Evidence' / version() / (name + '-' + str(time.time_ns()))
    # The full suite already checks the immutable package before and after all walks.
    standalone = package is None and not shortcut and app.is_dir()
    if standalone:
        package = fingerprint(app.parent)
    print('Testing', app, 'at', output, flush=True)
    result = run(app, output, walk.text(), walk.validate, seconds=600, fixed=case.fixed,
                 fps=getattr(walk, 'fps', 30),
                 shortcut=shortcut, detail=case.detail, native_window=case.native_window)
    if result['result'] == 'pass' and not shortcut and package is not None:
        if standalone:
            check(fingerprint(app.parent) == package, 'Package changed during walk')
        check(checks.harness_id() == checks.loaded_id, 'Harness changed during walk')
        proof = receipt(output, name, walk, package)
        (output / '.verified.json').write_text(json.dumps(proof))
    return result


if __name__ == '__main__':
    raise SystemExit(CODES[test(sys.argv[1])['result']])
