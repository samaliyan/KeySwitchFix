"""Build a resource-only fixture around the noninteractive restart probe."""
from pathlib import Path
import shutil,subprocess,tempfile,time,os
dist=Path("dist").resolve()
with tempfile.TemporaryDirectory(dir=dist,prefix="ksf-probe-") as tmp:
    root=Path(tmp)
    exe=root/"probe.exe"
    shutil.copyfile(dist/"restart_test.exe",exe)
    (root/"fixture.flag").touch()
    (root/"fixture.rc").write_text('301 RCDATA "probe.exe"\n',encoding="ascii")
    (root/"fixture.c").write_text('int main(void){return 1;}\n',encoding="ascii")
    zig=os.getenv("KSF_ZIG","zig")
    subprocess.run([zig,"rc","/fo","fixture.res","fixture.rc"],cwd=root,check=True)
    subprocess.run([zig,"cc","fixture.c","fixture.res","-o","fixture.exe"],cwd=root,check=True)
    original=subprocess.Popen([exe],cwd=root)
    assert original.wait(30)==0
    flag=root/"restarted.txt"
    for _ in range(100):
        if flag.exists() and flag.read_text()==str(original.pid):break
        time.sleep(.1)
    else:raise RuntimeError("new process missing")
    assert exe.read_bytes()==(root/("probe.exe.previous-"+str(original.pid))).read_bytes()
    print("PASS actual Windows running-image rename, replacement and restart in isolated tree")
