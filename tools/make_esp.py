#!/usr/bin/env python3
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
"""Builds Hearthlord.esp, and src/EspIds.h to match. Needs nothing but Python: run it from anywhere.

    python tools/make_esp.py           (writes Hearthlord.esp, SEQ/Hearthlord.seq and src/EspIds.h)

What goes in (all new forms; nothing of the game's is changed). ESL-flagged, one master (Skyrim.esm), header 1.70 and
form version 44: loads on SE 1.5.97, AE 1.6.x and 1.7.x.

  KYWD TLHomelessLink      the linked ref (keyworded, so an NPC's own linked ref is never touched) that the homeless
                           sandbox centres on: the DLL links someone kicked out to their town's centre marker.
  FACT TLEvictedFaction    hidden. Rank 0: a grown-up kicked out; rank 1: a child kicked out (offered no lines). The
                           DLL adds them, and takes them out when they're let back in.
  PACK TLHomelessSandbox   a sandbox (eat, sit, wander, chat) round the TLHomelessLink ref, 1200 units out, any day and
                           hour, while GetFactionRank TLEvictedFaction >= 0. A copy of Skyrim.esm's
                           DefaultSandboxEditorLocation512 as Hearthshop's hired hands use it (HSHiredHandOffPackage).
  QUST TLHomelessQuest     start game enabled, priority 40 (story quests' own packages come first), with 64 optional
                           aliases the DLL fills (ForceRefTo), each carrying the sandbox. An alias's packages come before
                           the actor's own, so they don't go home; out of the faction, the package's condition fails and
                           their own life is theirs again (the alias is left filled and reused: clearing one never worked
                           for Hearthshop).

  FACT TLOverdueFaction    hidden. The DLL keeps the grown-ups of overdue households (in a hold where you're Thane, with
                           paying in kind on and OStim installed) in it, rank 0, while they're loaded.
  GLOB TLReturnPrice       what someone kicked out pays to go home: set by the DLL for whoever's under the crosshair,
                           shown in the line below (the quest's text display global).
  GLOB TLInKindOn          1 while paying in kind is offered (OStim Standalone installed, switched on): set by the DLL.
  DLBR/DIAL/INFO x3        the player's lines, top-level topics of the homeless quest, each answered with a goodbye (the
                           DLL acts once the dialogue's closed):
                           - "You can pay your taxes in other ways." to someone in TLOverdueFaction: the OStim scene.
                           - "Pay me <price> gold and you can go home." to someone kicked out (TLEvictedFaction rank 0):
                             they pay you, and go home.
                           - "You can earn your way back home in other ways." to someone kicked out, with TLInKindOn 1:
                             the OStim scene, then they go home.

  FACT TLEscortFaction     hidden. Someone who's said yes to paying in kind (or earning their way home) and follows you
                           to a spot of your choosing, rank 0: the DLL adds them, and takes them out once the scene starts
                           (or you send them off).
  PACK TLEscortFollow      Skyrim.esm's PlayerFollowerPackage (its Follow template, 000D530D), close (140 / 220 units),
                           while GetInFaction TLEscortFaction == 1. As Hearthsworn's party follows you.
  QUST TLEscortQuest       start game enabled, priority 80 (over the homeless sandbox and their own packages), one alias
                           the DLL fills with whoever follows you, carrying the follow (left filled: the faction gates it).
  FACT TLMovedFaction      hidden. Moved into another house (by you): rank 0 a grown-up, 1 a child.
  PACK TLNewHomeSleep      Skyrim.esm's Sleep template (as Hearthshop's hired hands' sleep): to bed near the linked ref
                           (TLHomelessLink: a spot inside the new house), 22:00-6:00, in TLMovedFaction.
  PACK TLNewHomeEvening    the sandbox, round the same spot, 20:00-8:00 (eat, sit, sleep), in TLMovedFaction. Both on
                           every homeless alias after the homeless sandbox (which wins for those kicked out or in jail);
                           by day no alias package runs and their own life goes on.
  KYWD TLInnLink, FACT TLInnFaction, PACK TLInnSleep / TLInnEvening
                           kicked out with a place at their town's inn (the DLL: 4 an inn at most): 20:00-8:00 about the
                           inn, asleep 22:00-6:00, round the TLInnLink spot inside it. First on the aliases (before the
                           street sandbox, which has no hours).
  DLBR/DIAL/INFO           to someone in jail for debts (rank 4): "I can get you out of here. For a price." (OStim)
  DLBR/DIAL/INFO x2        to someone following you: "I think this spot is good enough." (the DLL holds them still, and
                           the OStim scene starts), and "Never mind. Go on your way." (they stop following).

  The pay-back line is only offered while TLReturnPrice > 0: the DLL sets it to 0 for someone whose household owed
  nothing (kicked out owing nothing: only the in-kind line). The in-kind lines aren't offered to someone already
  following you.

The words of the lines and the answers are LINES below: translate the plugin with xTranslator.

Form IDs are pinned: saves refer to them. Don't renumber.
"""
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ESP = os.path.join(ROOT, "Hearthlord.esp")
HEADER = os.path.join(ROOT, "src", "EspIds.h")
SEQ = os.path.join(ROOT, "SEQ", "Hearthlord.seq")

