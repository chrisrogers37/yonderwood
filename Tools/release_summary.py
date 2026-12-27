"""Print verified facts for Current Build. No network or changes to the install."""
import json
from pathlib import Path

from install import Releases, fingerprint


def installed_summary(apps, evidence):
    # Source tuning can refer to an untested candidate, especially after a rollback.
    history = apps.read()
    build = history['current']
    if not build or Path(build).name != build or build in ('.', '..'):
        raise ValueError('No valid current build in the local release history')
    expected = apps.root / build / 'Yonderwood.app'
    actual = apps.shortcut.resolve(strict=True)
    if actual != expected.resolve(strict=True) or not (actual / 'Contents/MacOS/Yonderwood').is_file():
        raise ValueError('The shortcut does not match the local release history')
    report = json.loads((evidence / build / 'report.json').read_text())
    artifact = report['artifact']
    if (report['build_id'] != build or artifact.get('installed_build_id') != build
            or Path(artifact['installed_path']).resolve() != actual):
        raise ValueError('The report is for another installation')
    checks = report['checks']
    if (report['result'] != 'pass' or report['skipped'] or not report['rollback_checked']
            or any(v != 'pass' for v in report['rules'].values())
            or any(c['result'] != 'pass' for c in checks)
            or sum(c['id'] == 'installed' for c in checks) != 1):
        raise ValueError('Missing or unsuccessful release checks')
    if fingerprint(actual.parent) != artifact['sha256']:
        raise ValueError('The installed files have changed since verification')
    return dict(build=build, previous=history['previous'], revision=report['revision'],
                checks=len(checks), rules=len(report['rules']),
                states=sum(len(c['observed']) for c in checks),
                screenshots=sum(len(c['screenshots']) for c in checks))


if __name__ == '__main__':
    print(json.dumps(installed_summary(Releases(), Path(__file__).resolve().parents[1] / 'Evidence'),
                     indent=2))
