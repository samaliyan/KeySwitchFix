"""Generate staging metadata from final verified files. Never submit or publish."""
from pathlib import Path
import hashlib,json

version=Path("VERSION").read_text().strip()
repo="https://github.com/samaliyan/KeySwitchFix"
base=repo+"/releases/download/v"+version+"/"
dist=Path("dist")
target=dist/"distribution"
target.mkdir(exist_ok=True)
archive=f"KeySwitchFix-{version}-Windows-x64.zip"
setup="KeySwitchFix-Base.exe"

def sha(name):
    return hashlib.sha256((dist/name).read_bytes()).hexdigest()

scoop=dict(version=version,description="Repair text typed with the wrong keyboard layout on Windows",
           homepage=repo,license="MIT",architecture={"64bit":{"url":base+archive,"hash":sha(archive)}},
           bin="KeySwitchFix.exe",shortcuts=[["KeySwitchFix.exe","KeySwitchFix"]],persist="Data")
(target/"keyswitchfix.json").write_text(json.dumps(scoop,indent=2)+"\n",encoding="utf8")
winget=f"""PackageIdentifier: samaliyan.KeySwitchFix
PackageVersion: {version}
PackageLocale: en-US
Publisher: KeySwitchFix
PackageName: KeySwitchFix
License: MIT
LicenseUrl: {repo}/blob/v{version}/LICENSE.txt
PackageUrl: {repo}
ShortDescription: Repair text typed with the wrong keyboard layout on Windows.
Installers:
  - Architecture: x64
    Scope: user
    InstallerType: exe
    InstallerUrl: {base}{setup}
    InstallerSha256: {sha(setup).upper()}
    InstallerSwitches:
      Silent: /silent /nolaunch
      SilentWithProgress: /silent /nolaunch
ManifestType: singleton
ManifestVersion: 1.6.0
"""
(target/"samaliyan.KeySwitchFix.yaml").write_text(winget,encoding="utf8")
