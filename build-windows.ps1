# Local Windows build of KeySwitchFix — the same steps as build-native.sh,
# for checking a change before pushing it to GitHub.
#
# Requirements (one-time):
#   1. Python 3   — https://www.python.org/downloads/  (tick "Add python.exe to PATH")
#   2. Zig 0.12+  — https://ziglang.org/download/  → "zig-windows-x86_64-*.zip",
#                   extract so that C:\zig\zig.exe exists (or pass -Zig <path>)
#
# Run from PowerShell in the source folder:
#   powershell -ExecutionPolicy Bypass -File .\build-windows.ps1
#
# Output: dist\KeySwitchFix-Setup.exe, dist\KeySwitchFix.exe,
#         dist\KeySwitchFix-Uninstall.exe, dist\SHA256SUMS.txt,
#         dist\languages\*.kslang (language packs, also inside Setup)
#
# The hook and Setup simulations (tests\app_sim.c, tests\installer_sim.c)
# also run on Windows using the same stub API.

param(
    [string]$Zig = "",
    [switch]$SkipTests,
    [switch]$SignedRelease,
    [string]$SigningThumbprint,
    [string]$TimestampUrl,
    [switch]$UseBundledData,
    # Fail when the language packs cannot be built (as the GitHub release
    # does); also set by KSF_REQUIRE_LANGUAGE_PACKS=1.
    [switch]$RequirePacks
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

if ($SignedRelease -and ($SkipTests -or $SigningThumbprint -notmatch '^[A-Fa-f0-9]{40}$' -or
    $TimestampUrl -notmatch '^https://[^/ ]+')) { throw "SignedRelease requires tests, SigningThumbprint and HTTPS TimestampUrl" }
function Sign-ReleaseFile([string]$Name) {
    if (!$SignedRelease) { return }
    $path = Join-Path $root "dist\$Name"
    Run "signtool.exe" @("sign","/sha1",$SigningThumbprint,"/fd","SHA256","/tr",$TimestampUrl,"/td","SHA256",$path)
    Run "signtool.exe" @("verify","/pa","/all",$path)
    $signature = Get-AuthenticodeSignature -LiteralPath $path
    if ($signature.Status -ne 'Valid' -or !$signature.TimeStamperCertificate -or
        $signature.SignerCertificate.Thumbprint -ne $SigningThumbprint) { throw "Signature verification failed for $Name" }
}

function Step($text) { Write-Host "`n==> $text" -ForegroundColor Cyan }
function Fail($text) { Write-Host "`nFAILED: $text" -ForegroundColor Red; exit 1 }
function Run($exe, $arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) { Fail "$exe $($arguments -join ' ')" }
}

# --- locate tools ---------------------------------------------------------
$python = $null
foreach ($candidate in @("python", "py", "python3")) {
    if (Get-Command $candidate -ErrorAction SilentlyContinue) { $python = $candidate; break }
}
if (-not $python) { Fail "Python 3 was not found. Install it from python.org and tick 'Add to PATH'." }

if (-not $Zig) {
    foreach ($candidate in @("C:\zig\zig.exe", "$env:USERPROFILE\zig\zig.exe", "zig")) {
        if (($candidate -eq "zig" -and (Get-Command zig -ErrorAction SilentlyContinue)) -or
            ($candidate -ne "zig" -and (Test-Path $candidate))) { $Zig = $candidate; break }
    }
}
if (-not $Zig) { Fail "zig.exe was not found. Extract the Zig zip to C:\zig or pass -Zig C:\path\to\zig.exe" }

Step "Tools"
& $python --version
& $Zig version
if ($LASTEXITCODE -ne 0) { Fail "zig did not run" }

if (-not $UseBundledData) {
$env:ZIG_GLOBAL_CACHE_DIR = "$env:TEMP\keyswitchfix-zig-global"
$env:ZIG_LOCAL_CACHE_DIR  = "$env:TEMP\keyswitchfix-zig-local"
}
New-Item -ItemType Directory -Force -Path dist | Out-Null

