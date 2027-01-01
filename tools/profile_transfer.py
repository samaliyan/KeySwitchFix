"""Export local preferences or recover them into a fresh profile directory."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
import argparse,hashlib,json,os,tempfile
FILES={"settings.ini","preferences-v5.txt","languages-v6.ini","personal-dictionary.txt","snippets.txt"}
LIMIT=16*1024*1024
def digest(data):
    return hashlib.sha256(data).hexdigest()

def backup(folder,dest):
    payload={}
    for name in FILES:
        p=folder/name
        if p.is_file() and not p.is_symlink():
            if p.stat().st_size>LIMIT:raise ValueError(name)
            payload[name]=p.read_bytes()
    if not payload:raise ValueError("No profile")
    with ZipFile(dest,"x",ZIP_DEFLATED) as z:
        for name,data in payload.items():z.writestr(name,data)
        z.writestr("manifest.json",json.dumps({n:digest(v) for n,v in payload.items()}))

def restore(source,target):
    if target.exists():raise FileExistsError(target)
    with ZipFile(source) as z:
        names=set(z.namelist())
        if (len(names)!=len(z.infolist()) or "manifest.json" not in names or
            not names-{"manifest.json"} or names-FILES-{"manifest.json"} or
            any(x.file_size>LIMIT for x in z.infolist()) or z.getinfo("manifest.json").file_size>4096):
            raise ValueError("Unexpected contents")
        payload={name:z.read(name) for name in names & FILES}
        if json.loads(z.read("manifest.json"))!={n:digest(v) for n,v in payload.items()}:
            raise ValueError("Checksum mismatch")
    with tempfile.TemporaryDirectory(dir=target.parent) as tmp:
        folder=Path(tmp)/"profile"
        folder.mkdir()
        for name,data in payload.items():(folder/name).write_bytes(data)
        folder.rename(target)

def diagnose(folder):
    return dict(files={name:(folder/name).is_file() for name in sorted(FILES)},
                language_files=len(list((folder/"languages").glob("*.kslang"))),
                windows_tar=(Path(os.environ.get("SystemRoot","C:/Windows"))/"System32/tar.exe").is_file())

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode",choices=["backup","restore","diagnose"])
    parser.add_argument("profile",type=Path)
    parser.add_argument("archive",type=Path,nargs="?")
    args=parser.parse_args()
    if args.mode=="diagnose":print(json.dumps(diagnose(args.profile),indent=2))
    elif not args.archive:parser.error("Specify a ZIP file")
    elif args.mode=="backup":backup(args.profile,args.archive)
    else:restore(args.archive,args.profile)
