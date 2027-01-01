"""Build the self-contained ZIP from a verified Windows build."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256

def package():
    dist=Path("dist")
    version=Path("VERSION").read_text().strip()
    output=dist/f"KeySwitchFix-{version}-Windows-x64.zip"
    payload={}
    for row in (dist/"SHA256SUMS.txt").read_text().splitlines():
        digest,name=row.split()
        name=name.replace(chr(92),"/")
        if name!="KeySwitchFix.exe" and not name.startswith("languages/"):continue
        data=(dist/name).read_bytes()
        if sha256(data).hexdigest()!=digest:raise ValueError(name)
        payload[name]=data
    if len(payload)!=29 or "KeySwitchFix.exe" not in payload:raise ValueError("Incomplete distribution")
    payload["portable.ini"]=b"[Portable]\r\nEnabled=1\r\n"
    for file in [Path("LICENSE.txt"),Path("docs/Portable.md"),*Path("third-party").glob("*.txt")]:
        payload[file.as_posix()]=file.read_bytes()
    with ZipFile(output,"w",ZIP_DEFLATED,compresslevel=9) as z:
        for name,data in payload.items():z.writestr(name,data)
        z.writestr("SHA256SUMS.txt","".join(sha256(data).hexdigest()+"  "+name+"\n" for name,data in payload.items()))
    with ZipFile(output) as z:
        if z.testzip() or any(z.read(k)!=v for k,v in payload.items()):raise ValueError("ZIP verification")
    print(output,output.stat().st_size)
if __name__=="__main__":package()
