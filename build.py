"""Build only the isolated exit callback workaround and its native fixture."""
from pathlib import Path
import subprocess,shutil,hashlib,json
root=Path(__file__).resolve().parent
build=root/'_build';build.mkdir(exist_ok=True)
compiler=shutil.which('clang');assert compiler
flags=['-std=c11','-O2','-Wall','-Wextra','-Werror','-Wl,--no-undefined']
dll=root/'package/fd_exit_fix/Scripts/fd_exit_fix.dll'
commands=[([compiler,*flags,'-shared',str(root/'native/exit_fix.c'),'-lbcrypt','-o',str(dll)],None),
          ([compiler,*flags,str(root/'native/fixture.c'),'-lbcrypt','-o',str(build/'exit-fixture.exe')],None),
          ([compiler,*flags,'-municode',str(root/'native/rejection_host.c'),'-o',str(build/'Paralogue-Win64-Shipping.exe')],None)]
for index,(command,_) in enumerate(commands):
    result=subprocess.run(command,capture_output=True,text=True,cwd=build)
    (build/f'compile-{index}.log').write_text(result.stdout+result.stderr,encoding='utf-8')
    if result.returncode:print(result.stdout+result.stderr);raise SystemExit(result.returncode)
result=subprocess.run([str(build/'exit-fixture.exe')],capture_output=True,text=True,cwd=build)
if result.returncode:print(result.stdout+result.stderr);raise SystemExit(result.returncode)
report=json.loads(result.stdout)
report.update(dll_sha256=hashlib.sha256(dll.read_bytes()).hexdigest(),runtime_verified=False)
(root/'native-verification.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report))
