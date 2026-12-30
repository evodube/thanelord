# Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
# Copyright (C) 2026 evodube
#
# This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
# License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
# version.
#
# This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
# warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License (LICENSE.txt)
# for more details.
#
# You should have received a copy of the GNU General Public License along with this program. If not, see
# <https://www.gnu.org/licenses/>.
"""Hearthlord: the Tenants page's English (the EN table in ledger.js, keys ui.*) copied into translations/english.txt,
so a translator finds every line in one file. Run after changing the page's strings; CI runs it with --check.

    python tools/ui_strings.py          write the section into english.txt
    python tools/ui_strings.py --check  fail if english.txt is out of date
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
JS = ROOT / "assets/magelight/Hearthlord/views/ledger/ledger.js"
TXT = ROOT / "translations/english.txt"
BEGIN = "# ================================================================ the Tenants page (Magelight UI)"
END = "# ================================================================ (end of the Tenants page)"


def unescape(v):
    return re.sub(r"\\(.)", lambda m: {"n": "\\n", "\\": "\\\\", '"': '"', "'": "'"}.get(m.group(1), m.group(1)), v)


def section():
    js = JS.read_text(encoding="utf-8")
    a = js.index("const EN = {")
    b = js.index("\n\t};", a)
    pairs = re.findall(r'"([a-zA-Z0-9_.]+)":\s*"((?:[^"\\]|\\.)*)"', js[a:b])
    lines = [BEGIN,
             "# Generated from ledger.js (tools/ui_strings.py): translate these like the rest. Blanks here are named",
             "# ({gold}, {name}, {count}...): keep them as they are.", ""]
    lines += [f"{k} = {unescape(v)}" for k, v in pairs]
    lines += ["", END]
    return "\n".join(lines) + "\n"


def main():
    txt = TXT.read_text(encoding="utf-8")
    if BEGIN in txt:
        txt = txt[: txt.index(BEGIN)].rstrip("\n") + "\n\n"
    else:
        txt = txt.rstrip("\n") + "\n\n"
    new = txt + section()
    if "--check" in sys.argv:
        if TXT.read_text(encoding="utf-8") != new:
            print("translations/english.txt is out of date: run python tools/ui_strings.py")
            sys.exit(1)
        print("english.txt has the page's strings")
        return
    TXT.write_text(new, encoding="utf-8", newline="\n")
    print(f"english.txt: {new.count(chr(10))} lines")


if __name__ == "__main__":
    main()
