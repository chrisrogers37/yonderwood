"""Verify a packaged .app using its real input path and renderer, with fresh evidence."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess as sp
import time
import plistlib
import tempfile
import shutil
from build import ENV, ROOT, version

CODES = {"pass":0, "fail":1, "timeout":2, "crash":3, "missing_prerequisite":4}

def app_at(archive):
    choices = list(archive.glob('*/Yonderwood.app'))
    return choices[0] if choices else archive/'Mac/Yonderwood.app'

def check(value, reason):
    if not value:
        raise AssertionError(reason)

def run(app, out, commands, verify, seconds=120, *, fixed=True, shortcut=False, detail=False, native_window=False, fps=30, viewport=None):
    if type(fps) is not int or fps not in (30,60,120) or (not fixed and fps!=30):
        raise ValueError("Expected 30, 60 or 120 Hz for fixed-step rehearsal only")
    out.mkdir(parents=True,exist_ok=False)
    script=out/'walk.txt'
    script.write_text(commands.strip()+'\nwait 0.2\nexit\n')
    exe=app/'Contents/MacOS/Yonderwood'
    start=time.monotonic()
    report=dict(build_id=version(),case=out.name,app=str(app),log=str(out/'game.log'),
                script=str(script),fixed_fps=fps if fixed else None,frames=[],result="fail",checks=[])
    try:
        if not exe.is_file(): raise FileNotFoundError(str(exe))
        workspace=out
        plist=app/'Contents/Info.plist'
        if plist.exists():
            ident=plistlib.loads(plist.read_bytes())['CFBundleIdentifier'].replace('[','-').replace(']','-')
            parent=Path.home()/'Library/Containers'/ident/'Data/tmp'
            parent.mkdir(parents=True,exist_ok=True)
            workspace=Path(tempfile.mkdtemp(prefix='test-',dir=parent))
            shutil.copyfile(script,workspace/'walk.txt')
        width,height=(1920,1080) if detail else (1280,720)
        if native_window:width,height=2560,1440
        if viewport is not None:width,height=viewport
        args=[f"-YWTest={workspace}","-Rehearsal","-windowed",f"-ResX={width}",f"-ResY={height}","-unattended","-NoSplash",
              "-NoScreenMessages","-NoCrashDialog","-stdout","-FullStdOutLogOutput",
              f"-abslog={workspace/'engine.log'}",f"-UserDir={workspace/'profile'}"]
        if fixed: args += ["-usefixedtimestep",f"-fps={fps}"]
        if "mix begin" in commands.splitlines():
            check(fixed and not shortcut, "Film sound requires fixed-step offscreen rehearsal")
            args.append("-DeterministicAudio")
        if not shortcut and fixed: args += ["-RenderOffscreen"]
        cmd=["/usr/bin/open","-g","-n","-W",str(app),"--args",*args] if shortcut else [str(exe),*args]
        try:
            with (out/'game.log').open('w') as log:
                code=sp.run(cmd,env=ENV,stdout=log,stderr=sp.STDOUT,timeout=seconds,cwd=ROOT).returncode
        finally:
            if workspace!=out:
                for p in workspace.iterdir():
                    if p.is_file() and (p.name=='sync.wav' or p.suffix in ('.json','.png','.log')):
                        shutil.copyfile(p,out/p.name)
                shutil.rmtree(workspace)
        if code:
            report.update(result='crash',detail=f'Process exited with {code}')
        else:
            states={}
            for line in commands.splitlines():
                if not line.startswith(('shot ','record ')):continue
                action,key=line.split()
                path=out/(key+'.json')
                check(path.exists(),f'Missing state {key}')
                state=json.loads(path.read_text())
                check(state['build']==version(),f"Expected {version()}, found {state['build']}")
                check('Evening' in state['map'],f"Unexpected map {state['map']}")
                states[key]=state
                if action=='shot':
                    png=out/(key+'.png')
                    check(png.is_file() and png.stat().st_size>5000, f'No usable capture for {key}')
                    data=png.read_bytes()
                    check(data[:8]==b'\x89PNG\r\n\x1a\n',f'Bad screenshot {png}')
                    report['frames'].append(dict(file=png.name,size=struct.unpack('>II',data[16:24]),
                                                 digest=hashlib.sha256(data).hexdigest()))
            verify(states,report)
            report.update(result='pass')
    except sp.TimeoutExpired:
        report.update(result='timeout',detail=f'Exceeded {seconds}s')
    except FileNotFoundError as e:
        report.update(result='missing_prerequisite', detail=str(e))
    except (AssertionError,KeyError,ValueError) as e:
        report.update(result='fail',detail=str(e))
    report['seconds']=round(time.monotonic()-start,3)
    (out/'result.json').write_text(json.dumps(report,indent=2))
    print(out.name, report['result'], report.get('detail',''),report['seconds'],flush=True)
    return report

def proof(states,r):
    a,b,c=states['start'],states['forward'],states['return']
    check(abs(a['x']+500)<.1 and abs(a['distance'])<.1,'Start')
    pace=a['pace']
    check(abs(b['distance']-pace)<1 and abs(a['x']-b['x']-pace)<1,'Forward walk')
    check(abs(a['x']-c['x'])<19,'Return walk')
    check(len({f['digest'] for f in r['frames']})>1,'Frames static')
    check(a['post']==(-120 if version()=='proof-a' else 135),'Post position')
    r['checks']=['clean start','move W','move S','fence post location','changed frame']

if __name__=='__main__':
    result=run(app_at(ROOT/'Builds'/version()), ROOT/'Evidence'/version()/('proof-'+str(time.time_ns())),
               """wait 1
shot start
down W
wait 1
up W
wait 0.35
shot forward
down S
wait 1
up S
wait 0.25
shot return""",proof,180)
    raise SystemExit(CODES[result['result']])
