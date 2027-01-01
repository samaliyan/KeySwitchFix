<div align="center">
  <img src="resources/app-icon.png" width="96" alt="KeySwitchFix icon">
  <h1>KeySwitchFix</h1>
  <p>Private keyboard layout repair for Windows with 30 languages, local spelling and per-application language settings.</p>

  [![CI](https://github.com/samaliyan/KeySwitchFix/actions/workflows/ci.yml/badge.svg)](https://github.com/samaliyan/KeySwitchFix/actions/workflows/ci.yml)
  [![Latest release](https://img.shields.io/github/v/release/samaliyan/KeySwitchFix)](https://github.com/samaliyan/KeySwitchFix/releases/latest)
  [![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE.txt)
  [![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4.svg)](#requirements)

  [Download](https://github.com/samaliyan/KeySwitchFix/releases/latest) · [Persian README](README_FA.md) · [Report a bug](https://github.com/samaliyan/KeySwitchFix/issues/new?template=bug_report.yml)
</div>

## KeySwitchFix 6.4.0 Stable

| Windows x64 | Approx. size | Which one should I use? |
|---|---|---|
| [**Setup**](https://github.com/samaliyan/KeySwitchFix/releases/download/v6.4.0/KeySwitchFix-Setup.exe) | 78 MB | Full installer with all 30 languages. Choose the ones you want offline. |
| [**Base**](https://github.com/samaliyan/KeySwitchFix/releases/download/v6.4.0/KeySwitchFix-Base.exe) | 17 MB | English and Persian included. Best for upgrades or downloading just the languages you need. |
| [**Portable**](https://github.com/samaliyan/KeySwitchFix/releases/download/v6.4.0/KeySwitchFix-6.4.0-Windows-x64.zip) | 130 MB | All languages without installation. Extract the entire ZIP to a writable folder. |

**Upgrading from 6.3.0 or earlier?** Exit KeySwitchFix and run **Base** once over your installed copy to keep your settings and packs. Setup and Base run the same app. Only the bundled languages differ.

[Release notes](https://github.com/samaliyan/KeySwitchFix/releases/tag/v6.4.0) · [SHA-256](https://github.com/samaliyan/KeySwitchFix/blob/v6.4.0/docs/SHA256SUMS-6.4.0.txt) · [Language packs](https://github.com/samaliyan/KeySwitchFix-Languages#readme) · [Update guide](docs/V640.md)

## Fix a keyboard layout mistake

Typed **`kezboard`** instead of **`keyboard`**? German QWERTZ and US English QWERTY swap the Y and Z keys. KeySwitchFix uses the physical keys to recover the intended text. Select an existing passage and press **Ctrl + Win + Z** to convert it.

| Active keyboard | Intended keyboard | Typed | Intended |
|---|---|---|---|
| German | US English | `kezboard` | `keyboard` |
| US English | German | `Yeit` | `Zeit` |
| German | US English | `szstem` | `system` |

## What’s new in 6.4.0

**Settings → Check for updates** checks GitHub once. If a newer stable build exists, select **Update and restart**. Setup installations keep existing packs and preferences. Portable copies need write access to their folder. Daily checks in Advanced settings are off by default and only notify you. You can also check from the tray menu.

In **Languages**, select a language and click **Download and install**, **Update** or **Remove**. Update fetches the latest pack even if it is already current. Remove it from active language pairs and profiles before deleting. Online installation uses Windows tar.exe. Use **Local file** for offline import. English and Persian are built in. Windows keyboard layouts must still be enabled separately.

## Dashboard

Open the tray icon to see the six-page dashboard. Use the globe selector for the interface language and the moon or sun for light and dark themes. In **Languages**, choose Detect, select two or more available layouts and Save. In **Applications**, enter a program name such as WINWORD.EXE to save an override. The overview example illustrates German and US English, independently of your actual enabled keyboards.

**Settings** → Advanced settings opens seven sections inside the dashboard. Correction, typing, memory, writing preferences, application rules, dictionary tools and diagnostics no longer open a separate settings window. Switches in Correction and Typing take effect immediately. Save exclusions and profiles explicitly, and use Apply options for writing preferences. The tray shortcuts open the same dashboard. WebView2 is required to display settings. The optional Microsoft WebView2 installer in the Windows ZIP requires internet access.

## Get started

1. Install on Windows 10 or 11 x64, or extract the entire portable ZIP. Keep the languages folder beside the executable. Exit any previous copy before upgrading.
2. Install your keyboards in Windows. Right-click the tray icon and open **Languages**. Choose **Detect**, select at least two keyboards and save. The original pair is English and Persian.
3. For an app-specific set, enter its executable name before selecting languages. Clear its selection to return to global settings. Run Detect again after changing Windows keyboards.

**Unsigned release.** Check the [signing policy](#code-signing-policy) before installation. Similar layouts can produce ambiguous results. Use the fewest languages you need per app.

## 30 supported languages

| Arabic – Finnish | French – Persian | Polish – Urdu |
|---|---|---|
| Arabic (AR) | French (FR) | Polish (PL) |
| Armenian (HY) | Georgian (KA) | Portuguese (PT) |
| Azerbaijani (AZ) | German (DE) | Romanian (RO) |
| Bulgarian (BG) | Greek (EL) | Russian (RU) |
| Croatian (HR) | Hebrew (HE) | Serbian (SR) |
| Czech (CS) | Hindi (HI) | Spanish (ES) |
| Danish (DA) | Hungarian (HU) | Swedish (SV) |
| Dutch (NL) | Italian (IT) | Turkish (TR) |
| English (EN) | Norwegian Bokmål (NB) | Ukrainian (UK) |
| Finnish (FI) | Persian (FA) | Urdu (UR) |

Choose the interface language separately from your keyboards. Translations include machine-assisted text. Some longer labels may be clipped. See [translation and testing](docs/V6.md) and the [evaluation in Persian](docs/V6_FA.md).

## Features

| Feature | What you can do |
|---|---|
| Layout detection | Enable several Windows keyboards, detect loaded layouts, switch after a correction and choose a preferred language in two-language mode. |
| App profiles | Use different keyboard sets in Word and Chrome, exclude applications and pause globally. |
| Selected text | Convert a selection, choose a direction, preview, cancel or undo. Compatible HTML and RTF selections retain formatting. |
| Spelling | Use contextual correction for English and Persian and single-edit suggestions for the other 28 languages. |
| Writing tools | Expand snippets and date macros, learn vocabulary from undo, manage ignored words and use language-specific typing helpers. |
| Input methods | Handle supported accents, Shift and AltGr. Finish IME composition before converting a selection. |
| Desktop integration | Use tray controls, configurable shortcuts, startup options, local statistics and diagnostics. |
| Privacy | Process text locally with no telemetry. Update checks are optional. Selection commands use the clipboard. |

## Quick reference

| Action | Shortcut |
| --- | --- |
| Convert selected text | Ctrl + Win + Z |
| Clean up Persian letters, digits and punctuation | Ctrl + Win + X |
| Accept or dismiss a suggestion | Tab or Esc |
| Paste or cancel a preview | F8 or Esc |
| Undo the last correction in the same field | Backspace or Ctrl + Win + Backspace |
| Pause or resume | Ctrl + Win + K |

## Highlights

- Native Win32 C language engine. The dashboard uses [Microsoft WebView2](https://developer.microsoft.com/en-us/microsoft-edge/webview2/). No .NET installation is required.
- 30 supported languages, including 28 bundled language packs and tools to build additional packs
- Offline spelling correction for Persian and English with Off / Conservative / Balanced / Aggressive levels
- Half-space (`می‌پرسیدند`) and missing-space (`in the`, `در خانه`) repair
- Spelling in context: Persian word pairs from Wikipedia and your own phrases pick the repair that fits the sentence
- Learns your own vocabulary: undo a fix with Backspace and keep typing, and the word is yours across restarts; a word you repair by hand is unlearned as a typo
- Effective union of 159,852 offline English and Persian spellings
- Language packs use ranked vocabulary and supplemental word lists. See [data sources](third-party/README.txt)
- Works across desktop applications using physical scan-code mapping
- Supports both Windows **Persian** and **Persian (Standard)** key layouts
- In two-language mode, clear mistakes can be corrected before Space. Multilingual mode checks words at Space
- Protects valid longer words with offline prefix dictionaries and an adaptive pause
- Recognizes common two-key and three-key words using sentence context
- Re-evaluates the current sentence from its beginning, so later evidence can repair earlier words
- Auto mode for ambiguous collisions, or a fixed preference for either language of the pair
- Recognizes common unshifted initial `آ` spellings such as `ایا`
- Undo the latest correction with one plain **Backspace**; `Ctrl + Win + Backspace` remains a fallback
- Treats Shift+Space as a Persian ZWNJ boundary, so `می‌خواهم` and `کتاب‌ها` are repaired and re-typed exactly
- Re-arms its keyboard hook automatically if Windows silently detaches it
- Continues typing through delayed layout switches in supported Windows applications
- Digits that follow the language (`۱۲۳` in Persian, `123` in English), Persian `؟ ، ؛` after Persian words, Arabic `ي ك` typed as Persian `ی ک`
- Capitalises English sentences and the lone `i`, without touching code editors
- Snippets with date and time macros, including the Jalali calendar (`{jdate:long}` → `۲۱ شهریور ۱۴۰۵`)
- `Ctrl + Win + X` cleans up compatible selections (Persian letters, digits, punctuation, when Persian is one of your two languages), and attempts to restore the previous clipboard unless a newer copy has replaced it
- Statistics: fixes today and all time, keys, active days, time saved, most-corrected words
- **Exclude this app** from the tray menu and `Ctrl + Win + K` to pause/resume
- Localized dashboard (settings apply instantly), tray controls and a Statistics page with diagnostics
- Per-user installer, desktop/Start Menu shortcuts, startup option, and clean uninstaller
- Local text processing. Only requested downloads and update checks use the network. No telemetry or background service.
- Compact native executable with all word resources embedded

## Language pairs

For three or more keyboards, use **Languages** in the tray menu. The following controls apply to the two-language mode.

For the default pair, open **Advanced settings** and choose two languages on the **Correction** page
(**Languages**). Both keyboards must be installed in Windows
(**Settings → Time & language → Language & region**). The change applies at
once; the status card names a keyboard that is missing.

- English and Persian are built in. They also have spelling correction, the
  IT vocabulary and the typing helpers (Persian digits and punctuation, Arabic
  `ي ك` as Persian `ی ک`, English capitalisation). A helper whose language
  is not in your pair is switched off (greyed); layout repair, Undo,
  snippets and the writing memory work for every language.
- The other languages are files in the `languages` folder next to
  `KeySwitchFix.exe` (Setup installs them). Advanced: a pack you build
  yourself goes in `%LOCALAPPDATA%\KeySwitchFix\languages` and appears the
  next time you open a list; [Language packs](docs/LANGUAGE_PACKS.md)
  explains how to build one.
- A keyboard counts for a language when Windows files it under that
  language (a German keyboard under German) and it types that alphabet, or,
  for a non-Latin alphabet, when it is filed under English and only one
  language of the pair writes that alphabet.

## Install

1. Open the [latest release](https://github.com/samaliyan/KeySwitchFix/releases/latest).
2. Download **Setup** or **Base** from the table above.
3. Run Setup and select **Install**. Administrator access is not required.
4. Select **Finish** to close Setup and launch KeySwitchFix.

## Code signing policy

**Current status.** Version 6.3.0 is unsigned. Windows may show an unknown publisher warning. The SignPath Foundation policy below describes a proposed signing process. A SHA-256 checksum can verify a download against the published file, but does not identify its publisher.

**Planned attribution, applicable only to future releases signed through the program**

> Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/)

| Role | Member | Responsibility |
| --- | --- | --- |
| Author and committer | [@samaliyan](https://github.com/samaliyan) | Maintain the source and build scripts. |
| Reviewer | [@samaliyan](https://github.com/samaliyan) | Review every external contribution before merging, including changes to workflows and dependencies. |
| Signing approver | [@samaliyan](https://github.com/samaliyan) | Check the source revision, build and test results, then manually approve each signing request. |

All team members must use multi-factor authentication on GitHub and SignPath. Only KeySwitchFix binaries built from the reviewed source by [GitHub Actions](https://github.com/samaliyan/KeySwitchFix/actions/workflows/release.yml) are eligible. The application, installer and uninstaller must share the product name `KeySwitchFix` and the same product version. Third-party binaries are excluded from signing.

[Privacy policy](https://github.com/samaliyan/KeySwitchFix/blob/main/docs/PRIVACY.md) · [Report a problem](https://github.com/samaliyan/KeySwitchFix/issues)

Text processing stays local. Manual downloads and update checks contact GitHub. Daily checks are optional. See the [GitHub Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement).

## Use

- KeySwitchFix starts enabled and can start automatically with Windows.
- Click the tray icon or use the desktop shortcut to open the dashboard. Switches apply immediately. Save keyboard selections and application profiles explicitly. In Writing preferences and profiles, use **Apply options**.
- The tray icon turns grey while correction is paused.
- Choose your two languages on the **Correction** page (**Languages**).
- Right-click the tray icon to pause correction, choose **Writing language**, toggle **Fix spelling mistakes**, exclude the app you last typed in, or exit.
- Press `Ctrl + Win + K` to pause or resume correction from anywhere.
- Press `Ctrl + Win + X` to clean up the selected text in supported text fields.
- Press `Ctrl + Win + Z` to convert the selected text to the other keyboard layout (`kezboard` → `keyboard`).
- Type a snippet shortcut (for example `tarikh`) and press Space to expand it; **Edit snippets…** opens the list.
- Closing the dashboard hides it to the tray; choosing **Exit** stops the program.
- If Windows Explorer restarts, the tray icon restores itself automatically.

If correction does not occur, open **Advanced settings** and confirm:

- The status card at the top says `Protection is active` (not `Not working: …`, which names the problem)
- On the **Statistics** page, `Keyboard hook: running`
- On the **Statistics** page, `Typing in <app> with the <language> layout` names the application you typed in and one of your two languages (`Unsupported` means the keyboard belongs to neither)
- The app is not listed under **Excluded apps**, and is not a code editor, terminal or remote-desktop window (those are skipped on purpose)

## Privacy and security

Selection commands use the Windows clipboard. Copied text can appear in clipboard history. Avoid using these commands on sensitive data. If a password field is not identified by the target application, pause correction before typing.

During automatic correction, KeySwitchFix tracks the current word and sentence in
memory, bounded to 32 words or 512 characters. That history is discarded on
caret movement, mouse clicks, window changes, sentence termination, or
unsupported punctuation. Text processing is local. Requested downloads and update checks connect to GitHub through WinHTTP.
Personal words and optional writing memory are stored locally. Application profiles include executable names.
Password fields (standard Windows fields,
and browser fields that report themselves as protected through
accessibility), password managers and remote-desktop windows are skipped. See
[Privacy design](docs/PRIVACY.md) and [Security policy](SECURITY.md).

Windows prevents lower-integrity processes from injecting input into elevated applications. If a target application runs as administrator, KeySwitchFix must run at the same integrity level to edit it.

## Requirements

- Windows 10 or Windows 11, x64
- Windows keyboard layouts for the languages you use
- WebView2 Runtime for the dashboard and Windows tar.exe for online language installation

## Build from source

The reproducible cross-build uses GCC for native core tests and Zig for the Windows x64 binaries:

```bash
npm install --prefix /tmp/keyswitchfix-zig @oven/zig-linux-x64@0.12.0-dev.1286
ZIG=/tmp/keyswitchfix-zig/node_modules/@oven/zig-linux-x64/zig ./build-native.sh
```

Required tools: Bash, GCC, Python 3 with `wordfreq==3.1.1` (for the spelling rank tables and the language packs), npm, and `zip` and `unzip` for release packaging. wordfreq is needed to generate the rank tables once; after that, a build without wordfreq skips the language packs (English and Persian only).

On Windows, `build-windows.ps1` performs the same steps natively (Python 3 and a
Zig installed in `C:\zig`, with wordfreq for data generation):

```powershell
python -m pip install wordfreq==3.1.1
pwsh -File ./build-windows.ps1 -RequirePacks
```

The build performs:

- strict C compilation with `-Wall -Wextra -Werror`
- generation of the spelling rank tables from wordfreq when they are absent
- positive and negative dictionary/mapping tests and the spelling test suite
- language-pack tests, and a check that the pack builder (Python) and the app (C) normalise words identically
- a simulation of the keyboard hook on Linux: words typed through the real hook code with simulated US, Persian, Russian, German, French (AZERTY) and Arabic keyboards, plus Setup's language-pack step
- every test again under AddressSanitizer and UBSan
- x64 Windows GUI PE validation
- exact verification of embedded dictionaries and Setup payloads

See [Architecture](docs/ARCHITECTURE.md), the
[three-round 2.9 review](docs/STRICT_REVIEW_2.9.0.md), the
[2.8 review](docs/REVIEW_2.8.0.md), the
[three-cycle 2.7 review](docs/STRICT_REVIEW_2.7.0.md), and
[Contributing](CONTRIBUTING.md) before submitting changes.

## Uninstall

Use **Windows Settings → Apps → Installed apps → KeySwitchFix → Uninstall**. The uninstaller removes the application, startup entry, Installed Apps registration, and KeySwitchFix shortcuts. You can choose whether to keep your settings and learned data (the default keeps them); removing them also removes the language packs you added to `%LOCALAPPDATA%\KeySwitchFix\languages`. A silent uninstall (`/silent`) keeps them too; add `/purge` to remove them.

## License

Application code is released under the [MIT License](LICENSE.txt). Embedded
dictionary and frequency resources have their respective notices in
[`third-party/`](third-party/README.txt).
