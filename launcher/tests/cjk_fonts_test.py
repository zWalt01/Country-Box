#!/usr/bin/env python3
"""The launcher's built-in CJK fonts cover every character its translations use (run make_cjk_fonts.py after changing
src/i18n_data.cpp). Skipped without fonttools."""
import subprocess, sys
from pathlib import Path

try:
    import fontTools  # noqa: F401
except ImportError:
    print('cjk_fonts_test: fonttools not installed, skipped')
    sys.exit(0)
r = subprocess.run([sys.executable, str(Path(__file__).resolve().parent.parent / 'make_cjk_fonts.py'), '--check'])
sys.exit(r.returncode)