# --- spelling rank tables (wordfreq) ---------------------------------------
# Rebuilt when missing, or older than an input (the generator, the Blooms).
$rankStale = -not (Test-Path resources\en-rank.bin) -or -not (Test-Path resources\fa-rank.bin)
if (-not $rankStale) {
    $oldest = @((Get-Item resources\en-rank.bin).LastWriteTimeUtc, (Get-Item resources\fa-rank.bin).LastWriteTimeUtc) |
        Sort-Object | Select-Object -First 1
    foreach ($rankInput in @("tools\generate_rank_tables.py", "resources\en-forms.bloom", "resources\fa-forms.bloom",
                         "resources\en.bloom", "resources\fa.bloom")) {
        if ((Get-Item $rankInput).LastWriteTimeUtc -gt $oldest) { $rankStale = $true }
    }
}
if ($rankStale -and !$UseBundledData) {
    Step "Installing wordfreq 3.1.1 (only needed once) and generating rank tables"
    & $python -m pip install --quiet wordfreq==3.1.1
    if ($LASTEXITCODE -ne 0) { Fail "pip install wordfreq==3.1.1" }
    Run $python @("tools\generate_rank_tables.py")
}

# --- wide lexicons (wordfreq): names, brands, abbreviations ----------------
$wideFiles = @("resources\en-wide.bloom", "resources\en-wide-prefix.bloom",
               "resources\fa-wide.bloom", "resources\fa-wide-prefix.bloom")
$wideStale = $false
foreach ($wideFile in $wideFiles) { if (-not (Test-Path $wideFile)) { $wideStale = $true } }
if (-not $wideStale) {
    $oldestWide = $wideFiles | ForEach-Object { (Get-Item $_).LastWriteTimeUtc } | Sort-Object | Select-Object -First 1
    $wideInputs = @("tools\generate_wide_lexicon.py", "tools\generate_rank_tables.py", "resources\en-forms.bloom",
                    "resources\fa-forms.bloom", "resources\en.bloom", "resources\fa.bloom") +
                  @(Get-ChildItem tools\lexicon\*.txt | ForEach-Object { $_.FullName })
    foreach ($wideInput in $wideInputs) {
        if ((Get-Item $wideInput).LastWriteTimeUtc -gt $oldestWide) { $wideStale = $true }
    }
}
if ($wideStale -and !$UseBundledData) {
    Step "Generating the wide lexicons (wordfreq 3.1.1)"
    & $python -m pip install --quiet wordfreq==3.1.1
    if ($LASTEXITCODE -ne 0) { Fail "pip install wordfreq==3.1.1" }
    Run $python @("tools\generate_wide_lexicon.py")
}

Step "Metadata verification"
Run $python @("tools\generate_domain_words.py")
Run $python @("tools\ui.py","--check")
Run $python @("tools\dashboard.py","--check")
Run $python @("tests\verify_metadata.py")

# --- language packs (wordfreq) ----------------------------------------------
Step "Language packs"
if ($UseBundledData) {
    if (@(Get-ChildItem dist\languages -Filter *.kslang).Count -ne 28) { Fail "Missing bundled language packs" }
} else {
if (Test-Path dist\languages) { Remove-Item -Recurse -Force dist\languages }
New-Item -ItemType Directory -Force -Path dist\languages | Out-Null
if ($RequirePacks -or $env:KSF_REQUIRE_LANGUAGE_PACKS -eq "1") {
    Run $python @("tools\build_language_pack.py", "--out", "dist\languages")
} else {
    Run $python @("tools\build_language_pack.py", "--out", "dist\languages", "--if-available")
}
}
Run $python @("tools\build_language_pack.py", "--bundle", "dist\languages", "--bundle-out", "dist\languages.bundle")

$common = @("cc", "-target", "x86_64-windows-gnu", "-DUNICODE", "-D_UNICODE", "-std=c11", "-O2",
            "-Wall", "-Wextra", "-Werror", "-Isrc", "-Iresources")

