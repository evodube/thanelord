// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
//
// The ledger: an HTML page drawn by Magelight UI (an optional SKSE plugin, Data\SKSE\Plugins\Magelight.dll), in
// Hearthshop's ledger style. The page is Data\Magelight\Hearthlord\views\ledger\index.html: it gets the holds, their
// houses and residents as JSON (window.tlState) and answers with what to do (set a tax, kick someone out...). Without
// Magelight the same is in SKSE Menu Framework > Hearthlord, and the key gives a word in the corner instead.
#pragma once

namespace WebUi
{
	void Startup();    // kDataLoaded: finds Magelight, makes the page (hidden until wanted)
	bool Available();  // Magelight is there and the page loaded
	bool IsOpen();     // open, or opening
	// at that house's page, or that hold's (0, -1: as it was); a_note: a word shown once it's open
	void Open(RE::FormID a_house = 0, int a_hold = -1, const std::string& a_note = {});
	void Close();
	void Tick();       // game thread, often while it's open: what the page shows, what it asked for
}
