KeySwitchFix embeds Bloom representations derived from:

1. dictionary-fa 2.0.0 / Lilak Persian Spell Checking Dictionary
   License: Apache License 2.0
   Full notice: dictionary-fa-LICENSE.txt

2. dictionary-en 4.0.0 / en_US Hunspell Dictionary derived from SCOWL
   License: SCOWL permissive license plus upstream notices
   Full notice: dictionary-en-LICENSE.txt

3. wordfreq 3.1.1 / combined frequency estimates for English and Persian,
   and for the languages of the language packs (languages\*.kslang:
   Arabic, Bulgarian, Dutch, French, German, Greek, Hebrew, Italian,
   Polish, Portuguese, Russian, Spanish, Turkish, Ukrainian, Czech, Romanian,
   Swedish, Danish, Norwegian Bokmål, Finnish, Hungarian, Urdu, Hindi)
   Software license: Apache License 2.0
   Derived frequency-data license: Creative Commons BY-SA 4.0
   (this covers every language pack built from wordfreq)
   Full notices: wordfreq-LICENSE.txt and wordfreq-NOTICE.txt

4. Persian Wikipedia (dump of 2018-10-01) / word-pair statistics for
   spelling in context (resources/fa-pairs.bin)
   Text license: Creative Commons BY-SA 3.0, (c) Wikipedia contributors
   Derived statistics: Creative Commons BY-SA 3.0
   Full notice: fa-pairs-NOTICE.txt

The application resources and the language packs contain probabilistic
membership bits, compact physical-key collision priors, and (in the packs)
the language's one- and two-letter words; not the original word-list files.

English word pairs (resources/en-pairs.bin)
   Derived from the SymSpell frequency lists in symspellpy 6.10.2 (MIT),
   which come from the Google Books Ngram data (CC BY 3.0) and SCOWL.
   Full notice: en-pairs-NOTICE.txt

Additional word lists in tools/extra and derived packs (6.0.0)

The lists and their derived language data are licensed under CC BY-SA 4.0
https://creativecommons.org/licenses/by-sa/4.0/

Croatian, Serbian and part of Armenian use Hermit Dave's FrequencyWords
(OpenSubtitles, 2018), filtered and normalized. Serbian is transliterated
to Cyrillic. Original data:
https://github.com/hermitdave/FrequencyWords/tree/master/content/2018/hr
https://github.com/hermitdave/FrequencyWords/tree/master/content/2018/sr
https://github.com/hermitdave/FrequencyWords/tree/master/content/2018/hy

Azerbaijani, Georgian and supplementary Armenian use token frequencies
from main namespace article titles by the contributors of
https://az.wikipedia.org/ https://ka.wikipedia.org/ https://hy.wikipedia.org/
respectively. The source dumps (latest at preparation time) were
https://dumps.wikimedia.org/azwiki/latest/azwiki-latest-all-titles-in-ns0.gz
https://dumps.wikimedia.org/kawiki/latest/kawiki-latest-all-titles-in-ns0.gz
https://dumps.wikimedia.org/hywiki/latest/hywiki-latest-all-titles-in-ns0.gz
Titles were split into words, normalized, filtered and ranked.
These lists may overrepresent names and geography.

The multilingual edit-distance index (section 7 in each .kslang file) contains
normalized words, ranks and deletion signatures derived from the above
wordfreq, FrequencyWords and Wikipedia sources. This resource is also
distributed under CC BY-SA 4.0. See tools/build_language_pack.py and tools/build_lexicon.py to regenerate.
The extended UI catalogs include machine translations by Google Translate
with subsequent edits. No translation service runs in the application.

Microsoft.Web.WebView2 1.0.2903.40
Source: https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.2903.40
The x64 WebView2Loader.dll is embedded as resources/webview2-loader.bin.
src/WebView2.h includes the event token definition for MinGW and omits
the MSVC-only large-file pragma. See WebView2-LICENSE.txt.
