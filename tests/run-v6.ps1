param([string]$Zig='zig',[switch]$AllowDesktop)
$ErrorActionPreference='Stop'
if (!$AllowDesktop) {throw 'Use -AllowDesktop on an idle Windows test desktop'}
Push-Location "$PSScriptRoot/.."
try {
    & $Zig cc -DUNICODE -D_UNICODE -std=c11 -O2 -Wall -Wextra -Werror -Isrc -Iresources tests/v6_native.c src/core.c src/spell.c src/typing.c src/domain.c src/memory.c resources/app.res -o dist/v6_native.exe -luser32 -lgdi32 -lcomctl32 -lshell32 -ladvapi32 -lole32 -loleaut32 -loleacc -luxtheme -ldwmapi -lcrypt32 -lcomdlg32 -lwinhttp -lpsapi
    if ($LASTEXITCODE) {throw 'Compilation failed'}
    & ./dist/v6_native.exe --allow-desktop
    if ($LASTEXITCODE) {throw 'Windows language verification failed'}
} finally { Pop-Location }
