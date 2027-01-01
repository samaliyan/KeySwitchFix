# Privacy policy

Text processing stays local. Update checks are optional.

Version 5 stores the configured executable names, rules and options in preferences-v5.txt.
The optional update check records its last attempted time in update-check.ini.
Optional decision feedback holds up to 128 application and word pairs in memory until exit or reset by default. Keep decisions on this PC saves those pairs and scores in decisions.bin with Windows user DPAPI protection. This does not isolate them from software running as that user. Reset clears the decisions. Disabling persistence requests file deletion.
Explanations retain one tracked decision in memory while enabled. Suggestions and previews display text
on screen. Both selection commands use the clipboard. Supported HTML markup is republished alongside Unicode text. A compatible RTF selection can be processed locally in a hidden Windows RichEdit control when HTML is unavailable or mismatched. Unsupported content is declined. Destination apps can still ignore formatting. The original copy may appear in Windows clipboard history.

## Data processed

The application keeps physical key tokens for the current candidate word and
the current Space-separated sentence in process memory, with hard limits of 32
words and 512 characters. It also keeps the exact latest correction for a
short time so it can be undone (5 seconds for Backspace, 15 seconds for
`Ctrl + Win + Backspace`, and only in the same field). Sentence history is discarded when the
caret model becomes unreliable, including mouse clicks, navigation, window
changes, sentence termination, and unsupported punctuation. The application
also reads the foreground executable name and keyboard layout to apply
exclusions and select the correct mapping.

## Dashboard in 6.2

The dashboard renders a bundled local document in Microsoft Edge WebView2. It receives interface settings, application profile names, keyboard availability and aggregate counters. The My words page requests the personal dictionary locally. Advanced diagnostics can display the current application, the most corrected word and the latest correction if explanation is enabled. The dashboard does not receive clipboard contents or send this data to a server. Windows and WebView2 may maintain their own cache, diagnostics and update traffic. The local WebView2 profile is under the KeySwitchFix Dashboard data folder. The uninstaller's settings cleanup does not currently clear that subfolder.

Theme and quick controls are saved in languages-v6.ini and existing preference files. The statistics file also retains a rotating set of seven days of correction totals. Earlier days without local data display zero. Runtime cache files may remain after uninstalling.

## The optional update check

[GitHub’s privacy statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement) applies to requests sent to GitHub.

The daily notification is off by default. Enabling it checks the latest stable release on GitHub at most once a day. **Settings → Check for updates** makes a one-time check without enabling the daily notification. Installing an update requires a separate **Update and restart** action. Installed copies use the Base installer to retain language packs. Portable copies replace their executable in place.

**Languages → Download and install** or **Update** fetches the selected pack from [KeySwitchFix-Languages](https://github.com/samaliyan/KeySwitchFix-Languages). Manual imports and removal work offline. The app contacts api.github.com, github.com and GitHub's download hosts over HTTPS. GitHub receives ordinary request metadata including the IP address, app version and selected filename. The file name identifies the requested language. No typed text, clipboard data, settings or personal dictionary is sent. The app checks file size and SHA-256 against GitHub release metadata before use. This check does not replace a publisher signature. Temporary download files may remain after interruption.

## Data not collected

KeySwitchFix does not:

- connect for updates unless you request a check, start a download or enable daily checks;
- include analytics, telemetry, advertisements, or crash uploaders;
- write typed text, sentences or correction history to files, the registry,
  or the Windows Event Log (two exceptions store single words only and are
  listed below: the writing memory, off by default, and the personal
  dictionary of words whose correction you undid, on by default since 4.1);
- run a Windows service;
- transmit process names or settings.

Persistent settings (`settings.ini`) contain only: enabled state, sensitivity, writing-language mode, the two chosen languages (codes such as `en` and `fa`), spelling level and the level restored by the tray toggle, the personal-dictionary switch, the typing-helper switches (digits, punctuation, Persian letters, capitalisation, snippets), the writing-memory and IT-vocabulary switches, the startup preference, the end-of-word and update-check switches (4.4), and the user-maintained excluded-process list (with its per-application rules). `stats.ini` holds counters only (fixes and keys today and in total, active days, the date of the current day); the most-corrected words shown on the dashboard live in process memory. `snippets.txt` is written by the user; the application creates the commented template, reads the file, and rewrites it once when it still uses the escapes of versions 3.0 and 3.1 (`\n`, `\t` become `{n}`, `{t}`), keeping the previous file as `snippets.txt.bak`. The optional writing memory (off by default) stores, in `writing-memory.txt`, letters-only words the user finished with Space at least twice, pairs of such words typed one after the other at least twice (4.2), and the hand repairs they made, with counts; never in identifiable password fields, excluded apps, developer tools, terminals or remote sessions, and never at Enter or Tab boundaries. It can be opened, edited, or deleted from the tray menu. The `Ctrl + Win + X` clean-up uses the clipboard for the duration of one copy-and-paste and restores the previous clipboard content afterwards; KeySwitchFix keeps nothing. The text it puts on the clipboard (the cleaned selection, and the restored previous content) is marked so that Windows clipboard history and cloud clipboard skip it; the copy the target application itself makes when the selection is copied cannot be marked, so with clipboard history on (`Win + V`) the original selection can appear there, as with any Ctrl+C. The spelling ignore list (64 words) and the learned vocabulary (1,024 words the user typed that no dictionary knows) live in process memory only. The personal dictionary (**Remember undone words**) is on by default since 4.1 for new settings (a settings file from an earlier version keeps its choice) and can be turned off on the dashboard; manually added or imported words and words the user explicitly kept after Undo are added to `personal-dictionary.txt` in the settings folder (appended, or the file is rewritten whole with the same words when it is cleaned up). The tray menu opens the file for editing. Language packs (`.kslang`) are read-only word lists: the application reads them from its own `languages` folder and from `%LOCALAPPDATA%\KeySwitchFix\languages`, and never writes them.

## Uninstalling

The uninstaller asks whether to remove your data; the default answer keeps
it, so a reinstall picks up your settings, snippets and learned words. Answer
**Yes** (or run the uninstaller with `/purge`) to delete everything in
`%LOCALAPPDATA%\KeySwitchFix`, including `writing-memory.txt`. A silent
uninstall (`/silent`, used by package managers) keeps the data unless `/purge`
is added. **Forget everything learned** on the tray menu deletes the writing
memory at any time.

## Sensitive fields

Standard Win32 password edits, password fields that report the protected state through Microsoft Active Accessibility (Chrome, Edge and Firefox do), common password-manager processes, and remote-desktop clients are excluded. Some browsers and custom UI frameworks do not expose password status through standard Win32 controls, so users should pause or exit KeySwitchFix when entering particularly sensitive text in an application whose field type cannot be verified.

## Verifiability

The application uses WinHTTP for release checks and downloads. GitHub Actions runs independent build checks. The v5.0.0 Windows binaries were built and tested locally. The release includes SHA-256 checksums.
