#!/usr/bin/env python3
# Roaming cat toy by Sohaib-Z, MIT license. https://github.com/Sohaib-Z/cat-toy-robot
"""Puts docs/remote/index.html into the toy's program, as code/cat_toy/page.h.

Run it after you change that page:  python3 code/make_page.py
"""
import pathlib, sys

root = pathlib.Path(__file__).resolve().parent.parent
page = (root / "docs/remote/index.html").read_text(encoding="utf-8")
assert ')PAGE"' not in page
text = "// Made by code/make_page.py from docs/remote/index.html. Change that file, not this one.\n#pragma once\n#include <Arduino.h>\n\nstatic const char PAGE[] PROGMEM = R\"PAGE(" + page + ")PAGE\";\n"
out = root / "code/cat_toy/page.h"
if "--check" in sys.argv:
    sys.exit(0 if out.read_text(encoding="utf-8") == text else "page.h is out of date. Run code/make_page.py")
out.write_text(text, encoding="utf-8")
print(f"wrote {out.relative_to(root)}, {len(page)} letters")
