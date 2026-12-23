#!/usr/bin/env python3
"""Makes the built-in Chinese, Japanese and Korean fonts (core/runtime/ui/fonts/NotoSansCJK-<lang>.subset.otf).

Each is Noto Sans CJK (SIL Open Font License 1.1, core/runtime/ui/fonts/OFL-NotoSansCJK.txt) cut down to the characters
the launcher (src/i18n_data.cpp) and the games' F1 menu (core/runtime/ui_text_menu.h) draw in that language, plus the
language names and the word "Language". That is under a thousand characters and 50 to 130 KB a font, against 19 MB for
the whole family, and it gives Country-Box's own text the right glyph shapes for each language (the Han characters
differ between Japanese, Simplified and Traditional Chinese, and Korean) on a system with no CJK font at all. The
launcher and the games both embed these. Anything else the player's files bring (folder names) still comes from the
system's fonts (src/glyphs.cpp).

    make_cjk_fonts.py [--source NotoSansCJK-Regular.ttc] [--check]

Run it again after changing a translation. --check only tests that the fonts cover the text, for CI.
Needs fonttools (pip install fonttools) and the Noto Sans CJK .ttc (fonts-noto-cjk on Debian and Ubuntu).
"""
import argparse, re, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = HERE / 'src' / 'i18n_data.cpp'
MENU = HERE.parent / 'core' / 'runtime' / 'ui_text_menu.h'
OUT = HERE.parent / 'core' / 'runtime' / 'ui' / 'fonts'
# column in i18n_data.cpp (ru de es fr it ja pt-BR nl ko zh-Hans zh-Hant), and the font inside Noto's .ttc (JP KR SC TC)
LANGS = {'ja': (5, 0, 'JA'), 'ko': (8, 1, 'KO'), 'zh-Hans': (9, 2, 'ZH_HANS'), 'zh-Hant': (10, 3, 'ZH_HANT')}
# the language names (every launcher language lists them all) and "Language" in each of them
ALWAYS = '日本語한국어简体中文繁體中文言語언어语言語言'
BASE = [(0x20, 0xFF), (0x100, 0x17F), (0x400, 0x4FF), (0x2010, 0x2027), (0x2190, 0x2193)]   # kBaseRanges: Roboto has them
DEFAULT_SOURCES = ['/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc', '/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc',
                   '/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc']


def literal_columns():
    cols = [''] * 11
    text = DATA.read_text(encoding='utf-8')
    for row in re.findall(r'\{"(?:[^"\\]|\\.)*",\n     \{(.*?)\}\},', text, re.S):
        for i, t in enumerate(re.findall(r'"((?:[^"\\]|\\.)*)"', row)):
            cols[i] += t
    return cols


def menu_text(code):
    text = MENU.read_text(encoding='utf-8')
    block = re.search(r'#define MENU_%s \\\n(.*?)\n\n' % code, text, re.S).group(1)
    return ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', block))


def chars_for(lang, cols):
    text = cols[LANGS[lang][0]] + menu_text(LANGS[lang][2]) + ALWAYS
    return sorted({c for c in text if not any(a <= ord(c) <= b for a, b in BASE) and ord(c) >= 0x100})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--source')
    ap.add_argument('--check', action='store_true')
    args = ap.parse_args()
    cols = literal_columns()
    source = args.source or next((p for p in DEFAULT_SOURCES if Path(p).exists()), None)
    ok = True
    for lang, (_, number, _) in LANGS.items():
        chars = chars_for(lang, cols)
        out = OUT / f'NotoSansCJK-{lang}.subset.otf'
        if args.check:
            from fontTools.ttLib import TTFont
            cmap = TTFont(out).getBestCmap()
            missing = [c for c in chars if ord(c) not in cmap]
            print(f'{lang}: {len(chars)} characters, {len(missing)} missing {"".join(missing)}')
            ok &= not missing
            continue
        if not source:
            sys.exit('Noto Sans CJK not found: pass --source /path/to/NotoSansCJK-Regular.ttc')
        with tempfile.NamedTemporaryFile('w', suffix='.txt', encoding='utf-8') as f:
            f.write(''.join(chars))
            f.flush()
            subprocess.run(['pyftsubset', source, f'--font-number={number}', f'--text-file={f.name}', '--layout-features=',
                            '--no-hinting', '--desubroutinize', '--name-IDs=*', f'--output-file={out}'], check=True)
        print(f'{out.name}: {len(chars)} characters, {out.stat().st_size // 1024} KB')
    sys.exit(0 if ok else 1)


main()
