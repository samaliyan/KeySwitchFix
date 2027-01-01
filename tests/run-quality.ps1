param([string]$Zig='zig')
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot/.."
try {
    $libs=@("src/core.c","src/spell.c","src/typing.c","src/domain.c","src/memory.c","resources/app.res","-luser32","-lgdi32","-lcomctl32","-lshell32","-ladvapi32","-lole32","-loleaut32","-loleacc","-luxtheme","-ldwmapi","-lcrypt32","-lcomdlg32","-lwinhttp","-lpsapi")
    $flags=@("cc","-DUNICODE","-D_UNICODE","-std=c11","-O2","-Wall","-Wextra","-Werror","-Isrc","-Iresources")
    & $Zig @flags tests/v6_native.c @libs -o dist/v6_native.exe
    if($LASTEXITCODE){throw "quality compile"}
    python tests/quality.py
    if($LASTEXITCODE){throw "quality input"}
    ./dist/v6_native.exe --quality > dist/quality.out
    if($LASTEXITCODE){throw "quality check $LASTEXITCODE"}
    python tests/quality.py --rare
    if($LASTEXITCODE){throw "rare input"}
    $root=Join-Path (Resolve-Path dist) ([guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory "$root/dist" | Out-Null
    Copy-Item dist/rare.tsv "$root/dist/quality.tsv"
    Push-Location $root
    try {
        ../v6_native.exe --quality > ../rare.out
        if($LASTEXITCODE){throw "rare check $LASTEXITCODE"}
    } finally {Pop-Location}
    python tests/check_quality.py dist/quality.out dist/rare.out
    if($LASTEXITCODE){throw "quality regression"}
    & $Zig @flags tests/isolated_reader.c @libs -o "$root/KeySwitchFix.exe"
    if($LASTEXITCODE){throw "reader compile"}
    & "$root/KeySwitchFix.exe"
    if($LASTEXITCODE){throw "reader or pack test"}
} finally {Pop-Location}
