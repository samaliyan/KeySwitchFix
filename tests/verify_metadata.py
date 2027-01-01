#!/usr/bin/env python3
"""Keep user-visible and binary version metadata consistent."""

import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
NUMERIC = VERSION.replace(".", ",") + ",0"


def read(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


def check(condition, message: str) -> None:
    """A real check: unlike assert, it also runs under python -O."""
    if not condition:
        raise SystemExit(f"FAIL: {message}")


def require(path: str, value: str) -> None:
    check(value in read(path), f"{path}: missing {value!r}")


def main() -> None:
    require("src/app.c", f'#define APP_VERSION L"{VERSION}"')
    require("src/installer.c", f'#define APP_VERSION L"{VERSION}"')
    require("src/app.c", 'L"KeySwitchFix " APP_VERSION')
    require("resources/app.manifest", f'version="{VERSION}.0"')
    require("CHANGELOG.md", f"## [{VERSION}]")
    require("src/core.h", "#define KS_MAX_SEQUENCE_WORDS 32")
    require("src/core.h", "#define KS_MAX_SEQUENCE_CHARS 512")
    require("src/core.c", "int ks_is_word_scancode(")
    require("src/app.c", "if (pair_is_english_persian()) return ks_is_word_scancode(scan_code);")
    require("src/app.c", "if (!pair_word_key(scan_code, a_layout, b_layout)) return 0;")
    require("src/core.c", "int ks_pack_parse(")
    require("src/app.c", "apply_language_pair(")
    require("resources/resource.h", "#define IDR_LANGUAGE_BUNDLE     303")
    require("resources/installer.rc", 'IDR_LANGUAGE_BUNDLE RCDATA "../dist/languages.bundle"')
    require("src/installer.c", "install_language_packs()")
    require("src/core.c", "int ks_evaluate_sequence(")
    require("src/app.c", "try_sequence_correction(")
    require("src/app.c", "store_pending_word(")
    require("src/app.c", "try_undo(1)")

    for path in ("resources/app.rc", "resources/installer.rc", "resources/uninstaller.rc"):
        require(path, f"FILEVERSION {NUMERIC}")
        require(path, 'VALUE "ProductName", "KeySwitchFix"')
        require(path, f"PRODUCTVERSION {NUMERIC}")
        require(path, f'VALUE "FileVersion", "{VERSION}"')
        require(path, f'VALUE "ProductVersion", "{VERSION}"')

    for readme in ("README.md", "README_FA.md"):
        require(readme, "## Code signing policy")
        require(readme, "SignPath Foundation")
        require(readme, "/blob/main/docs/PRIVACY.md")
    require("docs/RELEASE_HEADER.md", "[Code signing policy]")
    require(".github/workflows/release.yml", "cat ../docs/RELEASE_HEADER.md")
    require(".github/workflows/release.yml", "--notes-file release-notes.md")

    bloom_shapes = {
        "resources/en.bloom": (1 << 21, 9),
        "resources/fa.bloom": (1 << 22, 9),
        "resources/en-prefix.bloom": (1 << 21, 14),
        "resources/fa-prefix.bloom": (1 << 21, 14),
        "resources/en-common.bloom": (1 << 20, 10),
        "resources/fa-common.bloom": (1 << 20, 10),
        "resources/en-frequent.bloom": (1 << 17, 10),
        "resources/fa-frequent.bloom": (1 << 17, 10),
        "resources/en-common-prefix.bloom": (1 << 20, 14),
        "resources/fa-common-prefix.bloom": (1 << 20, 14),
        "resources/en-forms.bloom": (1 << 21, 9),
        "resources/fa-forms.bloom": (1 << 24, 9),
    }
    for path, (expected_bits, expected_hashes) in bloom_shapes.items():
        data = (ROOT / path).read_bytes()
        magic, version, bit_count, hash_count = struct.unpack("<4sIII", data[:16])
        check(magic == b"KSWB" and version == 1, f"{path}: invalid Bloom header")
        check(bit_count == expected_bits, f"{path}: unexpected bit count")
        check(hash_count == expected_hashes, f"{path}: unexpected hash count")
        check(len(data) == 16 + bit_count // 8, f"{path}: invalid Bloom size")

    core = read("src/core.c")
    generator = read("tools/generate_blooms.py")

    def c_list(name: str) -> set:
        """The built-in short-word list `name` of prepare_profiles()."""
        marker = f"static const wchar_t *const {name}[] = {{"
        check(marker in core, f"src/core.c: list {name} not found")
        body = core.split(marker, 1)[1].split("};", 1)[0]
        return set(re.findall(r'L"([^"]+)"', body))

    def py_set(name: str) -> set:
        body = generator.split(f"{name} = {{", 1)[1].split("}", 1)[0]
        return set(re.findall(r'"([^"]+)"', body))

    check(c_list("english") == py_set("SHORT_ENGLISH_WORDS"),
          "short English word list differs between core.c and generate_blooms.py")
    check(c_list("persian") == py_set("SHORT_PERSIAN_WORDS"),
          "short Persian word list differs between core.c and generate_blooms.py")

    for path in ("resources/en-rank.bin", "resources/fa-rank.bin",
                 "tests/fixtures/rank-fixture-en.bin", "tests/fixtures/rank-fixture-fa.bin"):
        full = ROOT / path
        if not full.exists():
            check(path.startswith("resources/"), f"{path}: fixture missing")
            print(f"note: {path} not generated yet (needs wordfreq); build-native.sh creates it")
            continue
        data = full.read_bytes()
        magic, version, slot_count, word_count = struct.unpack("<4sIII", data[:16])
        check(magic == b"KSRT" and version == 1, f"{path}: invalid rank table header")
        check(slot_count & (slot_count - 1) == 0 and 256 <= slot_count <= 1 << 24,
              f"{path}: slot count must be a power of two")
        check(0 < word_count <= slot_count, f"{path}: invalid word count")
        check(len(data) == 16 + slot_count * 4, f"{path}: invalid rank table size")
        if path.startswith("resources/"):
            check(word_count >= 16384, f"{path}: too few words for daily vocabulary")
    # The Persian word-pair table (4.2): committed, a KSRT table of pairs.
    pairs = (ROOT / "resources/fa-pairs.bin").read_bytes()
    magic, version, slot_count, pair_count = struct.unpack("<4sIII", pairs[:16])
    check(magic == b"KSRT" and version == 1 and slot_count == 1 << 20 and
          len(pairs) == 16 + slot_count * 4 and 500000 <= pair_count <= slot_count * 0.75,
          "resources/fa-pairs.bin: invalid word-pair table")
    require("resources/app.rc", 'IDR_FA_PAIRS RCDATA "fa-pairs.bin"')
    require("third-party/README.txt", "fa-pairs-NOTICE.txt")
    require("package-release.sh", "fa-pairs-NOTICE.txt")
    require("third-party/README.txt", "en-pairs-NOTICE.txt")
    require("package-release.sh", "en-pairs-NOTICE.txt")
    require("src/app.c", "try_respell_previous(")
    require("src/app.c", "try_spelling_correction(")
    require("src/app.c", "ks_ignore_list_add(&g_spelling_ignore")
    require("src/spell.c", "int ks_spell_correct(")
    require("src/typing.c", "void ks_gregorian_to_jalali(")
    require("src/domain_words.inc", "DOMAIN_IT_EN[]")
    require("src/memory.c", "int ks_memory_observe_fix(")
    require("src/app.c", "memory_learn_or_repair(")
    require("src/app.c", "expand_snippet_or_pronoun(")
    require("src/app.c", "ID_HOTKEY_CLEANUP")
    require("resources/app.rc", 'IDR_EN_RANK_TABLE RCDATA "en-rank.bin"')

    app = read("src/app.c")
    check(not re.search(r"\bF12\b|VK_F12|self-test", app, re.IGNORECASE),
          "src/app.c: obsolete shortcut or self-test UI returned")
    check(read("README.md").startswith("<div align=\"center\">"), "README.md must start with the centred banner")
    print(f"Metadata verification passed for KeySwitchFix {VERSION}.")


if __name__ == "__main__":
    main()
