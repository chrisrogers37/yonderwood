"""Local, versioned app promotion. Leave any prior release intact."""
import hashlib
import json
import os
from pathlib import Path
import subprocess as sp
import tempfile
import uuid

def fingerprint(folder):
    digest = hashlib.sha256()
    for p in sorted(folder.rglob('*')):
        if p.name == ".DS_Store": continue
        if p.is_symlink():
            payload = b"L" + os.fsencode(os.readlink(p))
        elif p.is_file():
            with p.open('rb') as src:
                data = hashlib.sha256()
                for block in iter(lambda: src.read(1024 * 1024), b''):
                    data.update(block)
                payload = b"F" + data.digest()
        else: continue
        digest.update(os.fsencode(p.relative_to(folder)) + b'\0' + payload)
    return digest.hexdigest()

class Releases:
    def __init__(self,root=None,shortcut=None):
        self.root = root or Path.home() / 'Applications/Yonderwood Builds'
        self.shortcut = shortcut or Path.home() / 'Applications/Yonderwood.app'
        self.history = self.root / 'releases.json'

    def read(self):
        if self.history.exists():
            return json.loads(self.history.read_text())
        return {"current":None,"previous":None}

    def switch(self,build,previous):
        app = self.root / build / 'Yonderwood.app'
        if not (app / 'Contents/MacOS/Yonderwood').is_file():
            raise FileNotFoundError(app)
        if os.path.lexists(self.shortcut):
            if not self.shortcut.is_symlink() or self.shortcut.resolve().parent.parent != self.root.resolve():
                raise FileExistsError(f"Unmanaged item at {self.shortcut}")
        new_link = self.shortcut.parent / ('.yonderwood-' + uuid.uuid4().hex)
        new_link.symlink_to(app, target_is_directory=True)
        tmp = self.history.with_suffix('.tmp')
        tmp.write_text(json.dumps(dict(current=build, previous=previous),indent=2))
        new_link.replace(self.shortcut)
        tmp.replace(self.history)

    def promote(self, folder, build, expected):
        if Path(build).name!=build or build in ('.','..',''):
            raise ValueError("Invalid release name")
        self.root.mkdir(parents=True,exist_ok=True)
        prior=self.read()
        dest=self.root / build
        if not dest.exists():
            with tempfile.TemporaryDirectory(dir=self.root,prefix='.stage-') as tmp:
                stage = Path(tmp) / 'Mac'
                sp.run(['/usr/bin/ditto',folder,stage],check=True)
                if fingerprint(stage)!=expected:
                    raise ValueError('Candidate differs from tested artifact')
                stage.rename(dest)
        if fingerprint(dest)!=expected:
            raise ValueError('Installed copy differs from tested artifact')
        if prior['current']!=build:
            self.switch(build,prior['current'])
        return self.shortcut

    def rollback(self):
        prior=self.read()
        if not prior['previous']:
            raise ValueError("No earlier verified version available")
        self.switch(prior['previous'],prior['current'])
        return self.shortcut

def recovery_trial():
    # This fixture never touches an installed release or the creator shortcut.
    with tempfile.TemporaryDirectory(prefix='yw-recovery-') as tmp:
        parent=Path(tmp)
        apps=Releases(parent/'releases',parent/'Yonderwood.app')
        payload=parent/'sample'
        exe=payload/'Yonderwood.app/Contents/MacOS/Yonderwood'
        exe.parent.mkdir(parents=True)
        exe.write_text('first')
        good=fingerprint(payload)
        link=apps.promote(payload,'one',good)
        exe.write_text('second')
        try:
            apps.promote(payload,'broken',good)
        except ValueError:
            pass
        else:
            raise AssertionError('Bad update accepted')
        if (link/'Contents/MacOS/Yonderwood').read_text()!='first':
            raise AssertionError('Broken update displaced previous build')
        apps.promote(payload,'two',fingerprint(payload))
        apps.rollback()
        if (link/'Contents/MacOS/Yonderwood').read_text()!='first':
            raise AssertionError('Could not recover first build')
        return True

if __name__=='__main__':
    print('Recovery trial:', recovery_trial())
