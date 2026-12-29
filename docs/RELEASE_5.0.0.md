## KeySwitchFix 5.0.0 Stable · Windows x64

[English guide](https://github.com/samaliyan/KeySwitchFix/blob/v5.0.0/README.md) · [راهنمای فارسی](https://github.com/samaliyan/KeySwitchFix/blob/v5.0.0/README_FA.md) · [Code signing policy](https://github.com/samaliyan/KeySwitchFix#code-signing-policy) · [Privacy policy](https://github.com/samaliyan/KeySwitchFix/blob/v5.0.0/docs/PRIVACY.md)

Typed `sghl` instead of `سلام`? KeySwitchFix can correct the layout as you type or convert a selection with **Ctrl + Win + Z**. Version 5 lets you decide when to correct, when to suggest and which rules to use for each application.

### Install or upgrade

- **[Download Setup](https://github.com/samaliyan/KeySwitchFix/releases/download/v5.0.0/KeySwitchFix-Setup.exe)** for Windows 10 or 11 x64. Exit the previous version from the tray, then run Setup over it. Keep both keyboard layouts installed.
- **[Download the ZIP](https://github.com/samaliyan/KeySwitchFix/releases/download/v5.0.0/KeySwitchFix-5.0.0-Windows-x64.zip)** to run without installing. Extract the entire archive and keep `languages` beside `KeySwitchFix.exe`. The two built-in languages and 14 packs support 16 languages for layout correction. Spelling is available in English and Persian.
- This build is **unsigned**. Windows may show an unknown publisher warning. Compare `Get-FileHash .\KeySwitchFix-Setup.exe -Algorithm SHA256` with [SHA256SUMS.txt](https://github.com/samaliyan/KeySwitchFix/releases/download/v5.0.0/SHA256SUMS.txt).

### What's new since 4.4.0

Open **Writing preferences and profiles** from the tray. New modes are opt-in. Select **Apply options** to save them.

- **Suggestions and explanations.** After Space, press Tab to accept or Esc to dismiss a suggestion within four seconds. Review the latest decision in preferences.
- **Per-app profiles and feedback.** Configure up to 64 profiles. Keep decisions in memory or opt into Windows DPAPI storage. Reset learning clears feedback.
- **Personal dictionary and mixed text.** Search, rename, import and export words. Protect technical terms and mixed-language text from early correction.
- **Selection editing.** Choose smart or manual direction, change the conversion key, or preview before pasting with F8. Esc cancels. Ctrl + Win + X cleans up Persian text, including optional spacing rules.
- **Reliability.** A separate input thread keeps typing responsive. Rapid shortcut releases no longer cancel valid conversions. Changing focus cancels pending edits.

### Verification and limits

The Windows build passed 219 simulation checks, 20,000 deterministic policy cases and 15 installed shortcut cycles. The installed shortcut converted bold text in Word, Excel and Chrome. On 2,000 generated Persian typos without context, Balanced corrected 63% and made incorrect changes in 1.9%. This set was also used for tuning.

Selection tools use the Windows clipboard. Copied text can appear in history. Compatible HTML and multiline RTF retain formatting where supported. Complex or incompatible selections may be declined. Avoid using these commands with sensitive text.

---

## نسخهٔ پایدار ۵٫۰٫۰

اگر به‌جای «سلام» نوشته‌اید `sghl`، متن را انتخاب کنید و **Ctrl + Win + Z** را بزنید. حالا می‌توانید برای هر برنامه تعیین کنید چه زمانی متن اصلاح شود و چه زمانی فقط پیشنهاد ببینید.

### نصب و ارتقا

برای ویندوز ۱۰ یا ۱۱ نسخهٔ ۶۴ بیتی، از منوی کنار ساعت **Exit** را بزنید و [نصب‌کننده](https://github.com/samaliyan/KeySwitchFix/releases/download/v5.0.0/KeySwitchFix-Setup.exe) را روی نسخهٔ قبلی اجرا کنید. برای اجرای بدون نصب، [فایل ZIP](https://github.com/samaliyan/KeySwitchFix/releases/download/v5.0.0/KeySwitchFix-5.0.0-Windows-x64.zip) را کامل استخراج کنید. هر دو چیدمان باید روی ویندوز نصب باشند. اصلاح چیدمان از ۱۶ زبان و غلط‌گیری املایی از فارسی و انگلیسی پشتیبانی می‌کند.

### تغییرات اصلی

از منوی کنار ساعت **Writing preferences and profiles** را باز کنید. گزینه‌های تازه به‌صورت پیش‌فرض خاموش‌اند. برای ذخیرهٔ آن‌ها **Apply options** را بزنید.

- پس از زدن فاصله، چهار ثانیه فرصت دارید با Tab پیشنهاد را بپذیرید یا با Esc رد کنید. دلیل آخرین تصمیم در تنظیمات قابل مشاهده است.
- برای حداکثر ۶۴ برنامه پروفایل بسازید. بازخوردها در حافظه می‌مانند و با انتخاب خودتان به‌کمک DPAPI ویندوز ذخیره می‌شوند.
- واژه‌های شخصی را جست‌وجو، ویرایش یا وارد و صادر کنید. محافظت از متن ترکیبی و واژه‌های فنی هم اضافه شده است.
- جهت تبدیل و کلید میانبر را تغییر دهید. در پیش‌نمایش، F8 برای درج و Esc برای لغو است. **Ctrl + Win + X** حروف، نشانه‌ها و در صورت فعال‌سازی، فاصله و نیم‌فاصلهٔ فارسی را اصلاح می‌کند.
- پردازش ورودی از رابط کاربری جدا شده است. مشکل لغو اشتباه میانبرهای سریع برطرف شد. با تغییر فیلد، عملیات در انتظار لغو می‌شود.

### آزمون و حریم خصوصی

در ۱۵ اجرای میانبر روی نسخهٔ نصب‌شده، بازیابی کلیپ‌بورد بررسی شد. تبدیل متن پررنگ در Word، Excel و Chrome موفق بود. [گزارش آزمون‌ها و محدودیت‌ها](https://github.com/samaliyan/KeySwitchFix/blob/v5.0.0/docs/V5_FA.md)

این نسخه **امضای دیجیتال ندارد** و ممکن است ویندوز دربارهٔ ناشر هشدار بدهد. برای بررسی فایل‌ها از SHA256SUMS.txt استفاده کنید. کلیپ‌بورد ممکن است کپی اولیه را در تاریخچه نگه دارد. از میانبرهای انتخاب برای اطلاعات حساس استفاده نکنید. حفظ قالب HTML و RTF به سازگاری برنامهٔ مقصد بستگی دارد.

[Full changelog · همهٔ تغییرات](https://github.com/samaliyan/KeySwitchFix/compare/v4.4.0...v5.0.0)
