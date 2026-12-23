#!/usr/bin/env python3
"""Makes runtime/ui_text_menu.h: the F1 menu's and the overlay's text in German, Spanish, French, Italian, Japanese,
Brazilian Portuguese, Dutch, Korean and Chinese (English and Russian are written by hand in runtime/ui_text.c).

The texts are in tools/menu_text/m1.py .. m4.py, one T("UI_ID", de, es, fr, it, ja, pt-BR, nl, ko, zh-Hans) per catalog
id; Traditional Chinese is converted from the Simplified one with OpenCC (pip install opencc-python-reimplemented). An id
with no T() here reads the same in every language (a number, a key letter) and falls back to the English entry. printf
conversions (%s, %d, %.0f) keep their order in every language: this script checks them against the English text.

After editing a text, run this and then launcher/make_cjk_fonts.py (the Chinese, Japanese and Korean fonts hold exactly
the characters used).
"""
import re, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / 'menu_text'))
from m4 import M  # noqa: E402
import opencc  # noqa: E402

CATALOG = HERE.parent / 'runtime' / 'ui_text.c'
OUT = HERE.parent / 'runtime' / 'ui_text_menu.h'
LANGS = [('DE', 0), ('ES', 1), ('FR', 2), ('IT', 3), ('JA', 4), ('PT', 5), ('NL', 6), ('KO', 7), ('ZH_HANS', 8), ('ZH_HANT', 8)]


def q(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def main():
    text = CATALOG.read_text(encoding='utf-8')
    en = dict(re.findall(r'\[(UI_[A-Z0-9_]+)\]\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+)', text[text.index('text_en['):text.index('text_ru[')]))
    for k, v in M.items():
        english = ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', en[k]))
        want = re.findall(r'%[-0-9.]*[a-z%]', english)
        for t in v:
            if re.findall(r'%[-0-9.]*[a-z%]', t) != want:
                sys.exit(f'{k}: format conversions differ in {t!r}')
    cc = opencc.OpenCC('s2twp')
    out = ['// Country-Box: the menu\'s and overlay\'s text in each language but English and Russian (ui_text.c): one initializer list\n'
           '// per language, made by core/tools/make_menu_text.py from core/tools/menu_text/*.py.\n'
           '// A string that reads the same in every language has no entry here (a missing entry falls back to English).\n#pragma once\n']
    for code, col in LANGS:
        out.append(f'\n#define MENU_{code} \\\n')
        for k, v in M.items():
            out.append(f'    [{k}] = {q(cc.convert(v[8]) if code == "ZH_HANT" else v[col])}, \\\n')
        out.append('\n')
    OUT.write_text(''.join(out), encoding='utf-8')
    print(f'{OUT.name}: {len(M)} texts in {len(LANGS)} languages')


main()
