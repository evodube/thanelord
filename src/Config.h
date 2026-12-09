// Thane Lord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
//
// Settings: Data\SKSE\Plugins\ThaneLord.ini, changed live from the ledger's Settings page or SKSE Menu Framework, and
// saved as they change.
#pragma once

namespace Config
{
	struct Settings
	{
		// [General]
		std::string language;     // the ledger's and messages' language (Translations\<language>.txt); "": the game's
		int         key = 0x40;   // F6: at a door, that house's page of the ledger; anywhere else, the ledger
		// [Taxes]
		int  taxDay = 6;          // the day of the week taxes are collected (from 8 in the morning): 0 Sundas ... 6 Loredas
		int  backPayWeeks = 4;    // most tax days collected at once for those missed while away (sleeping, waiting, a long trip)
		int  maxTax = 300;        // the most a house can be taxed a week (the ledger's slider)
		int  defaultTax = 0;      // a house's weekly tax until you set one (0: untaxed until you set it)
		bool inKind = true;       // overdue tenants can pay in kind (an OStim scene with you, from a line in dialogue), with OStim Standalone
		bool manualScenes = true; // in-kind scenes run with OStim's auto mode off: you pick the scenes yourself
		// [Interface]
		int  uiScale = 90;        // the rolls' size, percent of the screen they'd fill (70-130)
		int  fontScale = 80;      // the rolls' text size, percent (60-150)
		// [Messages]
		bool msgCollected = true; // "Taxes from Whiterun: 140 gold (2 households behind)."
	};

	inline constexpr std::array<const char*, 7> kDays{ "Sundas", "Morndas", "Tirdas", "Middas", "Turdas", "Fredas", "Loredas" };
	inline constexpr float kTaxHour = 8.0f;  // tax days begin at 8 in the morning

	void            Load();
	void            Save();
	const Settings& Get();
	Settings&       Edit();  // (then Save)

	// keys (DirectInput scan codes, as the game numbers them)
	const char* KeyName(int a_scan);  // "F6"; "Unbound" (translated) for 0
	void        ResetKeyPoll();       // before waiting for a key to bind
	int         PollKeyPress();       // a key pressed since the last poll (its scan code), else -1
}