OWN = 0x01000000  # (one master: Skyrim.esm)
LINK_KW = 0x800
FACTION = 0x801
PACKAGE = 0x802
QUEST = 0x803
OVERDUE = 0x804
RETURN_PRICE = 0x808  # GLOB: what someone kicked out pays to go home (the DLL sets it for whoever's under the crosshair)
INKIND_ON = 0x809     # GLOB: 1 while paying in kind is offered (OStim installed, switched on)
ESCORT = 0x810        # FACT TLEscortFaction: following you to a spot
FOLLOW = 0x811        # PACK TLEscortFollow
ESCORT_QUEST = 0x812  # QUST TLEscortQuest
ESCORT_PRIORITY = 80
FOLLOWER_TEMPLATE = 0x000D530D  # Skyrim.esm: the Follow package template (PlayerFollowerPackage's)
MOVED = 0x819         # FACT TLMovedFaction: moved into another house (rank 0 a grown-up, 1 a child)
NIGHT = 0x81A         # PACK TLNewHomeSleep: to bed in the new house, 22:00 to 6:00
EVENING = 0x81B       # PACK TLNewHomeEvening: about the new house, 20:00 to 8:00 (when not asleep)

# Skyrim.esm's Sleep package template (0F9955's, as copied into Hearthshop.esp's HSHiredHandSleepPackage), form
# version 39: to bed (a bed in reach: TargetSelector, object type beds) near the linked ref. None marks what's written here
SLEEP = [
    ("EDID", None), ("PKDT", "0000200012000282fffe0000"), ("PSDT", "ffff00ffff00000000000000"), ("CTDA", None),
    ("PKCU", "110000001797010006000000"), ("ANAM", "4c6f636174696f6e00"), ("PLDT", None),
    ("ANAM", "54617267657453656c6563746f7200"), ("PTDA", "020000001a00000000000000"),
    ("ANAM", "4f626a6563744c69737400"), ("CNAM", "00000000"),
] + [x for b in ("00", "00", "00", "00", "00", "00", "01", "01", "01", "01", "01", "01") for x in (("ANAM", "426f6f6c00"), ("CNAM", b))] + [
    ("ANAM", "466c6f617400"), ("CNAM", "00009643"), ("ANAM", "466c6f617400"), ("CNAM", "00004842"),
] + [("UNAM", u) for u in ("00", "01", "02", "06", "08", "0f", "0d", "0b", "11", "12", "13", "14", "15", "19", "16", "1a", "18")] + [
    ("XNAM", "05"),
    ("POBA", ""), ("INAM", "00000000"), ("PDTO", "0000000000000000"),
    ("POEA", ""), ("INAM", "00000000"), ("PDTO", "0000000000000000"),
    ("POCA", ""), ("INAM", "00000000"), ("PDTO", "0000000000000000"),
]
HOME_RADIUS = 1500
INN_KW = 0x81C        # KYWD TLInnLink: someone kicked out, linked to a spot inside their town's inn
INN = 0x81D           # FACT TLInnFaction: kicked out, with a place at the inn for the night (the DLL: 4 an inn at most)
INN_SLEEP = 0x81E     # PACK TLInnSleep: asleep at the inn (a free bed if there is one), 22:00 to 6:00
INN_EVENING = 0x81F   # PACK TLInnEvening: about the inn, 20:00 to 8:00
FAVORS_F = 0x823      # GLOB TLFavorsWomen: 1 while sexual favors are offered by women (Settings: women, or both)
FAVORS_M = 0x824      # GLOB TLFavorsMen: 1 while sexual favors are offered by men (Settings: men, or both)
# the lines: (edid, branch, topic, info, the player's line, the answer). <Global=TLReturnPrice> is the price, filled in
# by the game (the quest lists the global under its text display globals)
LINES = [
    ("TLPayInKind", 0x805, 0x806, 0x807, "You can pay your taxes in other ways.", "If it settles what we owe... all right. Lead the way."),
    ("TLBuyBack", 0x80A, 0x80B, 0x80C, "Pay me <Global=TLReturnPrice> gold and you can go home.", "Here. Every coin of it. Now let me back in."),
    ("TLEarnBack", 0x80D, 0x80E, 0x80F, "You can earn your way back home in other ways.", "If that's what it takes to sleep in my own bed again... lead the way."),
    ("TLSpot", 0x813, 0x814, 0x815, "I think this spot is good enough.", "Here, then."),
    ("TLNeverMind", 0x816, 0x817, 0x818, "Never mind. Go on your way.", "As you wish."),
    ("TLJailDeal", 0x820, 0x821, 0x822, "I can get you out of here. For a price.", "I've no gold... but I'll give you whatever else you want. Just get me out."),
]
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
            # GetFactionRank (73) TLEvictedFaction >= 0, on the subject (rank 0 a grown-up, rank 1 a child)
            psubs.append(("CTDA", struct.pack("<B3sfHHIIIIi", 3 << 5, b"\0\0\0", 0.0, 73, 0, OWN | FACTION, 0, 0, 0, -1)))
        elif tag == "PLDT":
            # near the linked reference (6) of keyword TLHomelessLink, RADIUS out
            psubs.append(("PLDT", struct.pack("<IIi", 6, OWN | LINK_KW, RADIUS)))
        else:
            psubs.append((tag, bytes.fromhex(hx)))
    assert bytes.fromhex(SANDBOX[4][1])[4:8] == struct.pack("<I", SANDBOX_TEMPLATE)
    pack = record("PACK", OWN | PACKAGE, psubs, version=37)

    # Moved into another house: their own life by day; from 20:00 to 8:00 the new house (asleep from 22:00 to 6:00).
    # GetCurrentTime (18) >= / < as OR'd pairs, AND'd with GetInFaction (71) TLMovedFaction == 1
    def timed(from_h, to_h, faction):
        return [("CTDA", struct.pack("<B3sfHHIIIIi", (3 << 5) | 0x01, b"\0\0\0", float(from_h), 18, 0, 0, 0, 0, 0, -1)),
                ("CTDA", struct.pack("<B3sfHHIIIIi", 4 << 5, b"\0\0\0", float(to_h), 18, 0, 0, 0, 0, 0, -1)),
                ("CTDA", struct.pack("<B3sfHHIIIIi", 0, b"\0\0\0", 1.0, 71, 0, OWN | faction, 0, 0, 0, -1))]

    def home_package(src, edid, from_h, to_h, faction=MOVED, kw=LINK_KW):
        out = []
        for tag, hx in src:
            if tag == "EDID":
                out.append(("EDID", zstr(edid)))
            elif tag == "CTDA":
                out += timed(from_h, to_h, faction)
            elif tag == "PLDT":
                out.append(("PLDT", struct.pack("<IIi", 6, OWN | kw, HOME_RADIUS)))  # (near the linked ref: inside)
            else:
                out.append((tag, bytes.fromhex(hx)))
        return out
    night = record("PACK", OWN | NIGHT, home_package(SLEEP, "TLNewHomeSleep", 22, 6), version=39)
    evening = record("PACK", OWN | EVENING, home_package(SANDBOX, "TLNewHomeEvening", 20, 8), version=37)
    # Kicked out, with a place at the inn: their evenings and nights there (before the street sandbox on the alias)
    inn_kw = record("KYWD", OWN | INN_KW, [("EDID", zstr("TLInnLink")), ("CNAM", struct.pack("<I", 0))])
    inn = record("FACT", OWN | INN, [("EDID", zstr("TLInnFaction")), ("DATA", struct.pack("<I", 0x1)), ("CRVA", bytes(20))])
    inn_sleep = record("PACK", OWN | INN_SLEEP, home_package(SLEEP, "TLInnSleep", 22, 6, INN, INN_KW), version=39)
    inn_evening = record("PACK", OWN | INN_EVENING, home_package(SANDBOX, "TLInnEvening", 20, 8, INN, INN_KW), version=37)
    moved = record("FACT", OWN | MOVED, [("EDID", zstr("TLMovedFaction")), ("DATA", struct.pack("<I", 0x1)), ("CRVA", bytes(20))])

    qsubs = [("EDID", zstr("TLHomelessQuest")),
             # start game enabled (and enabled), its priority; no type
             ("DNAM", struct.pack("<HBB4sI", 0x0011, PRIORITY, 0, b"\0\0\0\0", 0)),
             ("QTGL", struct.pack("<I", OWN | RETURN_PRICE)),  # (text display global: <Global=TLReturnPrice>)
             ("NEXT", b""),
             ("ANAM", struct.pack("<I", SLOTS))]
    for i in range(SLOTS):
        # optional, allowed disabled, allowed reserved (someone another quest holds), allowed cleared; filled by the DLL
        qsubs += [("ALST", struct.pack("<I", i)), ("ALID", zstr(f"Homeless{i:02d}")),
                  ("FNAM", struct.pack("<I", 0x2 | 0x80 | 0x200 | 0x10000)),
                  ("ALPC", struct.pack("<I", OWN | INN_SLEEP)),    # (kicked out, a place at the inn: asleep there)
                  ("ALPC", struct.pack("<I", OWN | INN_EVENING)),  # (... evenings and mornings there)
                  ("ALPC", struct.pack("<I", OWN | PACKAGE)),  # (kicked out / in jail: the street, the cell)
                  ("ALPC", struct.pack("<I", OWN | NIGHT)),    # (moved: asleep at the new house)
                  ("ALPC", struct.pack("<I", OWN | EVENING)),  # (moved: about the new house, evenings and mornings)
                  ("VTCK", struct.pack("<I", 0)), ("ALED", b"")]
    quest = record("QUST", OWN | QUEST, qsubs)

    # PlayerFollowerPackage as Hearthsworn's HS_PartyFollowClose has it (form version 44), gated on TLEscortFaction
    h = bytes.fromhex
    fsubs = [("EDID", zstr("TLEscortFollow")), ("PKDT", h("00000408120002ffe0fc0000")), ("PSDT", h("ffff00ffff00000000000000")),
             ("CTDA", struct.pack("<B3sfHHIIIIi", 0, b"\0\0\0", 1.0, 71, 0, OWN | ESCORT, 0, 0, 0, -1)),
             ("PKCU", struct.pack("<III", 8, FOLLOWER_TEMPLATE, 10)),
             ("ANAM", zstr("SingleRef")), ("PTDA", h("000000001400000000000000")),
             ("ANAM", zstr("Float")), ("CNAM", struct.pack("<f", 140.0)),
             ("ANAM", zstr("Float")), ("CNAM", struct.pack("<f", 220.0)),
             ("ANAM", zstr("Bool")), ("CNAM", b"\0"),
             ("ANAM", zstr("Location")), ("PLDT", h("0c0000000000000000000000")),
             ("ANAM", zstr("Bool")), ("CNAM", b"\0"),
             ("ANAM", zstr("SingleRef")), ("PTDA", h("000000001400000000000000")),
             ("ANAM", zstr("Float")), ("CNAM", struct.pack("<f", 0.0))]
    fsubs += [("UNAM", bytes([u])) for u in (0x00, 0x01, 0x02, 0x06, 0x09, 0x0B, 0x1A, 0x1C)] + [("XNAM", b"\x1b")]
    for t in ("POBA", "POEA", "POCA"):
        fsubs += [(t, b""), ("INAM", struct.pack("<I", 0)), ("PDTO", bytes(8))]
    follow = record("PACK", OWN | FOLLOW, fsubs)
    escort = record("FACT", OWN | ESCORT, [("EDID", zstr("TLEscortFaction")), ("DATA", struct.pack("<I", 0x1)), ("CRVA", bytes(20))])
    equest = record("QUST", OWN | ESCORT_QUEST, [
        ("EDID", zstr("TLEscortQuest")),
        ("DNAM", struct.pack("<HBB4sI", 0x0011, ESCORT_PRIORITY, 0, b"\0\0\0\0", 0)),
        ("NEXT", b""), ("ANAM", struct.pack("<I", 1)),
        ("ALST", struct.pack("<I", 0)), ("ALID", zstr("Escort")), ("FNAM", struct.pack("<I", 0x2 | 0x80 | 0x200 | 0x10000)),
        ("ALPC", struct.pack("<I", OWN | FOLLOW)), ("VTCK", struct.pack("<I", 0)), ("ALED", b"")])

    overdue = record("FACT", OWN | OVERDUE, [
        ("EDID", zstr("TLOverdueFaction")),
        ("DATA", struct.pack("<I", 0x1)),  # (hidden from the player)
        ("CRVA", bytes(20))])
    globs = [record("GLOB", OWN | RETURN_PRICE, [("EDID", zstr("TLReturnPrice")), ("FNAM", b"s"), ("FLTV", struct.pack("<f", 0.0))]),
             record("GLOB", OWN | INKIND_ON, [("EDID", zstr("TLInKindOn")), ("FNAM", b"s"), ("FLTV", struct.pack("<f", 0.0))]),
             record("GLOB", OWN | FAVORS_F, [("EDID", zstr("TLFavorsWomen")), ("FNAM", b"s"), ("FLTV", struct.pack("<f", 1.0))]),
             record("GLOB", OWN | FAVORS_M, [("EDID", zstr("TLFavorsMen")), ("FNAM", b"s"), ("FLTV", struct.pack("<f", 1.0))])]

    def ctda(func, param, value, op=0, orr=False):
        # on the one spoken to: GetInFaction (71) / GetFactionRank (73) / GetGlobalValue (74) / GetIsSex (130); orr: OR'd
        # with the next (the game reads OR'd runs first, then ANDs them)
        return ("CTDA", struct.pack("<B3sfHHIIIIi", (op << 5) | (1 if orr else 0), b"\0\0\0", float(value), func, 0, param, 0, 0, 0, -1))

    # IsChild (365) == 0 on every line: never offered to a child, whatever the factions say (the DLL also never puts a
    # child in TLOverdueFaction or at rank 0 of TLEvictedFaction, and refuses any OStim scene with one)
    adult = ctda(365, 0, 0)
    free = ctda(71, OWN | ESCORT, 0)  # (not already following you)
    # Sexual favors with women, men or both (Settings): (a man, or women on) and (a woman, or men on)
    sex = [ctda(130, 0, 1, orr=True), ctda(74, OWN | FAVORS_F, 1), ctda(130, 1, 1, orr=True), ctda(74, OWN | FAVORS_M, 1)]
    following = ctda(71, OWN | ESCORT, 1)
    conds = {
        # overdue: in TLOverdueFaction (the DLL keeps them there)
        "TLPayInKind": [ctda(71, OWN | OVERDUE, 1), free, adult] + sex,
        # kicked out, a grown-up: rank 0 in TLEvictedFaction (a child is rank 1), and their household owed something
        # (TLReturnPrice > 0: the DLL sets 0 for someone kicked out owing nothing)
        "TLBuyBack": [ctda(73, OWN | FACTION, 0), ctda(74, OWN | RETURN_PRICE, 0, op=2), adult],
        # kicked out, and paying in kind offered
        "TLEarnBack": [ctda(73, OWN | FACTION, 0), ctda(74, OWN | INKIND_ON, 1), free, adult] + sex,
        # following you to a spot
        "TLSpot": [following, adult],
        "TLNeverMind": [following, adult],
        # in jail for the household's debts (rank 4), sexual favors offered: a deal
        "TLJailDeal": [ctda(73, OWN | FACTION, 4), ctda(74, OWN | INKIND_ON, 1), free, adult] + sex,
    }
    branches, dials = [], b""
    for edid, br, tp, inf, prompt, answer in LINES:
        branches.append(record("DLBR", OWN | br, [
            ("EDID", zstr(edid + "Branch")), ("QNAM", struct.pack("<I", OWN | QUEST)),
            ("TNAM", struct.pack("<I", 0)),   # (the player's)
            ("DNAM", struct.pack("<I", 0x1)), # (top-level)
            ("SNAM", struct.pack("<I", OWN | tp))]))
        dial = record("DIAL", OWN | tp, [
            ("EDID", zstr(edid + "Topic")), ("FULL", zstr(prompt)),
            ("PNAM", struct.pack("<f", 50.0)), ("BNAM", struct.pack("<I", OWN | br)), ("QNAM", struct.pack("<I", OWN | QUEST)),
            ("DATA", struct.pack("<BBH", 0, 0, 0)),  # (a topic; custom)
            ("SNAM", b"CUST"), ("TIFC", struct.pack("<I", 1))])
        info = record("INFO", OWN | inf, [
            ("ENAM", struct.pack("<HH", 0x0001, 0)),  # (goodbye: the DLL acts once the dialogue's closed)
            ("PNAM", struct.pack("<I", 0)), ("CNAM", struct.pack("<B", 0)),
            ("TRDT", struct.pack("<II4sB3sIB3s", 0, 50, b"\0" * 4, 1, b"\0" * 3, 0, 0, b"\0" * 3)),
            ("NAM1", zstr(answer)), ("NAM2", zstr("")), ("NAM3", zstr(""))] + conds[edid])
        # the topic, then its info in a group of its own (type 7, labelled with the topic)
        dials += dial + b"GRUP" + struct.pack("<IIiHHI", 24 + len(info), OWN | tp, 7, 0, 0, 0) + info

    groups = [("KYWD", [kw, inn_kw]), ("GLOB", globs), ("FACT", [fac, overdue, escort, moved, inn]), ("PACK", [pack, follow, night, evening, inn_sleep, inn_evening]), ("QUST", [quest, equest]),
              ("DLBR", branches)]
    nrec = sum(len(r) for _, r in groups) + len(groups) + 1 + 3 * len(LINES)  # (and the DIAL group: topics, infos, their groups)
    tes4 = record("TES4", 0, [
        ("HEDR", struct.pack("<fII", 1.70, nrec, max(max(l[3] for l in LINES), INN_EVENING) + 1)),
        ("CNAM", zstr("evodube")),
        ("SNAM", zstr("Hearthlord: the homeless quest, its sandbox and factions, the escort, the lines (the rest is Hearthlord.dll).")),
        ("MAST", zstr("Skyrim.esm")), ("DATA", struct.pack("<Q", 0))], flags=0x200)  # (light: ESL-flagged)
    dials = group("DIAL", dials)
    data = tes4 + b"".join(group(tag, b"".join(recs)) for tag, recs in groups) + dials
    with open(ESP, "wb") as f:
        f.write(data)
    # the SEQ file: a start-game-enabled quest with dialogue needs one, or its lines never show (Frustrated Wives' too)
    os.makedirs(os.path.dirname(SEQ), exist_ok=True)
    with open(SEQ, "wb") as f:
        f.write(struct.pack("<I", OWN | QUEST))

    h = f"""// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
// version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License (LICENSE.txt)
// for more details.
//
// You should have received a copy of the GNU General Public License along with this program. If not, see
// <https://www.gnu.org/licenses/>.
#pragma once
// Generated by tools/make_esp.py - keep in sync with Hearthlord.esp.

namespace EspIds
{{
	inline constexpr const char*   kPlugin = "Hearthlord.esp";
	inline constexpr RE::FormID    kLinkKeyword = 0x{LINK_KW:03X};     // KYWD TLHomelessLink: the street a homeless NPC is linked to
	inline constexpr RE::FormID    kEvictedFaction = 0x{FACTION:03X};  // FACT TLEvictedFaction: rank 0, kicked out
	inline constexpr RE::FormID    kHomelessPackage = 0x{PACKAGE:03X}; // PACK TLHomelessSandbox: round the linked street
	inline constexpr RE::FormID    kHomelessQuest = 0x{QUEST:03X};     // QUST TLHomelessQuest: its aliases carry the sandbox
	inline constexpr std::uint32_t kHomelessSlots = {SLOTS};             // (its aliases: 0 .. {SLOTS - 1})
	inline constexpr RE::FormID    kOverdueFaction = 0x{OVERDUE:03X};  // FACT TLOverdueFaction: the line below is offered to them
	inline constexpr RE::FormID    kPayInKindInfo = 0x{LINES[0][3]:03X};      // INFO: overdue, "You can pay your taxes in other ways." (goodbye)
	inline constexpr RE::FormID    kBuyBackInfo = 0x{LINES[1][3]:03X};        // INFO: kicked out, "Pay me <price> gold and you can go home." (goodbye)
	inline constexpr RE::FormID    kEarnBackInfo = 0x{LINES[2][3]:03X};       // INFO: kicked out, "You can earn your way back home in other ways." (goodbye)
	inline constexpr RE::FormID    kReturnPrice = 0x{RETURN_PRICE:03X};      // GLOB TLReturnPrice: the price above, for whoever's under the crosshair
	inline constexpr RE::FormID    kInKindOn = 0x{INKIND_ON:03X};            // GLOB TLInKindOn: 1 while paying in kind is offered
	inline constexpr RE::FormID    kFavorsWomen = 0x{FAVORS_F:03X};          // GLOB TLFavorsWomen: 1 while women offer sexual favors
	inline constexpr RE::FormID    kFavorsMen = 0x{FAVORS_M:03X};            // GLOB TLFavorsMen: 1 while men offer sexual favors
	inline constexpr RE::FormID    kEscortFaction = 0x{ESCORT:03X};          // FACT TLEscortFaction: following you to a spot
	inline constexpr RE::FormID    kMovedFaction = 0x{MOVED:03X};            // FACT TLMovedFaction: moved into another house (nights there)
	inline constexpr RE::FormID    kInnLink = 0x{INN_KW:03X};                 // KYWD TLInnLink: a spot inside the inn (kicked out, nights there)
	inline constexpr RE::FormID    kInnFaction = 0x{INN:03X};                // FACT TLInnFaction: kicked out, a place at the inn tonight
	inline constexpr RE::FormID    kJailDealInfo = 0x{LINES[5][3]:03X};       // INFO: in jail, "I can get you out of here. For a price." (goodbye)
	inline constexpr RE::FormID    kEscortQuest = 0x{ESCORT_QUEST:03X};      // QUST TLEscortQuest: its one alias carries the follow
	inline constexpr RE::FormID    kSpotInfo = 0x{LINES[3][3]:03X};           // INFO: following, "I think this spot is good enough." (goodbye)
	inline constexpr RE::FormID    kNeverMindInfo = 0x{LINES[4][3]:03X};      // INFO: following, "Never mind. Go on your way." (goodbye)
}}
"""
    with open(HEADER, "w", newline="\n") as f:
        f.write(h)
    print(f"Hearthlord.esp: {len(data)} bytes, {nrec} records; SEQ/Hearthlord.seq; src/EspIds.h")


if __name__ == "__main__":
    build()
