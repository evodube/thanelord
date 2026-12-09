#!/usr/bin/env python3
"""Builds ThaneLord.esp, and src/EspIds.h to match. Needs nothing but Python: run it from anywhere.

    python tools/make_esp.py           (writes ThaneLord.esp and src/EspIds.h)

What goes in (all new forms; nothing of the game's is changed). ESL-flagged, one master (Skyrim.esm), header 1.70 and
form version 44: loads on SE 1.5.97, AE 1.6.x and 1.7.x.

  KYWD TLHomelessLink      the linked ref (keyworded, so an NPC's own linked ref is never touched) that the homeless
                           sandbox centres on: the DLL links someone kicked out to their town's centre marker.
  FACT TLEvictedFaction    hidden. Rank 0: kicked out. The DLL adds them, and takes them out when they're let back in.
  PACK TLHomelessSandbox   a sandbox (eat, sit, wander, chat) round the TLHomelessLink ref, 1200 units out, any day and
                           hour, while GetFactionRank TLEvictedFaction == 0. A copy of Skyrim.esm's
                           DefaultSandboxEditorLocation512 as Hearthshop's hired hands use it (HSHiredHandOffPackage).
  QUST TLHomelessQuest     start game enabled, priority 40 (story quests' own packages come first), with 64 optional
                           aliases the DLL fills (ForceRefTo), each carrying the sandbox. An alias's packages come before
                           the actor's own, so they don't go home; out of the faction, the package's condition fails and
                           their own life is theirs again (the alias is left filled and reused: clearing one never worked
                           for Hearthshop).

Form IDs are pinned: saves refer to them. Don't renumber.
"""
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ESP = os.path.join(ROOT, "ThaneLord.esp")
HEADER = os.path.join(ROOT, "src", "EspIds.h")

OWN = 0x01000000  # (one master: Skyrim.esm)
LINK_KW = 0x800
FACTION = 0x801
PACKAGE = 0x802
QUEST = 0x803
SLOTS = 64
RADIUS = 1200
PRIORITY = 40
SANDBOX_TEMPLATE = 0x0001C254  # Skyrim.esm: the Sandbox package template (its PKCU)

# Skyrim.esm DefaultSandboxEditorLocation512 (as copied into Hearthshop.esp's HSHiredHandOffPackage), form version 37:
# None marks the subrecords written here (EDID, the condition, where)
SANDBOX = [
    ("EDID", None), ("PKDT", "0000000012000200fffe0000"), ("PSDT", "ffff00ffff00000000000000"), ("CTDA", None),
    ("PKCU", "0c00000054c201000a000000"), ("ANAM", "4c6f636174696f6e00"), ("PLDT", None),
    ("ANAM", "426f6f6c00"), ("CNAM", "01"), ("ANAM", "426f6f6c00"), ("CNAM", "01"), ("ANAM", "426f6f6c00"), ("CNAM", "01"),
    ("ANAM", "426f6f6c00"), ("CNAM", "01"), ("ANAM", "426f6f6c00"), ("CNAM", "01"), ("ANAM", "426f6f6c00"), ("CNAM", "01"),
    ("ANAM", "426f6f6c00"), ("CNAM", "01"), ("ANAM", "426f6f6c00"), ("CNAM", "00"), ("ANAM", "426f6f6c00"), ("CNAM", "00"),
    ("ANAM", "466c6f617400"), ("CNAM", "00004842"), ("ANAM", "426f6f6c00"), ("CNAM", "01"),
    ("UNAM", "00"), ("UNAM", "01"), ("UNAM", "03"), ("UNAM", "04"), ("UNAM", "05"), ("UNAM", "06"), ("UNAM", "07"),
    ("UNAM", "0e"), ("UNAM", "19"), ("UNAM", "1b"), ("UNAM", "1d"), ("UNAM", "1f"), ("XNAM", "0a"),
    ("POBA", ""), ("INAM", "00000000"), ("PDTO", "0000000000000000"),
    ("POEA", ""), ("INAM", "00000000"), ("PDTO", "0000000000000000"),
    ("POCA", ""), ("INAM", "00000000"), ("PDTO", "0000000000000000"),
]


def zstr(s):
    return s.encode("cp1252") + b"\0"


def sub(tag, data):
    assert len(data) <= 0xFFFF
    return tag.encode() + struct.pack("<H", len(data)) + data


def record(tag, formid, subs, flags=0, version=44):
    body = b"".join(sub(t, d) for t, d in subs)
    return tag.encode() + struct.pack("<IIIHHHH", len(body), flags, formid, 0, 0, version, 0) + body


