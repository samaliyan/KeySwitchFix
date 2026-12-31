KeySwitchFix for Windows detects typing in the wrong keyboard layout and converts it to the intended language.

[Code signing policy](https://github.com/samaliyan/KeySwitchFix/blob/main/README.md#code-signing-policy) · [سیاست امضای کد](https://github.com/samaliyan/KeySwitchFix/blob/main/README_FA.md#code-signing-policy) · [Privacy policy](https://github.com/samaliyan/KeySwitchFix/blob/main/docs/PRIVACY.md)

## KeySwitchFix 6.0.0 · Windows 10/11 x64

Typed **`kezboard`** instead of **`keyboard`**? German QWERTZ and US English QWERTY swap the Y and Z keys. KeySwitchFix uses the physical keys to recover the intended text. Select an existing passage and press **Ctrl + Win + Z** to convert it.

| Active keyboard | Intended keyboard | Typed | Intended |
|---|---|---|---|
| German | US English | `kezboard` | `keyboard` |
| US English | German | `Yeit` | `Zeit` |
| German | US English | `szstem` | `system` |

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

### Supported languages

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

### Getting started

- Choose from 30 languages, use multiple active keyboards and save different sets for individual applications.
- Right-click the tray icon, open **Languages**, select the keyboards installed in Windows and save. English and Persian remain the default pair.
- Convert selected text with **Ctrl + Win + Z**. Finish IME composition before converting. Support for combining accents and IME notifications has improved.

**Upgrade** — Exit the previous copy from the tray and run KeySwitchFix-Setup.exe. For portable use, extract the entire Windows ZIP, including the languages folder. The executables are unsigned. Verify SHA-256 against SHA256SUMS.txt.

**Known limitations** — Similar layouts can still yield wrong or skipped corrections. Some IMEs do not report composition consistently. A clipboard sequence change occurred in an earlier IME test and did not recur in the final run. Some translated labels may be clipped. Translations include machine-assisted drafts. See the [test report](https://github.com/samaliyan/KeySwitchFix/blob/v6.0.0/docs/V6_FA.md).

## نسخهٔ پایدار ۶٫۰٫۰

در چیدمان آلمانی ممکن است به‌جای `keyboard` بنویسید `kezboard`. برای تبدیل متن انتخابی از میانبر **Ctrl + Win + Z** استفاده کنید.

برای انتخاب چند چیدمان از میان ۳۰ زبان، روی نماد کنار ساعت راست‌کلیک کنید و «زبان‌ها» را باز کنید. هر برنامه می‌تواند مجموعهٔ زبان‌های خودش را داشته باشد. برای تبدیل متن انتخاب‌شده، پس از نهایی شدن تایپ **Ctrl + Win + Z** را بزنید.

قبل از نصب، از نسخهٔ قبلی خارج شوید. برای اجرای بدون نصب، کل فایل ZIP ویندوز را استخراج کنید. فایل‌ها امضای دیجیتال ندارند.

تبدیل بین زبان‌های مشابه ممکن است اشتباه باشد یا انجام نشود. سازگاری با همهٔ روش‌های ورودی تأیید نشده است. در یکی از آزمون‌های اولیهٔ IME شمارهٔ تغییر کلیپ‌بورد عوض شد و در اجرای نهایی این اتفاق تکرار نشد. بعضی نوشته‌های رابط فارسی ممکن است کامل نمایش داده نشوند.
