## [6.5.0] - Unreleased

- Manage Windows keyboards and language packs together. Check for changed downloads before updating.

## [6.4.0] — Stable

- Install, refresh and remove 28 optional language packs in Languages. Local file import remains available offline.
- Verify download sizes and SHA-256 against GitHub release metadata.
- Preserve installed languages and settings during Base upgrades. Stage portable updates with rollback on launch failure.
- Opt into daily update notifications in Advanced settings.
- Check for a stable app release on demand and install it after confirmation.

## [6.3.0] — Stable

- Base installer with English and Persian, full offline installer with selectable languages and 28 individual ZIP updates.
- Three-second deadline per clipboard read, explicit F8 plain-text fallback and spelling regression checks.

- Self-contained language packs, safer spelling and bounded clipboard reads.
- Unicode and HTML character references in formatted selections.

## [6.2.1] — Stable

Fixes found in a review of 6.2.0. No new features. See [6.2.1](docs/V621.md).

- Correction no longer stops while a message box, a file picker or the tray menu is open. They were shown with the engine lock held, so every key passed through uncorrected until they were closed (also on a first run without WebView2). The locking contract is now written down in `src/app.c`.
- IME pop-up events change the engine state under the lock.
- A key the engine must swallow (Tab, Esc, F8, Backspace for Undo) waits a few milliseconds for a busy UI thread instead of reaching the application; a key-up is no longer swallowed after keys passed through unseen; a busy UI thread is not taken for a detached hook.
- Choosing "Windows" as the interface language read outside the locale table and could flip the window direction at random.
- WebView2: a clear message with a button to the download page; Settings tries again each time it is opened, so installing the runtime no longer needs a restart; a slow first start (up to a minute) is not reported as a missing runtime; loader copies left in the data folder by a crash or shutdown are removed.
- A clean-up or conversion cancelled right after the copy was sent no longer leaves the selection on the clipboard; a copied picture no longer blocks clean-up.
- Spelling for the 28 additional languages applies a swap of two letters without asking only in words of five letters or more.
- The Persian interface (menus, messages, Setup) was rewritten by hand: 374 strings. Statistics no longer append the English plural "s" in other languages.

## [6.2.0] — Stable

- Move all seven advanced settings sections into the dashboard, including application profiles, personal words and diagnostics. WebView2 is now required for settings.
- Ask before discarding edits, normalize application names and prevent edits while keyboard selections are being saved.
- Report unavailable conversion shortcuts and refine Persian terminology.

## [6.1.0] — Stable

- Add a localized, offline dashboard with dark mode and per-app keyboard selection.
- Match the native settings, language manager, writing preferences and Setup to the dashboard theme.
- Correct ambiguous action labels across 28 translated dashboards.
- Skip low-confidence three-letter layout changes and weak substitutions in short words.
- Test the offline dashboard and native controls across 30 locales and both themes.

## [6.0.0] — Stable

- Select enabled Windows keyboard layouts and language sets per executable. Keep existing two-language settings as the default after upgrade.
- Rank multiple possible readings locally, including Greek accents and final sigma. Preserve known source words and skip conflicting tied readings.
- Add a local single-edit spelling index for 28 additional languages and keep the English and Persian contextual models.
- Localize the dashboard, tray, preferences and installer with 30 editable catalogs. Add RTL layout and automated format-argument checks.
- Preserve Office formatting across HTML line folds and add native Windows, application and workload tests.

## [5.0.0] — Stable

- Preserve the selection when shortcut keys are released during hotkey dispatch. Cancel on focus changes or new input.

- Writing preferences, application profiles, suggestions, feedback and dictionary manager.
- Safer clipboard operations, selection preview, advanced Persian spacing and mixed-language protection.
- Native UTF-8 test fallback and update scheduling repairs.
- Separate hook thread with fail-open handling, optional DPAPI feedback storage, conservative Persian spelling and additional spacing rules.
- Multiline RichEdit RTF conversion with variable-length edits, clipboard sequence reconciliation and optional timestamped release signing.
- HTML selection conversion with offset verification and native Windows, Office and Chrome integration tests.

# Changelog