# --- native tests (compiled with zig for Windows, run here) -----------------
if (-not $SkipTests) {
    Step "V5 policy regressions"
    Run $Zig ($common + @("src\core.c", "tests\policy_tests.c", "-o", "dist\policy_tests.exe"))
    Run "dist\policy_tests.exe" @()
    Step "Core tests"
    Run $Zig ($common + @("src\core.c", "tests\core_tests.c", "-o", "dist\core_tests.exe"))
    Run "dist\core_tests.exe" @()
    Step "Spelling tests"
    Run $Zig ($common + @("src\core.c", "src\spell.c", "tests\spell_tests.c", "-o", "dist\spell_tests.exe"))
    Run "dist\spell_tests.exe" @()
    Run $Zig ($common + @("src\core.c", "src\spell.c", "tests\spell_real_tests.c", "-o", "dist\spell_real_tests.exe"))
    Run "dist\spell_real_tests.exe" @()
    Step "Typing helper tests"
    Run $Zig ($common + @("src\core.c", "src\typing.c", "tests\typing_tests.c", "-o", "dist\typing_tests.exe"))
    Run "dist\typing_tests.exe" @()
    Step "Writing memory and vocabulary tests"
    Run $Zig ($common + @("src\core.c", "src\spell.c", "src\domain.c", "src\memory.c", "tests\memory_tests.c", "-o", "dist\memory_tests.exe"))
    Run "dist\memory_tests.exe" @()
    Step "Layout corpus tests"
    Run $Zig ($common + @("src\core.c", "src\domain.c", "tests\corpus_tests.c", "-o", "dist\corpus_tests.exe"))
    Run "dist\corpus_tests.exe" @()
    Step "Language pack tests"
    Run $Zig ($common + @("src\core.c", "tests\language_pack_tests.c", "-o", "dist\language_pack_tests.exe"))
    Run "dist\language_pack_tests.exe" @()
    Step "Language packs load"
    Run $Zig ($common + @("src\core.c", "tests\pack_check.c", "-o", "dist\pack_check.exe"))
    $packs = @(Get-ChildItem dist\languages -Filter *.kslang | ForEach-Object { $_.FullName })
    if ($packs.Count -gt 0) { Run "dist\pack_check.exe" $packs }
    Step "Language rules (C and Python agree)"
    Run $Zig ($common + @("src\core.c", "tests\language_rules.c", "-o", "dist\language_rules.exe"))
    Run $python @("tests\verify_language_rules.py", "dist\language_rules.exe")
}

# --- application ----------------------------------------------------------
Step "KeySwitchFix.exe"
Push-Location resources
Run $Zig @("rc", "/:auto-includes", "gnu", "/c", "65001", "/fo", "app.res", "app.rc")
Pop-Location
Run $Zig ($common + @("src\app.c", "src\core.c", "src\spell.c", "src\typing.c", "src\domain.c", "src\memory.c", "resources\app.res",
          "-o", "dist\KeySwitchFix.exe",
          "-luser32", "-lgdi32", "-lcomctl32", "-lshell32", "-ladvapi32", "-lole32", "-loleaut32", "-loleacc", "-luxtheme", "-ldwmapi", "-lcrypt32", "-lcomdlg32", "-lwinhttp", "-Wl,/subsystem:windows"))

