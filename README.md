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

## KeySwitchFix 6.0.0 Stable

The offline review tool covers 30 languages. Build it with `python tools/build_review.py review.html`. This release is unsigned. Review automatic corrections in multilingual text. See [the evaluation](docs/V6_FA.md).

Right-click the tray icon and open **Languages**. Choose the interface language and at least two available Windows keyboards, then Save. Detect selects loaded keyboards. Clear all entries to use the original two-language settings. Enter an executable name such as notepad.exe before selecting languages to save a per-application override. Clear its selection to inherit the global configuration. The spelling and interface controls are global. Reopen the manager and save after changing Windows keyboards.

30 languages are included. The manager, dashboard, writing preferences, tray menu, setup and uninstall prompts use local translation catalogs. Translations include machine-assisted drafts. Selection conversion uses the current source keyboard and skips tied candidates. Space triggers automatic checks. The key tables include Shift, AltGr and ISO keys where Windows supplies a single character. Supported dead keys can combine with a base character. Selection conversion normalizes combining accents. For IMEs, finish composing before converting a selection. Unsupported sequences may be left unchanged. Additional spelling checks cover single edits. Less certain substitutions require suggestion mode or aggressive spelling. See [testing and translation](docs/V6.md).


## Download for Windows

Typed `sghl` when you meant `سلام`? KeySwitchFix can repair the word while you type. If you have already typed a whole passage, select it and press **Ctrl + Win + Z**. English and Persian are built in. Choose from 30 languages. English and Persian have contextual spelling support. The other 28 languages use single-edit suggestions.

