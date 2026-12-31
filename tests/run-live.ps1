param([string]$Zig='zig',[switch]$AllowClipboard)
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot/.."
try {
    & $Zig cc -DUNICODE -D_UNICODE -std=c11 -O2 -Wall -Wextra -Werror -Isrc -Iresources tests/live_windows.c src/core.c src/spell.c src/typing.c src/domain.c src/memory.c resources/app.res -o dist/live_windows.exe -luser32 -lgdi32 -lcomctl32 -lshell32 -ladvapi32 -lole32 -loleaut32 -loleacc -luxtheme -ldwmapi -lcrypt32 -lcomdlg32 -lwinhttp
    if ($LASTEXITCODE) {throw 'Native desktop test compilation failed'}
    & ./dist/live_windows.exe
    if ($LASTEXITCODE) {throw 'Desktop test failed'}
    & $Zig cc -DUNICODE -D_UNICODE -std=c11 -O2 -Wall -Wextra -Werror -Isrc -Iresources tests/live_setup.c resources/installer.res -o dist/live_setup.exe -luser32 -lshell32 -ladvapi32 -lole32 -luuid -lgdi32 -luxtheme -ldwmapi
    if ($LASTEXITCODE) {throw 'Native setup test compilation failed'}
    & ./dist/live_setup.exe
    if ($LASTEXITCODE) {throw 'Setup test failed'}
    & pwsh -NoProfile -STA -File ./tests/office-live.ps1
    if ($LASTEXITCODE) {throw 'Office test failed'}
    & python ./tests/browser_live.py
    if ($LASTEXITCODE) {throw 'Browser test failed'}
    if ($AllowClipboard) {
        & $Zig cc -DUNICODE -D_UNICODE -std=c11 -O2 -Wall -Wextra -Werror -Isrc -Iresources tests/clipboard_live.c src/core.c src/spell.c src/typing.c src/domain.c src/memory.c resources/app.res -o dist/clipboard_live.dll -shared -luser32 -lgdi32 -lcomctl32 -lshell32 -ladvapi32 -lole32 -loleaut32 -loleacc -luxtheme -ldwmapi -lcrypt32 -lcomdlg32 -lwinhttp
        if ($LASTEXITCODE) {throw 'Clipboard integration compilation failed'}
        & python ./tests/paste_live.py --allow-clipboard
        if ($LASTEXITCODE) {throw 'Clipboard integration failed'}
    }
} finally {
    Pop-Location
}