All notable changes to KeySwitchFix are documented here. The project follows [Semantic Versioning](https://semver.org/).

## [4.4.0] - 2026-11-21

More control over when and where the program corrects, and the technical
points left open by the review of 4.3.

### New

- **Fix at end of word only** (Correction page). The program no longer
  changes a word while you are still typing it; it decides at Space, Enter
  or Tab. Fewer surprises, at the price of seeing the repair a moment
  later. Off by default.
- **Rules per application** in the excluded-apps list: `WINWORD.EXE:spelling`
  keeps the layout repair there and switches spelling off;
  `Telegram.exe:slow` corrects there only at the end of a word. A plain
  name still excludes the application altogether.
- **Never change this word again**: the tray menu names the last word the
  program changed. One click keeps it for good, for spelling and for the
  layout decision (a kept word is no longer converted to the other
  language either).
- **My words** (Memory & words page): type a word and press Keep or Remove,
  without editing the file by hand.
- **Convert selected text** with `Ctrl + Win + Z`: the selection is
  rewritten as the same keys would have typed it in the other layout
  (`sghl nsj lk` ↔ `سلام دست من`), for the cases automatic detection
  missed, and the application is switched to that layout.
- **English spelling in context.** A table of 141,152 English word pairs
  (from the SymSpell bigram counts, Google Books Ngram) lets the word
  before and after choose the repair, as Persian has had since 4.2: with
  the word before, 87 % of the evaluation typos are fixed instead of 82 %,
  with fewer wrong repairs and no valid word changed.
- **Check for updates** (off by default). When you turn it on, the program
  asks GitHub once a day for the latest release tag and tells you in the
  tray when there is a newer version. Nothing is downloaded or installed,
  and nothing about you is sent. With it off the program makes no network
  request at all, as before.
- **Silent install**: `KeySwitchFix-Setup.exe /silent` installs or updates
  without a window (`/nolaunch` leaves the program closed), for winget and
  scripts.

### Changed

- **A conversion made in the middle of a word is taken back** when the
  finished word turns out to be nothing in the layout it was converted to,
  while the keys spell a name or a form of the original layout.
- **Terminals**: the first word of a line is not changed while it is typed
  (a password at a prompt shows nothing); it is still repaired at Space.
- **Less work per key.** The names of the foreground programs are kept for
  a minute instead of being asked from Windows up to eight times at every
  focus change.
- **A program that has hung with the clipboard** no longer makes clean-up
  wait for it (and with it every key, since the hooks share that thread):
  clean-up is skipped with a note.
- **`settings.ini` is UTF-16**: an excluded program whose name has letters
  outside the system code page is kept across restarts. An existing file
  is converted once.
- The frequent-word lists and the collision priors were regenerated with
  the current generator (four short Persian words and six priors were
  missing), and CI now checks that they reproduce.
- The release workflow builds with a read-only token and publishes from a
  second job that runs no downloaded code.

## [4.3.0] - 2026-11-21

Correctly typed words are left alone: names, brands and everyday words no
dictionary lists are no longer "corrected" or turned into the other
language. The result of a full independent review of the program.

### A much larger vocabulary

- **Names, brands and new words stay as typed.** Before, a word that was in
  no dictionary was treated as a typo of the nearest dictionary word:
  `zach` → `each`, `binance` → `finance`, `ollama` → `llama`, `practise` →
  `practice`, `deepseek` → `deep seek`. A new *wide lexicon* of 158,000
  English tokens that real text contains (wordfreq, one use in 30 million
  words or more) and 26,000 Persian ones now marks them as words. Typing the
  80,000 most frequent English words through the hook changed 4,937 of them
  (6.2 %) in 4.2 and changes 454 (0.6 %) now; of those, the spelling
  changes are almost all real misspellings (`recieve`, `teh`,
  `definately`), which are still fixed. On the fixed evaluation set the
  typos fixed are unchanged (82 % at Balanced) and the valid corpus words
  changed fell from 2.6 % to 0 %.
- **Curated lists** in `tools/lexicon/`: 1,100 products, tools, companies
  and Persian names in Latin letters (`chatgpt`, `supabase`, `digikala`,
  `rezaei`), 900 Persian loanwords, brands, names, cities and colloquial
  spellings (`گیتهاب`, `دیجیکالا`, `بعدن`), and the classic English
  misspellings that must stay repairable. Add your own words there and
  rebuild.
- **The layout decision uses it too.** A name or an inflected form typed in
  the right layout is no longer converted because the other layout's
  reading happens to be a word, and never while it is still being typed:
  `kavanaugh` (was `نشرشدشعلا`), `قشرهای` (was `ravihd`), `بمعنای`.
  Inflected forms the dictionary implies (`hordes`, `مخالفم`) are repair
  targets at the end of a word.

### Layout detection

- Persian words ending in `و` `ک` `گ` are no longer read as an English word
  plus `,` `;` `'` (`خنک` → `ok;`, `مهمون` → `lil,`).
- A common word of the layout in use does not become a frequent word of the
  other one on frequency alone (`زخمی` → `cold`, `سعد` → `sun`); two-key
  words are never guessed from frequency.
- Punctuation typed with letter keys no longer breaks the word next to it:
  Persian `«شهرداری»`, English `[high, low]`, `12, and`, `sci-fi`.
- A layout switched by hand is kept for a word that is a word in it (`leg`,
  `sms` are not flipped back to Persian).
- The beginning of a common word waits instead of being converted mid-word
  (`lockd`…, `jugg`…); a rare target waits for a pause or the end of the
  word.
- Media keys (Play, Volume) are no longer counted as the letters whose scan
  codes they share.
- After Undo, `?` and `,` are shaped for the restored word's language.

### Fixes

- **Uninstall** left the program folder behind: the self-delete command was
  quoted in a way `cmd` could not run.
- **Setup** closed with Esc or the close box after installing did not start
  the new version, leaving the updated program closed.
- **Clean-up (Ctrl+Win+X)**: a cancelled clean-up could leave the selection
  on the clipboard instead of your content; a clipboard holding only a
  metafile was emptied; letters inside URLs and file names are no longer
  changed (`ي` in a link), nor are code operators in Persian text
  (`x = y ? 1 : 2;`).
- **Writing memory**: once 512 repairs were learned, every new one replaced
  the one before it, so nothing new was learned; a file that could not be
  read was treated as empty and could be overwritten.
- The tray icon handle could be destroyed although Windows owns it.

### Data and build

- `tools/generate_wide_lexicon.py` builds `resources/*-wide*.bloom` from
  wordfreq 3.1.1 and `tools/lexicon/` (0.6 MB in the program; build
  products like the rank tables). `docs/SPELLING.md` describes the rules.
- New regression corpora (`tests/corpus/english-names.txt`,
  `persian-forms.txt`), spelling checks for names and attested
  misspellings, and a hook simulation of the cases above.

## [4.2.0] - 2026-10-14

Spelling reads the words around a typo, not only the typo itself.

### Spelling in context

- **The words around a typo choose its repair.** A table of 734,003 Persian
  word pairs (how much more often two words stand next to each other than
  chance), counted in 79 million words of Persian Wikipedia, adds weight to
  a repair that fits the word before it and the word after it.
- **The next word can settle the previous one.** A word spelling could not
  decide alone is looked at again when the next word is finished, and
  repaired in place: `به بزان مادری` → `به زبان مادری`, `فرق داته باشد` →
  `فرق داشته باشد`. One Backspace restores both words as typed and keeps the
  one that was changed.
- **Your own phrases count too.** With the writing memory on, two words you
  type one after the other twice become a pair of yours (up to 2,048, kept
  in `writing-memory.txt` under `[pairs]`), so your colloquial phrases help
  as much as written Persian: after `من مثلا` twice, `من مثلل` becomes
  `من مثلا`.
- Measured on 40,000 typos in sentences of Wikipedia articles held out of
  the counts (Balanced): 68 % fixed word by word, 79 % with the word before,
  84 % with both neighbours; wrong repairs 4.5 % → 4.0 %; correct words
  changed: 6 to 8 of 30,000 in every mode. `tests/spell_real_tests.c` checks
  a fixed part of this set at every build.
- Persian only for the corpus pairs (English has no pair table yet); the
  user's own pairs work for both languages.
- A typo never becomes one of your phrases (the repaired phrase does), so a
  repair does not weaken with repetition; a full phrase memory still learns
  new phrases.
- The word history of a long sentence drops its oldest words instead of all
  of them, so the layout repair of earlier words and the context keep
  working past the 31st word.
- One Backspace after a fix also takes back the phrases learned with it;
  phrases are learned only where the fix itself is allowed (not in code
  editors below Aggressive); a restart never makes the strongest saved
  phrase the first one to go.

### Data

- `resources/fa-pairs.bin` (4 MB) is built by `tools/count_word_pairs.py`
  and `tools/generate_pair_table.py` from the Persian Wikipedia dump of
  2018-10-01 (CC BY-SA 3.0; `third-party/fa-pairs-NOTICE.txt`).

## [4.1.0] - 2026-10-10

Spelling correction rebuilt and measured: more typos fixed, fewer wrong
guesses, valid and colloquial words left alone, and a clear way to keep a
spelling of your own. See [Spelling](docs/SPELLING.md).

### Spelling

- **Valid words are no longer "corrected".** The Hunspell dictionaries keep
  inflections as rules; every form they allow is now known (121,202 English,
  1,247,798 Persian forms: `hordes`, `certifies`, `مخالفم`, `اسیران`). The
  frequency table no longer treats colloquial Persian endings as typos:
  `نمیدونه`, `خونت`, `قدیما`, `شدین`, `نیار`, `پیشش` stay as written (4.0 could
  change some of them into a word of another meaning, `نمیدونه` → `نمیدونم`).
  Only a spelling-type neighbour (a letter of the same sound or shape, a
  missing madda, a vowel letter dropped inside the word) marks a corpus word
  as a misspelling (`برگذار`, `تلوزیون`, `خوشکل`).
- **Two slips in one word** are repaired at Balanced and Aggressive:
  `یغتی` → `یعنی`.
- **A rare word one key from a very frequent one** is repaired:
  `خرفه` → `حرفه`, `هشتیم` → `هستیم`, `خروشید` → `خورشید`. A word in the
  frequency table, a vocabulary-pack term and a word you kept are never
  touched this way.
- An extra neighbouring key before the first or after the last letter is
  removed (`طرفل` → `طرف`); `ک`/`گ` count as a spelling confusion
  (`خوشکل` → `خوشگل`); a missing vowel letter is likelier than another.
- The half-space helper no longer splits a dictionary form at a possessive
  ending (`کتابهایشان` is not `کتابهای‌شان`).
- Measured on 4,000 generated typos per language that the tuning never saw
  (Balanced): Persian 64 % fixed (4.0: 54 %), 5.3 % wrong (6.5 %), valid
  corpus words changed 0.4 % (2.9 %); English 82 % fixed (61 %), 2.9 % wrong
  (3.9 %). `tests/spell_real_tests.c` checks these limits at every build.
  The slowest word takes about 3 ms (the hook's budget is 150 ms).

### Keeping your own spelling

- **One Backspace right after a fix, then keep typing**: the word is saved as
  yours (**Remember undone words**, now on by default for new settings). If
  you keep deleting instead, nothing is saved.
- **Writing memory → Open my kept words…** in the tray menu opens the list;
  delete a line to make that word correctable again.
- With the writing memory on, repairing a word by hand makes the memory
  forget that typo as one of your words; a word seen three to seven times no
  longer blocks a confident fix.

### Build

- `tools/generate_form_blooms.py` builds the word-form Blooms
  (`resources/en-forms.bloom`, `fa-forms.bloom`, committed);
  `tools/make_spell_eval.py` builds the fixed evaluation set.

## [4.0.1] - 2026-10-02

### Changed

- The **Language packs…** button is gone from the **Correction** page: the
  14 packs Setup installs need no action, and the button opened an empty
  folder that only matters to someone who builds a pack of their own. Such
  packs still work: copy them into `%LOCALAPPDATA%\KeySwitchFix\languages`
  (see [Language packs](docs/LANGUAGE_PACKS.md)).

## [4.0.0] - 2026-10-02

Any two languages, and a full independent review of the whole program.

### Language pairs

- Choose the two languages you switch between on the **Correction** page
  (**Languages**): English and Persian are built in; Arabic, Bulgarian,
  Dutch, French, German, Greek, Hebrew, Italian, Polish, Portuguese,
  Russian, Spanish, Turkish and Ukrainian come as language packs that Setup
  installs (`languages\*.kslang`). Choosing the language of the other list
  swaps the two. The pair applies at once, and the status card names a
  keyboard Windows lacks.
- Everything that repairs layout works for every pair: live and end-of-word
  repair, sentence repair, the layout switch, typing the keys for an
  application that switches late, Undo with Backspace, snippets, the writing
  memory (repairs and known words per alphabet). Spelling correction, the IT
  vocabulary and the typing helpers stay with English and Persian; with a
  pair that lacks them their settings are greyed out.
- **Language packs…** opens `%LOCALAPPDATA%\KeySwitchFix\languages`; a pack
  copied there appears the next time a list is opened.
  `tools/build_language_pack.py` builds
  packs from wordfreq or from any word list (see
  [Language packs](docs/LANGUAGE_PACKS.md)). A missing or damaged pack is
  replaced by English or Persian with a message, and the choice is kept.
- **Writing language** names the languages of the pair (*Prefer German for
  collisions*); swapping the two languages keeps the preferred one.
  Settings: `[Languages] First=en, Second=fa`. A list changed with the arrow
  keys applies when it closes or loses the focus.
- Pairs whose keyboards differ more than English and Persian: a full stop
  that is a letter in the other language (Russian `ю`) no longer turns
  `it.` into a Russian word; a key that types two characters (Arabic
  lam-alef) or a dead key makes the word it is in untouched instead of
  splitting it (and an application that has not switched yet still gets
  that key in the right layout); digits are never part of words (French
  AZERTY).
- With English and Persian (either order) behaviour is unchanged: checked
  over 6.6 million engine decisions and 3,000 random mixed sentences typed
  through the hook of 3.2.1 and 4.0.0 (a one-off comparison; the kept
  scenarios are in `tests/app_sim.c`). Two deliberate differences: a
  Cyrillic or Greek keyboard filed under English is no longer taken for an
  English one, and the word after a dead key is left alone.
- The word after a dead key (`^` `´` on German and French keyboards, `'` on
  US-International) is left alone: the hook cannot see the composed letter.
- Language packs are checked like any untrusted file: a damaged or hostile
  pack is refused whole (bounds, sizes, a Bloom filter too small to read),
  a pack must be named `<code>.kslang`, and a folder is not scanned past 256
  files. Every pack a build produces is loaded with the program's own parser
  before it ships.

### Fixed (independent review)

- Hook and timing: the clipboard clean-up checks the target again right
  before Ctrl+C and Ctrl+V and refuses to run on a partial clipboard
  snapshot; the layout request never waits past the hook's time budget;
  modifier keys and the key counter are tracked the same way while an
  operation runs; focus changes and clicks during an operation are applied
  when it ends; the accessibility (password-field) query is limited to 200 ms
  and retried once, and a field that becomes a password field is noticed.
- Privacy: text typed in terminals and in protected fields is never shown on
  the dashboard or counted by name, and Enter is never replayed in a
  terminal; a password field that cannot be asked is treated as one; the
  clean-up's clipboard data is hidden from clipboard history; the
  injected-input marker is chosen at random at start-up; DLLs load from
  System32 only; Notepad and `ping` are started from System32; more password
  managers are excluded by default.
- Files: settings report a failed save instead of "Setting saved."; the
  status line says when settings cannot be saved; a start-up warning is no
  longer overwritten by "Ready"; a copy run from Downloads no longer takes
  over the Run entry of the installed copy; files saved as ANSI or UTF-16 BE
  are read correctly; a writing-memory file that cannot be read is never
  overwritten, a failed save is retried with back-off and reported once, and
  "Forget everything" checks that the file is really gone; the personal
  dictionary never glues a new word to the last line; a too-long excluded
  list is cut at a whole name with a warning; the snippets migration keeps
  working when the file cannot be rewritten.
- Setup and uninstall: an upgrade writes the new files next to the old ones
  and swaps them only when all are written, rolling back otherwise and
  restarting the copy it closed; problems with settings, startup, shortcuts,
  the Installed-apps entry or language packs are listed on the finish page;
  paths are length-checked; the app gets five seconds to save before it is
  stopped; `/purge` also removes backups and the temporary-folder fallback;
  the deferred clean-up command stays under the RunOnce length limit.
- Second review round: an Excel double-click that arrives while the program
  is busy is still seen (a correction there no longer deletes the character
  after the caret); a field whose state changes while a word is typed is
  re-checked for a password after the word, not in the middle of it;
  holding Ctrl+Win+X no longer cancels the clean-up; exiting between the
  clean-up's copy and paste restores your clipboard; a locked
  writing-memory file is no longer reloaded every two seconds, and a retry
  that fails again keeps what the session learned; a failed
  Start-with-Windows entry is reported as such; the clean-up hotkey's Persian
  parts and the digit setting follow the language pair; uninstalling with
  your data removed also removes the language packs you added (the question
  says so).
- Dashboard: owner-drawn buttons no longer act twice on a double-click; an
  unsaved edit of the excluded-apps box is kept when an app is excluded from
  the tray; the "Forget everything" box cannot be opened twice and comes to
  the front when the dashboard is hidden; open-file actions report failures.
- Build: the release runs every test under AddressSanitizer and UBSan
  (`build-native.sh`); CI fails when `src/domain_words.inc` is out of date
  and keeps no credentials; the release zip carries `README_FA.md` and the
  language packs, `SHA256SUMS.txt` covers the packs, and the zip gets a
  `.sha256` file next to it; the metadata and PE checks no longer rely on
  `assert`; changelog links fixed; the license notices cover the packs.

### Tests

- `tests/app_sim.c`: the real keyboard hook (`src/app.c`) runs on Linux
  against `tests/win32sim`, with simulated US, Persian, Russian, German,
  French (AZERTY) and Arabic keyboards, applications that switch layouts
  late or never, and language packs: English/Persian in both orders,
  English/Russian, German/English, English/Arabic, English/French, missing
  and renamed packs, packs added while running, dead keys, and the
  dashboard's two language lists (mouse and keyboard, swaps).
- `tests/pack_check.c`: every pack a build makes is loaded with the app's
  parser.
- `tests/installer_sim.c`: Setup's language-pack step in an in-memory folder
  (unsafe names, damaged bundles, upgrades, write failures, uninstall).
- `tests/language_pack_tests.c`: pack parsing under truncation and
  corruption, and Russian/German decisions; `tests/verify_language_rules.py`:
  the pack builder and the app normalise every character alike.

## [3.2.1] - 2026-09-28

Fixes from an outside code review.

### Fixed

- Long paths: the data folder, the temporary file of every save and the
  installed-copy check no longer overflow or truncate on a very long
  `%LOCALAPPDATA%` (long user name, redirected profile). When the path is
  too long the temp folder is used, and nothing is ever written to the
  current directory. A program path too long for the Run entry is reported
  instead of registering a broken one.
- The personal dictionary is rewritten atomically; failed writes are
  reported and no longer counted.
- Hook watchdog: keyboard and mouse activity are tracked separately, so
  mouse use no longer hides a dead keyboard hook, and a reinstall that did
  not help is retried every five minutes instead of never. Only a real
  detachment (`ERROR_INVALID_HOOK_HANDLE`) is reported as one. The time a
  key may take follows a lowered `LowLevelHooksTimeout`.
- A snippets file that is briefly locked (editor saving, virus scan) no
  longer switches snippets off until the next edit.
- Ctrl+Win+X: text copied by another program in the meantime is never
  cleaned and pasted; a window running as administrator is reported at once.
- The focused-control cache is reset when focus moves inside a window.
- Writing memory: a failed save is retried at the next tick; "Forget
  everything" also resets the file bookkeeping.
- Excluded apps: toggling from the tray can no longer drop other entries.
- Tray: the shared icon is never destroyed, balloons no longer change the
  tray record, and the tooltip is only updated when the state changes.
- Grey icon, painting and COM start-up handle failures; COM is released at
  exit.
- A second copy started while the first is still starting now shows it;
  `--show` and the uninstaller switches are matched as whole arguments.
- The Undo hotkey stops waiting after about two seconds.

## [3.2.0] - 2026-09-28

A reliability and design release, the result of three rounds of strict review.

### Dashboard and tray

- New dashboard: a status card that says what is wrong and what to do, four
  pages (Correction, Typing, Memory & words, Statistics) and a footer that is
  always on screen. Settings apply the moment they change; there is no Save
  button.
- Per-monitor DPI (manifest, PerMonitorV2): the window is rebuilt when it
  moves to a monitor with another scale and shrinks to fit small screens, so
  no control can end up off screen. Frame sizes use the monitor's DPI.
- Full keyboard use: Tab order, Alt+letter on every setting, Enter and Space
  on buttons, Left/Right and Ctrl+Tab between pages, Esc hides; the focused
  control is kept when you switch away and back.
- High-contrast themes use the system colours.
- The tray icon turns grey while paused; the menu opens at the keyboard
  anchor; only the Ctrl+Win+K hotkey shows a notification. Explorer restarts
  and taskbar DPI changes reload the icon. Opening a second copy shows the
  running one.
- Visual styles (comctl32 v6) through an embedded manifest in all three
  executables; `tests/verify_pe.py` checks it.

### Correction engine

- Password fields in browsers, Electron and WPF are detected through
  accessibility (MSAA protected state); a field counts as protected until the
  check answers. Superclassed edit controls (WinForms, Delphi, VB6) are
  checked too. Typing helpers and the writing memory follow focus changes
  inside one browser window at once (they used a 3-second cache).
- Corrections never run in remote-desktop and VM windows, and sentence
  rewrites are off in Word, Outlook, OneNote and PowerPoint (their own
  autocorrect edits the text).
- Undo only in the same field, within 5 seconds for Backspace (15 for
  Ctrl+Win+Backspace), and never across Enter or Tab.
- Every engine operation (hook, pause timer, Undo, clean-up, focus query) is
  guarded against keys that arrive meanwhile; the word such a key belongs to
  is left alone. A correction is skipped if Windows already passed the key on
  because the system was busy.
- Stuck modifier keys are re-synchronised on every key; swallowed keys always
  get their key-up; dead keys are left alone.
- Excel: the AutoComplete Delete is sent only in a freshly entered cell, never
  while editing existing text (F2 or double-click).
- Ctrl+Win+X is cancelled if you switch windows, fields or type before it
  pastes, and its temporary clipboard text stays out of Win+V history.
- Snippets also expand at a capitalised sentence start; very long snippets
  can always be undone.

### Language

- Abbreviations are no longer rewritten inside an English sentence (`src`,
  `mv`, `cfg`, `pg`); three-key words whose other reading is rare wait for the
  end of the word. Shell and admin commands (`mkdir`, `lsof`, `chkdsk`,
  `robocopy`, …) joined the IT vocabulary.
- IT-pack and memory words that are also dictionary words (`int`, `svn`) are
  protected in collisions.
- Words at a pause: two-key words and words that are the start of a longer
  word are only repaired at the end of the word.
- Writing memory: when the table is full, words used since the previous
  clean-up lose a quarter of their count (a known word stays known) and words
  not used since lose more, so they fade; files are written atomically.
- Short English words and IT terms typed on the Persian layout inside
  Persian text are repaired (`یدس` → `dns`); a frequent word is not turned
  into a rare word of the other language by context alone (`آخر` stays).
- Clean-up keeps IP addresses, version numbers and Windows paths ASCII inside
  Persian text; dates such as `1403/05/12` get Persian digits.

### Snippets

- `\n` and `\t` are no longer escapes: backslashes are typed as they are, so
  Windows paths work. Use `{n}` for Enter and `{t}` for Tab, `{{` `}}` for
  braces. A `snippets.txt` from 3.0/3.1 is converted automatically the first
  time it is loaded. A snippet with a thousands separator (`1,000`) keeps it.

### Installer

- The uninstaller asks whether to remove your data with No as the default,
  and removes all of it (settings, personal dictionary, snippets, writing
  memory, statistics) when asked. A silent uninstall keeps the data; `/purge`
  removes it. Files in use are removed at the next sign-in (a reinstall
  before then cancels that). Switches are not case-sensitive.
- An upgrade or reinstall keeps your "Start with Windows" choice and
  restarts the app if it was running. A copy run outside the install folder no longer adds
  itself to startup.

### Build and tests

- `tests/corpus_tests.c`: false-positive and recall thresholds on word lists
  (English, Persian, punctuated, tech, abbreviations); CI runs the language
  tests under AddressSanitizer and UBSan.

## [3.1.0] - 2026-09-26

### Added

- **Writing memory** (opt-in, *Learn my writing*): learns the repairs you make
  by hand — retyping the end of a word, deleting and retyping it, or
  Backspace back into it after the Space — and applies a repair once it has
  been seen twice (three times, and only while repaired more often than left
  alone, when the typo is itself a real word). Backspace undoes and unlearns.
  It also counts the words you finish with Space: a word typed three times
  is known (never corrected, repaired to, recognised by layout repair), and
  dictionary words you use often rank higher in spelling suggestions. Stored
  only on this PC in `writing-memory.txt` (words typed at least twice, 4,096
  words and 512 repairs at most); editable in Notepad, with *Forget
  everything learned* in the tray. Never learns in identifiable password
  fields, excluded apps, developer tools, terminals, remote sessions, or at
  Enter/Tab boundaries. See `docs/WRITING_MEMORY.md`.
- **IT & computing vocabulary pack** (on by default): ~1,100 English and ~320
  Persian terms (`kubernetes`, `tablespace`, `rman`, `failover`, `کانفیگ`,
  `دیتابیس`, …) count as real words for spelling and layout repair, and
  their typos are repaired to them. Lists in `tools/domains/`, compiled by
  `tools/generate_domain_words.py`.
- `src/memory.c`, `src/domain.c`, `tests/memory_tests.c`; core and spelling
  accept extra word sources (`KS_EXTRA_WORDS`, `rank_adjust`).

### Changed

- Dashboard: a seventh settings row, *Memory & vocabulary*; rows are 36
  pixels apart (client area 762 pixels tall). The statistics line shows the
  memory's size when learning is on.
- The Persian half-space restoration consults only the corpus table, so
  joined forms in a pack or in the memory never block it.

## [3.0.1] - 2026-09-13

### Changed

- Repository links in the README, Persian README, support page and changelog
  point at the project's current GitHub home; release re-issued under a new
  tag because v3.0.0 had already been published from an earlier commit.

## [3.0.0] - 2026-09-12

### Added

- Typing helpers, each with its own switch on the dashboard and the tray's
  **Typing helpers** menu; none of them act in code editors, terminals,
  remote-desktop clients, password fields, or excluded apps
  (`docs/TYPING_HELPERS.md`):
  - **Digits** follow the language: `۱۲۳` on the Persian layout, `123` on the
    English layout (or always one form, or off). The numeric keypad is left
    alone.
  - **Persian punctuation**: `? , ;` after a Persian word become `؟ ، ؛`, and
    the reverse after an English word. A manual layout switch clears the
    context so a deliberate `؟` is never overruled.
  - **Persian letters**: the legacy layout's Arabic `ي` and `ك` are typed as
    Persian `ی` and `ک`.
  - **Capitalise English sentences**: the first letter after `.` `!` `?` and
    the lone `i` become capitals, with an abbreviation list (`dr.`, `e.g.`,
    `etc.`, file extensions, months), number and code guards; a capitalised
    word is still spell-checked, so `teh` at a sentence start becomes `The`.
  - **Snippets**: `shortcut = text` lines in `snippets.txt` (UTF-8/UTF-16,
    up to 256 entries, reloaded within two seconds of saving) expand at
    Space/Enter/Tab with Undo on Backspace, and support date/time macros
    including the Jalali calendar: `{jdate}`, `{jdate:en}`, `{jdate:long}`,
    `{jweekday}`, `{date}`, `{date:long}`, `{weekday}`, `{time}`,
    `{time:fa}`, and `\n`/`{t}` for Enter/Tab. **Edit snippets…** creates a
    commented template and opens it.
  - **Clean up selected text** with `Ctrl + Win + X` in any application:
    Arabic letters and digits to Persian, digits per the setting, Persian
    punctuation in Persian text, per word so URLs and e-mail addresses keep
    their digits; the previous clipboard content (all text-like formats) is
    restored afterwards unless something newer was copied.
  - **Statistics** on the dashboard: layout and spelling fixes today, fixes
    all time, keys today, active days, estimated time saved and the
    most-corrected words (memory only). Counters persist in `stats.ini`
    every ten minutes, at exit and at Windows shutdown.
- `src/typing.c` (platform-free, 60+ native checks including a full
  1900–2200 Jalali round trip) and `tests/typing_tests.c`.
- Remote-desktop and virtual-machine clients (`mstsc`, `msrdc`, `vmconnect`,
  VirtualBox, VMware, Citrix, AnyDesk, TeamViewer, RustDesk, Parsec) and
  terminal emulators (`putty`, `kitty`, MobaXterm, SecureCRT) join the list
  of applications where spelling and the helpers stay out of the way.

### Changed

- Dashboard redesigned on a 840×748 grid: a 100-pixel header that keeps the
  name, tagline, status pill and version line inside the gradient; six
  settings rows in three columns; four statistic tiles and a statistics
  line; footer buttons. If the screen's work area is smaller than the scaled
  window (small laptops, high scaling), the whole dashboard scales down so
  the footer is always visible.
- Version 3.0.0; the title bar and header show it.

### Fixed

- `standard` typed on the Persian layout became `staدیشقی` (the first three
  keys were repaired, the rest kept rendering Persian), and the same happened
  to every English word typed on the wrong layout in applications that
  honour the layout switch late or not at all. Root causes: the layout was
  read from, and the switch requested of, the *foreground* window's thread —
  for Store/UWP applications (the Windows 11 Notepad, Settings, Mail,
  WhatsApp, Telegram from the Store, …) that is ApplicationFrameHost.exe, not
  the application, so the switch changed a layout nobody was typing with while
  the hook believed it had succeeded; and a live correction discarded the
  corrected keys, so the remainder of the word was judged on its own.
- The real input thread is now resolved through the focused window or the
  UWP `Windows.UI.Core.CoreWindow`; the switch is verified on that thread and
  re-posted to the other windows of the thread when the focused one swallows
  it; a blocked replacement no longer leaves a pending request behind.
- While a requested switch is pending and keys still arrive in the old layout,
  the hook types the characters of the requested layout itself (letters,
  digits, punctuation, Shift+Space ZWNJ), so the wrong alphabet never reaches
  the screen even if the application never switches; password fields are left
  untouched; a manual switch, click, navigation key, or whole-word deletion
  ends this immediately. The activity line and the diagnostics line name an
  application that did not switch.
- A live correction's word is resumed when the user keeps typing it, so the
  whole word is evaluated (and the spelling model never sees the tail alone).
- Exclusions and the developer-tool list match both the host process and the
  focused control's process (UWP frame, embedded web view); the tray's
  "Exclude this app" names the application rather than the frame host.
- Key-ups of swallowed keys are tracked per key, so fast overlapping typing
  no longer leaks a key-up without its key-down to the application.
- The synchronous wait for the layout switch inside the low-level hook is
  limited to one 50 ms attempt (previously up to 100 ms), staying well inside
  the hook time budget Windows enforces before detaching a hook.
- Shift is read from the physical key state for each key, so a Shift
  transition the hook missed cannot mis-case a translated character.

- The tracked Ctrl/Alt/Win state is cross-checked with the physical key
  state, so a modifier transition the hook missed cannot turn `Ctrl+S` into a
  typed letter.

## [2.9.0] - 2026-09-05

### Added

- Offline spelling correction for Persian and English (`src/spell.c`). At a
  word boundary, a word that is unknown in both layouts is scored against
  every candidate within edit distance one using a noisy-channel model:
  `10 × zipf(candidate)` plus an error model that rewards adjacent-letter
  transpositions, neighbouring keys on the physical keyboard, doubled or
  dropped letters, and Persian homophone confusions (ح/ه، ت/ط، س/ص/ث،
  ز/ذ/ض/ظ، ق/غ، ا/آ/ع). `نسحه` → `نسخه`, `teh` → `the`, `wrold` → `world`.
- Compact `KSRT` frequency-rank tables (256 KB per language, up to 32,768
  words) generated from wordfreq 3.1.1 by `tools/generate_rank_tables.py`;
  casual vocabulary (`thx`, `lol`, `میخوام`) is included so it is recognised,
  not rewritten. Evaluation takes tens of microseconds inside the hook.
- **Spelling** setting (Off / Conservative / Balanced / Aggressive) on the
  dashboard and a **Fix spelling mistakes** toggle on the tray menu. Default:
  Balanced.
- One plain Backspace undoes a spelling fix exactly like a layout fix, and
  teaches a 64-entry in-memory ignore list so the spelling is left alone for
  the rest of the session. Nothing is written to disk.
- `tests/spell_tests.c` with fixture rank tables built by the same generator,
  proving Python/C parity of the table format and covering the decision
  rules (ambiguity, names, acronyms, casual words, ZWNJ, digits, levels).
- Half-space and missing-space repairs: `میپرسیدند` → `می‌پرسیدند` (verb-shaped
  stems only; suffix joins such as `کتاب‌ها` are Aggressive-only), `inthe` →
  `in the`, `alot` → `a lot`, `درخانه` → `در خانه`.
- Learned vocabulary: a word unknown in both layouts that is typed twice in a
  session becomes the user's word and is never corrected afterwards (in
  memory only). Undoing a spelling fix trusts the word immediately.
- Opt-in personal dictionary (**Remember undone words**): undone spellings
  are saved to `personal-dictionary.txt` and trusted across restarts.
- Frequency tables now hold up to 65,536 words per language (512 KB each).
- A redesigned dashboard: header with a live Active/Paused pill, a 200 px
  label column (no more clipped captions such as "Writing langua"), three
  statistics tiles (keys, layout fixes, spelling fixes), DPI-scaled.
- `docs/SPELLING.md` describing the model, thresholds, and limits, and
  `docs/STRICT_REVIEW_2.9.0.md` with the three critic rounds and scores.

### Fixed

- A word split across two layouts (`standard` rendered as `staدیشقی` because
  the target application applied the requested layout switch a few keys late)
  was abandoned at the switch and left as garbage. Each key now remembers the
  layout that rendered it; when the switch is the one KeySwitchFix asked for,
  the word is kept and repaired to the reading that is a real word
  (`standard`, or `سلام` for `sgام`) live, after the adaptive pause, or at
  Space. The layout switch is also requested before the replacement text is
  injected, so it is queued ahead of the next keystrokes.

### Changed

- Capitalised English words are never spell-corrected (names, acronyms, code).
- Dropping a word's final letter is offered only in Aggressive mode, so a
  plural or inflection missing from the lexicon is never stripped to its stem.
- Spelling correction is skipped below Aggressive in common code editors and
  terminals (identifiers such as `bool` sit one edit from `book`); layout
  repair still runs there.
- The hamza forms `ئ ؤ أ إ ء` are part of the Persian alphabet, key map, and
  confusion sets (`مسول` → `مسئول`).
- The rank tables are a build product: `build-native.sh` generates them when
  absent (requires `pip install wordfreq==3.1.1`), and the CI/release
  workflows install wordfreq. A build without them still works; the dashboard
  reports spelling as unavailable.
- Diagnostics count layout fixes and spelling fixes separately.
- `build-windows.ps1`: a native Windows build script (Python + Zig) that runs
  the same tests and verification as `build-native.sh`.

## [2.8.0] - 2026-09-04

### Added

- A keyboard-hook watchdog. Windows silently detaches a low-level hook whose
  callback ever exceeds its timeout budget; the application now compares
  `GetLastInputInfo` with the last event the hooks delivered and re-arms them,
  instead of reporting `Running` forever while nothing is corrected.
- Zero-width non-joiner support: Shift+Space is treated as a Persian word
  boundary, the exact ZWNJ is replayed after a correction, and phrase repair
  reproduces it. `ld` + Shift+Space + `o,hil` now becomes `می‌خواهم`.
- The ZWNJ halves `می`, `ها`, `تر`, `ام`, and `ات` as recognized short
  Persian words.
- **Exclude _app_.exe** / **Resume correction in _app_.exe** on the tray menu
  for the application you last typed in.
- `Ctrl + Win + K` pauses and resumes correction without opening the tray.
- The dashboard scales with the system DPI setting instead of rendering at
  96 DPI on high-resolution laptops.
- A diagnostics warning when the Persian or English keyboard layout is not
  installed in Windows.
- Regression coverage for English two-key tokens, ZWNJ halves, and the
  Arabic-yeh/kaf normalization; `verify_metadata.py` now asserts that the
  short-word lists in `core.c` and `generate_blooms.py` are identical.

### Changed

- The 500 ms diagnostics refresh runs only while the dashboard is visible,
  and labels are rewritten only when their text changes (no flicker).
- The tray menu posts `WM_NULL` after `TrackPopupMenu`, so it dismisses when
  the user clicks elsewhere.

### Fixed

- `id`, `ms`, and `pr` typed in English were rewritten to `هی`, `پس`, and
  `حق` after a pause or Space, because the English short-word list did not
  contain them and the Persian side therefore counted as one-sided evidence.
  They are now genuine collisions that require sentence context or an explicit
  preference. The trade-off: an isolated `ms` intended as `پس` at the very
  start of a sentence now waits for the next word (phrase repair) or Persian
  document context instead of being corrected on its own.
- Persian text typed on a layout that emits Arabic `ي`/`ك` (U+064A/U+0643)
  looked unknown to the normalized dictionaries, which allowed accidental
  English matches to rewrite correct Persian words. Runtime tokens are now
  canonicalized to `ی`/`ک`.
- Persian words typed with a tanwin or tashdid (`حتماً`, `مدرّس`) were unknown
  to the diacritic-free dictionaries; lookups now strip the marks first, so
  correctly typed words stay protected.
- A ZWNJ produced by a letter key (Shift+B on the legacy Persian layout) is
  treated as the same word boundary as Shift+Space.
- `find_layout` called `LoadKeyboardLayout` on every keystroke whenever one
  language was missing, silently adding a keyboard to the user's language bar.
  The static fallback table is used instead and the diagnostics explain what
  is missing.
- The uninstaller's self-delete helper launched a bare `cmd.exe`, which
  Windows resolves through the current directory first; it now uses the full
  `System32` path.

## [2.7.0] - 2026-07-27

### Added

- Continuous current-sentence monitoring for up to 32 words or 512 characters.
- A pending-word state that preserves live/idle corrections until the following
  Space commits them to sentence history.
- Regression coverage proving Space is a boundary, alternate Windows Persian
  letter keys remain valid, and sentence evaluation is not capped at four words.
- A three-cycle strict implementation review focused on the real keyboard Hook.

### Changed

- Sequence review now retains the beginning of the current sentence and
  continues after a retrospective correction instead of clearing all context.
- Runtime layout translation is gated by an explicit word-key allowlist rather
  than accepting every printable `ToUnicodeEx` result.
- Diagnostics show bounded previews instead of formatting an entire long
  corrected sentence.

### Fixed

- Space was incorrectly accepted as a word token by runtime `ToUnicodeEx`
  translation, preventing the word/sentence boundary evaluator from running.
- Live-corrected words were lost before their following Space and therefore
  never contributed to sentence analysis.
- The first words of a sentence were discarded after a phrase correction.
- The Space fix preserves the alternate `پ/ئ` physical key used by Windows
  **Persian** and **Persian (Standard)** layouts.

## [2.6.0] - 2026-07-27

### Added

- A bounded two-to-four-word sequence evaluator that can use a later word to
  revise an earlier ambiguous wrong-layout word.
- Retrospective phrase repair, including `nv clhkd ;i` → `در زمانی که`.
- Immediate one-key Undo: pressing plain **Backspace** within 15 seconds of an
  automatic correction restores the exact original word or phrase.
- Sequence regressions for coherent Persian and English phrases and a negative
  mixed-language case.

### Changed

- Frequent-word evidence now participates directly in genuine bilingual
  collisions, fixing Persian-layout `اخص` → English `how`.
- Common one-character words (`a`, `I`, and `و`) are recognized by the sequence
  evaluator.
- Phrase history is discarded after caret movement, mouse clicks, unsupported
  punctuation, layout switching, or a foreground-window change.
- The original `Ctrl + Win + Backspace` Undo remains available as a fallback.

### Fixed

- Restored boundary and adaptive-pause recognition for `jh` → `تا`.
- Corrected the stale `2.1` version text on the Setup completion screen.

## [2.5.0] - 2026-07-27

### Added

- A 20,000-word common and 2,000-word frequent layer for each language,
  derived reproducibly from wordfreq 3.1.1.
- Normalized collision priors for the beginning of a sentence.
- Weighted per-window document language that survives sentence boundaries.
- Runtime physical-key translation for both Windows Persian layouts.
- Five-round strict review and adversarial common-word regression matrix.

### Changed

- One-sided dictionary matches now override language preference, fixing
  Persian-layout `اثممخ` → English `hello`.
- Only genuine two-language collisions consult context or tray preference.
- Mid-sentence decisions prioritize the surrounding document language; the
  beginning of a sentence can additionally use a cross-language frequency prior.
- Two-key collisions such as `of`/`خب` require context or explicit preference
  instead of an unsafe corpus-only guess.
- Common-prefix idle guards protect incomplete words such as `بهسا...`.
- Period participates in boundary correction, and Undo feeds the restored
  source language back into the context model.

### Fixed

- `پیدا` and other layout-dependent words now work with both **Persian** and
  **Persian (Standard)** keyboard layouts supplied by Windows.
- A near-threshold sentence-start collision now arms the adaptive timer instead
  of being abandoned before the idle evidence can be evaluated.

## [2.4.0] - 2026-07-27

### Added

- A filtered 4,897-word spoken-English frequency supplement.
- A filtered 616-word common-Persian supplement.
- Regression coverage for `مثل`/`leg`, `really`, and `مرسی`.
- A **Writing language** submenu on the tray icon.

### Changed

- Persian/English collision preference is now labeled for its real purpose,
  instead of appearing to affect only short words.
- Auto sentence intent lasts 90 seconds and survives caret clicks in the same
  window; navigation and manual layout switching still clear it.
- Explicit **Prefer Persian** resolves the valid `leg`/`مثل` collision on the
  third key, while Auto and Prefer English preserve genuine English `leg`.
- Release packages now include the complete notices for every embedded word source.

## [2.3.1] - 2026-07-27

### Fixed

- Recognize common unshifted initial alef-madda spellings such as `ایا`
  through canonical `آیا` dictionary lookup without rewriting the user's spelling.
- Keep correctly typed Persian `ایا` from being misclassified as English.

### Added

- A controlled expansion of common exact two-key Persian words.
- Regression coverage for `ایا`, `اقا`, and `اب`.

## [2.3.0] - 2026-07-27

### Added

- Confidence scoring that combines dictionary membership, word length, prefix
  safety, typing phase, and recent sentence language.
- Exact common two-key Persian and English word recognition.
- Per-window language context that follows recent confirmed words and corrections.
- Auto, Prefer Persian, and Prefer English modes for ambiguous short words.
- Regression coverage for `کمک`, `کن`, `بین`, `تا`, `خب`, and `پیدا`.

### Changed

- Balanced mode now recognizes high-confidence three-key words immediately.
- Two-key words resolve after an adaptive pause without requiring Space.
- Genuine ambiguous words such as English `of` remain unchanged in Auto mode
  unless Persian sentence context supplies enough evidence.

## [2.2.0] - 2026-07-24

### Added

- Immediate correction for unambiguous wrong-layout words without waiting for Space.
- Offline proper-prefix guards for both English and Persian.
- Adaptive pause timing based on the user's measured typing cadence.
- Reproducible prefix-resource generation and expanded regression coverage.

### Changed

- Ambiguous matches wait only while typing is continuing, then resolve after an adaptive pause or a word boundary.
- Duplicate release attempts are now idempotent when the tag and source tree already match.

## [2.1.1] - 2026-07-22

### Fixed

- Restored the standard Windows tooltip for the version 4 tray icon.
- Delayed automatic correction until Space, Enter, or Tab so valid Persian and English words are not changed while they are still being typed.
- Made release packaging independent of executable permission bits on shell scripts.

## [2.1.0] - 2026-07-20

### Added

- Desktop and Start Menu shortcuts created by Setup and removed by Uninstall.
- Automatic tray-icon recovery after Windows Explorer restarts.
- Persian-language project overview.
- Automated source validation, binary validation, CI builds, and release packaging.

### Changed

- Simplified the dashboard and tray menu by removing the user-facing self-test.
- Kept dictionary integrity validation automatic during startup.
- Preserved the native executable at approximately 1.1 MB.

## [2.0.2] - 2026-07-20

### Fixed

- Setup now shows an Installation Complete page and launches the app only after **Finish** is selected.

## [2.0.1] - 2026-07-20

### Fixed

- New installations start with automatic correction enabled.
- The main toggle uses action-oriented **Enable** and **Pause** labels.
- Modifier state is tracked directly from hook events.

## [2.0.0] - 2026-07-19

### Added

- Native x64 Win32 application, per-user Setup, standalone Uninstaller, tray UI, diagnostics, and offline Bloom dictionaries.
- Physical scan-code detection for Persian and English layout mismatches.

[4.0.0]: https://github.com/samaliyan/KeySwitchFix/compare/v3.2.1...v4.0.0
[3.2.1]: https://github.com/samaliyan/KeySwitchFix/compare/v3.2.0...v3.2.1
[3.2.0]: https://github.com/samaliyan/KeySwitchFix/compare/v3.1.0...v3.2.0
[3.1.0]: https://github.com/samaliyan/KeySwitchFix/compare/v3.0.1...v3.1.0
[3.0.1]: https://github.com/samaliyan/KeySwitchFix/compare/v3.0.0...v3.0.1
[3.0.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.9.0...v3.0.0
[2.9.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.8.0...v2.9.0
[2.8.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.7.0...v2.8.0
[2.7.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.6.0...v2.7.0
[2.6.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.5.0...v2.6.0
[2.5.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.4.0...v2.5.0
[2.4.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.3.1...v2.4.0
[2.3.1]: https://github.com/samaliyan/KeySwitchFix/compare/v2.3.0...v2.3.1
[2.3.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.2.0...v2.3.0
[2.2.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.1.1...v2.2.0
[2.1.1]: https://github.com/samaliyan/KeySwitchFix/compare/v2.1.0...v2.1.1
[2.1.0]: https://github.com/samaliyan/KeySwitchFix/compare/v2.0.2...v2.1.0
[2.0.2]: https://github.com/samaliyan/KeySwitchFix/compare/v2.0.1...v2.0.2
[2.0.1]: https://github.com/samaliyan/KeySwitchFix/compare/v2.0.0...v2.0.1
[2.0.0]: https://github.com/samaliyan/KeySwitchFix/releases/tag/v2.0.0