**[Download the Windows x64 installer](https://github.com/samaliyan/KeySwitchFix/releases/download/v6.0.0/KeySwitchFix-Setup.exe)** · [Portable ZIP](https://github.com/samaliyan/KeySwitchFix/releases/download/v6.0.0/KeySwitchFix-6.0.0-Windows-x64.zip) · [Release notes](https://github.com/samaliyan/KeySwitchFix/releases/tag/v6.0.0) · [Checksums](https://github.com/samaliyan/KeySwitchFix/releases/download/v6.0.0/SHA256SUMS.txt)

Requires Windows 10 or 11 x64 with both keyboard layouts installed. To upgrade, exit KeySwitchFix from the tray and run Setup over your existing installation. To run without installing, extract the entire ZIP and keep `languages` beside `KeySwitchFix.exe`. Both modes use the same per-user settings. Run one copy at a time.

## Features introduced in 5.0.0

Open **Writing preferences and profiles** from the tray, or **My words → Manage**.
New modes start off. Choose **Apply options** to enable them. Profile saves and
dictionary edits apply immediately.

- Suggestions offer uncertain single-word repairs after Space for four seconds. Tab accepts and Esc dismisses. Technical-word protection and suggestions defer correction to word boundaries.
- Feedback adjusts scores per application. Enable Keep decisions on this PC to save decisions under your Windows account using DPAPI. Reset clears these decisions. The explanation option shows the latest tracked single-word decision, including the heuristic score, inside preferences.
- Up to 64 profiles control layout timing, spelling level, language bias and feedback learning by executable name. Exclusions take precedence.
- Search, rename by double-click, remove a selection or exchange one-word-per-line UTF-8 lists. The personal list stops at 1,024 entries without silently replacing older entries.
- Ctrl + Win + Z supports automatic or forced direction. Choose Z, Y, J or U. Smart mode preserves known words and technical terms. Ctrl + Win + X optionally applies conservative Persian spacing rules. With preview enabled, F8 sends the paste and Esc cancels within ten seconds. Supported HTML fragments retain markup. Windows RichEdit processes compatible multiline RTF selections, including changes in length. Both input and output are limited to 65,536 UTF-16 units. Complex or slow conversions are cancelled. Unsupported selections are declined. Destination applications may interpret formatting differently.
- The keyboard and mouse hooks now run on a separate thread. If the engine is busy, typing continues and the app discards stale correction context. A focus change cancels pending selection edits.
- Balanced Persian spelling is more cautious about short words and ambiguous corrections. On 2,000 generated Persian typos without context, 63% were corrected and 1.9% were changed incorrectly. The test data also informed tuning. Results vary with text and settings.

[Read the full 5.0.0 release notes](docs/RELEASE_5.0.0.md) · [Test report in Persian](docs/V5_FA.md)

## Quick reference

| Action | Shortcut |
| --- | --- |
| Convert selected text | Ctrl + Win + Z |
| Clean up Persian letters, digits and punctuation | Ctrl + Win + X |
| Accept or dismiss a suggestion | Tab or Esc |
| Paste or cancel a preview | F8 or Esc |
| Undo the last correction in the same field | Backspace or Ctrl + Win + Backspace |
| Pause or resume | Ctrl + Win + K |

## What it does

KeySwitchFix notices when a word or sentence fragment was typed using the wrong
keyboard layout, replaces it, and switches the target application's layout
automatically. It works between English and Persian out of the box, and
supports 30 languages through the tray menu (see
[Language pairs](#language-pairs)).

| Physical keys | Wrong output | Corrected output |
| --- | --- | --- |
| `password` | `حشسسصخقی` | `password` |
| `sghl` | `sghl` | `سلام` |
| `;jhf` | `;jhf` | `کتاب` |
| `nv clhkd ;i` | `nv clhkd ;i` | `در زمانی که` |

Detection is confidence-based: the intended word must exist in the opposite-language dictionary while the text produced by the active layout must not. Proper-prefix guards prevent valid words from being changed while they are still being typed. Unambiguous mistakes are corrected immediately; ambiguous matches are checked after an adaptive typing pause or at Space, Enter, or Tab.

## Highlights

- Native Win32 C application with no .NET or external runtime
- Any two languages: English and Persian built in, 14 more as language packs (Arabic, Bulgarian, Dutch, French, German, Greek, Hebrew, Italian, Polish, Portuguese, Russian, Spanish, Turkish, Ukrainian), and a tool to build packs for others
- Offline spelling correction for Persian and English with Off / Conservative / Balanced / Aggressive levels
- Half-space (`می‌پرسیدند`) and missing-space (`in the`, `در خانه`) repair
- Spelling in context: Persian word pairs from Wikipedia and your own phrases pick the repair that fits the sentence
- Learns your own vocabulary: undo a fix with Backspace and keep typing, and the word is yours across restarts; a word you repair by hand is unlearned as a typo
- Effective union of 159,852 offline English and Persian spellings
- 20,000 common and 2,000 frequent entries per language from wordfreq 3.1.1
- Works across desktop applications using physical scan-code mapping
- Supports both Windows **Persian** and **Persian (Standard)** key layouts
- Corrects clear mistakes while typing, without waiting for Space
- Protects valid longer words with offline prefix dictionaries and an adaptive pause
- Recognizes common two-key and three-key words using sentence context
- Re-evaluates the current sentence from its beginning, so later evidence can repair earlier words
- Auto mode for ambiguous collisions, or a fixed preference for either language of the pair
- Recognizes common unshifted initial `آ` spellings such as `ایا`
- Undo the latest correction with one plain **Backspace**; `Ctrl + Win + Backspace` remains a fallback
- Treats Shift+Space as a Persian ZWNJ boundary, so `می‌خواهم` and `کتاب‌ها` are repaired and re-typed exactly
- Re-arms its keyboard hook automatically if Windows silently detaches it
- Types the keys itself while an application is slow to switch layouts, or never does, so `standard` never becomes `staدیشقی`; finds the real input window of Store/UWP apps
- Digits that follow the language (`۱۲۳` in Persian, `123` in English), Persian `؟ ، ؛` after Persian words, Arabic `ي ك` typed as Persian `ی ک`
- Capitalises English sentences and the lone `i`, without touching code editors
- Snippets with date and time macros, including the Jalali calendar (`{jdate:long}` → `۲۱ شهریور ۱۴۰۵`)
- `Ctrl + Win + X` cleans up compatible selections (Persian letters, digits, punctuation, when Persian is one of your two languages), and attempts to restore the previous clipboard unless a newer copy has replaced it
- Statistics: fixes today and all time, keys, active days, time saved, most-corrected words
- **Exclude this app** from the tray menu and `Ctrl + Win + K` to pause/resume
- Localized dashboard (settings apply instantly), tray controls and a Statistics page with diagnostics
- Per-user installer, desktop/Start Menu shortcuts, startup option, and clean uninstaller
- Local text processing. Only the optional update check uses the network. No telemetry or background service.
- Compact native executable with all word resources embedded

## Language pairs

For three or more keyboards, use **Languages** in the tray menu. The following controls apply to the two-language mode.

Open the dashboard and choose the two languages on the **Correction** page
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
2. Download `KeySwitchFix-Setup.exe`.
3. Run Setup and select **Install**. Administrator access is not required.
4. Select **Finish** to close Setup and launch KeySwitchFix.

## Code signing policy

**Current status.** Version 6.0.0 is unsigned. Windows may show an unknown publisher warning. The SignPath Foundation policy below describes a proposed signing process. A SHA-256 checksum can verify a download against the published file, but does not identify its publisher.

**Planned attribution, applicable only to future releases signed through the program**

> Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/)

| Role | Member | Responsibility |
| --- | --- | --- |
| Author and committer | [@samaliyan](https://github.com/samaliyan) | Maintain the source and build scripts. |
| Reviewer | [@samaliyan](https://github.com/samaliyan) | Review every external contribution before merging, including changes to workflows and dependencies. |
| Signing approver | [@samaliyan](https://github.com/samaliyan) | Check the source revision, build and test results, then manually approve each signing request. |

All team members must use multi-factor authentication on GitHub and SignPath. Only KeySwitchFix binaries built from the reviewed source by [GitHub Actions](https://github.com/samaliyan/KeySwitchFix/actions/workflows/release.yml) are eligible. The application, installer and uninstaller must share the product name `KeySwitchFix` and the same product version. Third-party binaries are excluded from signing.

[Privacy policy](https://github.com/samaliyan/KeySwitchFix/blob/main/docs/PRIVACY.md) · [Report a problem](https://github.com/samaliyan/KeySwitchFix/issues)

Text processing stays local. The optional update check contacts GitHub only when enabled. See the [GitHub Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement).

## Use

- KeySwitchFix starts enabled and can start automatically with Windows.
- Click the tray icon or use the desktop shortcut to open the dashboard. Dashboard changes apply immediately. In Writing preferences and profiles, use **Apply options**.
- The tray icon turns grey while correction is paused.
- Choose your two languages on the **Correction** page (**Languages**).
- Right-click the tray icon to pause correction, choose **Writing language**, toggle **Fix spelling mistakes**, exclude the app you last typed in, or exit.
- Press `Ctrl + Win + K` to pause or resume correction from anywhere.
- Press `Ctrl + Win + X` to clean up the selected text in supported text fields.
- Press `Ctrl + Win + Z` to convert the selected text to the other keyboard layout (`sghl` ↔ `سلام`).
- Type a snippet shortcut (for example `tarikh`) and press Space to expand it; **Edit snippets…** opens the list.
- Closing the dashboard hides it to the tray; choosing **Exit** stops the program.
- If Windows Explorer restarts, the tray icon restores itself automatically.

If correction does not occur, open the dashboard and confirm:

- The status card at the top says `Protection is active` (not `Not working: …`, which names the problem)
- On the **Statistics** page, `Keyboard hook: running`
- On the **Statistics** page, `Typing in <app> with the <language> layout` names the application you typed in and one of your two languages (`Unsupported` means the keyboard belongs to neither)
- The app is not listed under **Excluded apps**, and is not a code editor, terminal or remote-desktop window (those are skipped on purpose)

## Privacy and security

Selection commands use the Windows clipboard. Copied text can appear in clipboard history. Avoid using these commands on sensitive data. If a password field is not identified by the target application, pause correction before typing.

During automatic correction, KeySwitchFix tracks the current word and sentence in
memory, bounded to 32 words or 512 characters. That history is discarded on
caret movement, mouse clicks, window changes, sentence termination, or
unsupported punctuation. Text processing is local. The optional update check connects to GitHub through WinHTTP.
Personal words and optional writing memory are stored locally. Application profiles include executable names.
Password fields (standard Windows fields,
and browser fields that report themselves as protected through
accessibility), password managers and remote-desktop windows are skipped. See
[Privacy design](docs/PRIVACY.md) and [Security policy](SECURITY.md).

Windows prevents lower-integrity processes from injecting input into elevated applications. If a target application runs as administrator, KeySwitchFix must run at the same integrity level to edit it.

## Requirements

- Windows 10 or Windows 11, x64
- The keyboard layouts of your two languages installed in Windows (English and Persian by default)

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

The physical keys for Persian `مثل` also spell valid English `leg`; similarly,
`of` maps to Persian `خب`. Auto mode uses weighted document language and
sentence position. A two-key collision is never guessed from frequency alone.
If Persian should win even for an isolated collision, right-click the tray icon
and choose **Writing language → Prefer Persian for collisions** (the menu names
the two languages of your pair).
