from pathlib import Path
from tempfile import TemporaryDirectory
import sys,zipfile
sys.path.insert(0,"tools")
from profile_transfer import backup,restore,diagnose
with TemporaryDirectory() as tmp:
    root=Path(tmp)
    data=root/"data"
    data.mkdir()
    (data/"settings.ini").write_bytes(b"sample")
    (data/"writing-memory.txt").write_bytes(b"private")
    archive=root/"settings.zip"
    backup(data,archive)
    restore(archive,root/"new")
    assert (root/"new/settings.ini").read_bytes()==b"sample"
    assert not (root/"new/writing-memory.txt").exists()
    assert "private" not in str(diagnose(data))
    try:restore(archive,data)
    except FileExistsError:pass
    else:raise AssertionError("overwrite")
    with zipfile.ZipFile(archive,"a") as z:z.writestr("../x","bad")
    try:restore(archive,root/"invalid")
    except ValueError:pass
    else:raise AssertionError("unexpected path")
    assert not (root/"invalid").exists()
    print("PASS export, clean restore, overwrite refusal, unexpected file rejection")
