// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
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
//
// Settings: Data\SKSE\Plugins\Hearthlord.ini, changed live from the ledger's Settings page or SKSE Menu Framework, and
// saved as they change.
#pragma once

namespace Config
{
	struct Settings
	{
		// [General]
		std::string language;     // the ledger's and messages' language (Translations\<language>.txt); "": the game's
		int         key = 0x40;   // F6: at a door, that house's page of the ledger; anywhere else, the ledger
		bool thaneByCarl = false;  // a hold's housecarl given to you counts as being its Thane (for mods that make you Thane their way)
		// [Taxes]
		int  taxDay = 6;          // the day of the week taxes are collected (from 8 in the morning): 0 Sundas ... 6 Loredas
		int  backPayWeeks = 4;    // most tax days collected at once for those missed while away (sleeping, waiting, a long trip)
		int  maxTax = 300;        // the most a house can be taxed a week (the ledger's slider)
		int  defaultTax = 0;      // a house's weekly tax until you set one (0: untaxed until you set it)
		bool inKind = true;       // overdue tenants can pay in kind (an OStim scene with you, from a line in dialogue), with OStim Standalone
		bool manualScenes = true; // in-kind scenes run with OStim's auto mode off: you pick the scenes yourself
		int  favorsWith = 0;      // sexual favors with: 0 both, 1 women only, 2 men only
		int  sceneMod = 0;        // the scenes' framework: 0 OStim Standalone, 1 SexLab (one not installed: the other)
		int  jarlShare = 75;      // percent of a house's taxes the Jarl keeps, until you buy the house
		int  ownedJarlShare = 25; // ... and once you've bought it
		int  buyPrice = 100;      // what houses cost to buy, percent of their worth
		// [Debts]
		int  jailWeeks = 4;       // weeks behind before the grown-ups of a household go to jail (0: never). On a quest: a fine
		int  jailDays = 3;        // days they spend in jail; then home, the debt served
		int  finePercent = 50;    // the fine on top of the debt, for those who can't be jailed (on a quest, following you)
		bool standing = true;       // rewards and consequences: the Jarl's standing, the towns' opinion, the households' moods
		int  innBeds = 4;           // those kicked out spend evenings and nights at their town's inn, this many an inn (0: the street)
		// [Interface]
		int  uiScale = 90;        // the rolls' size, percent of the screen they'd fill (70-130)
		int  fontScale = 80;      // the rolls' text size, percent (60-150)
		int  scrollSpeed = 200;   // the mouse wheel in Tenants, percent of a browser's usual step (50-500)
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
	const std::map<int, const char*>& Keys();  // every key that can be bound: scan code -> name
}
