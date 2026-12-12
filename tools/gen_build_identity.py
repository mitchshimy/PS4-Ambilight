#!/usr/bin/env python3
import subprocess, pathlib, datetime, json
root=pathlib.Path(__file__).resolve().parents[1]
def git(*args): return subprocess.check_output(['git','-C',str(root),*args],text=True).strip()
p=root/'common/git_ver.h'
values={'GIT_COMMIT':git('rev-parse','HEAD'),'GIT_VER':'commit','GIT_NUM':int(git('rev-list','--count','HEAD')),'BUILD_DATE':datetime.datetime.fromtimestamp(int(git('show','-s','--format=%ct','HEAD')),datetime.timezone.utc).isoformat()}
s=''.join(f'#define {k} {json.dumps(v)}\n' for k,v in values.items())
if not p.exists() or p.read_text()!=s: p.write_text(s)