def group(label, payload):
    return b"GRUP" + struct.pack("<I4siHHI", 24 + len(payload), label.encode(), 0, 0, 0, 0) + payload


def build():
    kw = record("KYWD", OWN | LINK_KW, [("EDID", zstr("TLHomelessLink")), ("CNAM", struct.pack("<I", 0))])
    fac = record("FACT", OWN | FACTION, [
        ("EDID", zstr("TLEvictedFaction")),
        ("DATA", struct.pack("<I", 0x1)),  # (hidden from the player)
        ("CRVA", bytes(20))])              # (no crime)

    psubs = []
    for tag, hx in SANDBOX:
        if tag == "EDID":
            psubs.append(("EDID", zstr("TLHomelessSandbox")))
        elif tag == "CTDA":
            # GetFactionRank (73) TLEvictedFaction == 0, on the subject
            psubs.append(("CTDA", struct.pack("<B3sfHHIIIIi", 0x00, b"\0\0\0", 0.0, 73, 0, OWN | FACTION, 0, 0, 0, -1)))
        elif tag == "PLDT":
            # near the linked reference (6) of keyword TLHomelessLink, RADIUS out
            psubs.append(("PLDT", struct.pack("<IIi", 6, OWN | LINK_KW, RADIUS)))
        else:
            psubs.append((tag, bytes.fromhex(hx)))
    assert bytes.fromhex(SANDBOX[4][1])[4:8] == struct.pack("<I", SANDBOX_TEMPLATE)
    pack = record("PACK", OWN | PACKAGE, psubs, version=37)

    qsubs = [("EDID", zstr("TLHomelessQuest")),
             # start game enabled (and enabled), its priority; no type
             ("DNAM", struct.pack("<HBB4sI", 0x0011, PRIORITY, 0, b"\0\0\0\0", 0)),
             ("NEXT", b""),
             ("ANAM", struct.pack("<I", SLOTS))]
    for i in range(SLOTS):
        # optional, allowed disabled, allowed reserved (someone another quest holds), allowed cleared; filled by the DLL
        qsubs += [("ALST", struct.pack("<I", i)), ("ALID", zstr(f"Homeless{i:02d}")),
                  ("FNAM", struct.pack("<I", 0x2 | 0x80 | 0x200 | 0x10000)),
                  ("ALPC", struct.pack("<I", OWN | PACKAGE)),
                  ("VTCK", struct.pack("<I", 0)), ("ALED", b"")]
    quest = record("QUST", OWN | QUEST, qsubs)

    groups = [("KYWD", [kw]), ("FACT", [fac]), ("PACK", [pack]), ("QUST", [quest])]
    nrec = sum(len(r) for _, r in groups) + len(groups)
    tes4 = record("TES4", 0, [
        ("HEDR", struct.pack("<fII", 1.70, nrec, QUEST + 1)),
        ("CNAM", zstr("evodube")),
        ("SNAM", zstr("Thane Lord: the homeless quest, its sandbox and faction (the rest is ThaneLord.dll).")),
        ("MAST", zstr("Skyrim.esm")), ("DATA", struct.pack("<Q", 0))], flags=0x200)  # (light: ESL-flagged)
    data = tes4 + b"".join(group(tag, b"".join(recs)) for tag, recs in groups)
    with open(ESP, "wb") as f:
        f.write(data)

    h = f"""// Thane Lord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
#pragma once
// Generated by tools/make_esp.py - keep in sync with ThaneLord.esp.

namespace EspIds
{{
	inline constexpr const char*   kPlugin = "ThaneLord.esp";
	inline constexpr RE::FormID    kLinkKeyword = 0x{LINK_KW:03X};     // KYWD TLHomelessLink: the street a homeless NPC is linked to
	inline constexpr RE::FormID    kEvictedFaction = 0x{FACTION:03X};  // FACT TLEvictedFaction: rank 0, kicked out
	inline constexpr RE::FormID    kHomelessPackage = 0x{PACKAGE:03X}; // PACK TLHomelessSandbox: round the linked street
	inline constexpr RE::FormID    kHomelessQuest = 0x{QUEST:03X};     // QUST TLHomelessQuest: its aliases carry the sandbox
	inline constexpr std::uint32_t kHomelessSlots = {SLOTS};             // (its aliases: 0 .. {SLOTS - 1})
}}
"""
    with open(HEADER, "w", newline="\n") as f:
        f.write(h)
    print(f"ThaneLord.esp: {len(data)} bytes, {nrec} records; src/EspIds.h")


if __name__ == "__main__":
    build()