if (-not $SkipTests) {
    Step "Simulated keyboard and installer"
    & $python tests\win32sim\generate_weak.py tests\win32sim\windows.h tests\win32sim\oleacc.h |
        Set-Content -Encoding ascii dist\weak.c
    if ($LASTEXITCODE -ne 0) { Fail "Stub generation failed" }
    $simulation = @("cc", "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
        "-Wno-inconsistent-dllimport", "-Itests/win32sim", "-Isrc", "-Iresources", "-DUNICODE", "-D_UNICODE",
        "-DGetLastError=SimGetLastError", "-DSetLastError=SimSetLastError", "-O1", "dist\weak.c")
    Run $Zig ($simulation + @("tests\app_sim.c", "src\core.c", "src\spell.c", "src\typing.c", "src\domain.c", "src\memory.c", "-o","dist\app_sim.exe"))
    Run "dist\app_sim.exe" @()
    Run $Zig ($simulation + @("tests\installer_sim.c", "-o","dist\installer_sim.exe"))
    Run "dist\installer_sim.exe" @()
    Step "Windows V5 integration"
    Run $Zig ($common + @("tests\windows_v5.c", "src\core.c", "src\spell.c", "src\typing.c", "src\domain.c", "src\memory.c", "resources\app.res",
          "-o", "dist\windows_v5.exe",
          "-luser32", "-lgdi32", "-lcomctl32", "-lshell32", "-ladvapi32", "-lole32", "-loleaut32", "-loleacc", "-luxtheme", "-ldwmapi", "-lcrypt32", "-lcomdlg32", "-lwinhttp", "-Wl,/subsystem:console"))
    Run "dist\windows_v5.exe" @()
}

Step "KeySwitchFix-Uninstall.exe"
Push-Location resources
Run $Zig @("rc", "/:auto-includes", "gnu", "/c", "65001", "/fo", "uninstaller.res", "uninstaller.rc")
Pop-Location
Run $Zig ($common + @("src\installer.c", "resources\uninstaller.res",
          "-o", "dist\KeySwitchFix-Uninstall.exe",
          "-luser32", "-lshell32", "-ladvapi32", "-lole32", "-luuid", "-lgdi32", "-luxtheme", "-ldwmapi", "-Wl,/subsystem:windows"))

Sign-ReleaseFile "KeySwitchFix.exe"
Sign-ReleaseFile "KeySwitchFix-Uninstall.exe"
Step "KeySwitchFix-Setup.exe"
Push-Location resources
Run $Zig @("rc", "/:auto-includes", "gnu", "/c", "65001", "/fo", "installer.res", "installer.rc")
Pop-Location
Run $Zig ($common + @("src\installer.c", "resources\installer.res",
          "-o", "dist\KeySwitchFix-Setup.exe",
          "-luser32", "-lshell32", "-ladvapi32", "-lole32", "-luuid", "-lgdi32", "-luxtheme", "-ldwmapi", "-Wl,/subsystem:windows"))

Sign-ReleaseFile "KeySwitchFix-Setup.exe"
Step "Base installer"
Push-Location resources
Run $Zig @("rc", "/d", "KSF_BASE=1", "/:auto-includes", "gnu", "/c", "65001", "/fo", "base.res", "installer.rc")
Pop-Location
Run $Zig ($common + @("src\installer.c", "resources\base.res",
          "-o", "dist\KeySwitchFix-Base.exe",
          "-luser32", "-lshell32", "-ladvapi32", "-lole32", "-luuid", "-lgdi32", "-luxtheme", "-ldwmapi", "-Wl,/subsystem:windows"))

Sign-ReleaseFile "KeySwitchFix-Base.exe"
Run $python @("tools\package_languages.py")
Step "PE verification"
Run $python @("tests\verify_pe.py")

Step "Checksums"
$lines = @(foreach ($name in @("KeySwitchFix-Base.exe", "KeySwitchFix-Setup.exe", "KeySwitchFix-Uninstall.exe", "KeySwitchFix.exe")) {
    $hash = (Get-FileHash "dist\$name" -Algorithm SHA256).Hash.ToLower()
    "$hash  $name"
})
foreach ($pack in @(Get-ChildItem dist\languages -Filter *.kslang)) {
    $hash = (Get-FileHash $pack.FullName -Algorithm SHA256).Hash.ToLower()
    $lines += "$hash  languages/$($pack.Name)"
}
$lines | Set-Content -Encoding ascii dist\SHA256SUMS.txt
$lines

Write-Host "`nDone. Run dist\KeySwitchFix-Setup.exe to install and test." -ForegroundColor Green
