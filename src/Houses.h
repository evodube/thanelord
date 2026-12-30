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
// The houses of the holds where you're Thane: who lives in each, the weekly tax you set on it, what the household can
// pay, and what it owes when it can't. On tax day (Loredas by default, from 8 in the morning) every taxed house in a
// hold where you're Thane pays: as much as it can, the rest written down as arrears, paid off from what's left over in
// later weeks (or forgiven). You can kick a resident out: they're homeless in their own town from then on (the
// homeless quest's alias sandbox round the town's centre) until you let them back in.
//
//   - A house: an interior cell whose location is a dwelling, a shop, a farm or an inn (not a castle, a temple, a
//     barracks, a jail, a guild hall, nor a player home), in one of the nine holds, with someone living there.
//   - Who lives there: whoever owns the cell (an NPC, or a family faction's members), and whoever the game places there
//     (their editor location is the house's own); at an inn, only its keeper and staff (its lodgers are homeless).
//   - What a household can pay a week: each grown-up living there earns by what they wear (their outfit's worth) and
//     more if they keep a shop; children and those kicked out earn nothing for it.
//
// Everything here runs on the game's thread (an SKSE task), apart from Cached() and Queue().
#pragma once

namespace Houses
{
	void Install();       // at plugin load: the co-save
	bool OnDataLoaded();  // the forms (Hearthlord.esp's and Skyrim.esm's); false: Hearthlord does nothing
	void OnGameLoaded();  // a save loaded or a new game started
	void Tick();          // every couple of seconds: where you're Thane, tax day, evictions waiting on the quest

	struct Resident
	{
		RE::FormID  id = 0;
		std::string name;
		std::string role;       // "Merchant", "Child", their class ("Citizen")
		bool        female = false;
		bool        child = false;
		bool        evicted = false;  // kicked out: homeless in town
		bool        home = false;     // in the house right now
		bool        canEvict = false;
		std::string why;        // why they can't be kicked out ("Busy with <quest>", "A child", "Following you")
		int         income = 0; // gold a week toward the household's taxes
		bool        overdue = false;  // a grown-up of a household that owes back taxes (offered the pay-in-kind line)
		int         back = 0;   // kicked out: the gold they'd pay you to go home (double what's owed, or the weekly tax)
		bool        jailed = false; // in the hold's jail for the household's debts
		std::string inn;            // kicked out: the inn they spend their nights at ("": the street)
		bool        orphan = false; // a child with no family of their own (may move to any hold)
		float       jailLeft = 0;   // jailed: game days left
		bool        moved = false;  // moved in here by you
		std::string from;           // moved: the house they came from (their own)
	};

	struct House
	{
		RE::FormID            cell = 0;
		int                   hold = -1;
		int                   kind = 0;  // 0 a house, 1 a shop, 2 a farm
		std::string           name;
		std::string           orig;             // its own name (renamed: the one the game gave it)
		bool                  renamed = false;
		int                   tax = 0;          // gold a week
		bool                  taxSet = false;   // set by you (false: the default tax)
		int                   means = 0;        // gold a week they can pay
		int                   arrears = 0;      // owed from weeks they couldn't pay
		int                   paid = 0;         // paid to you so far
		int                   lastPaid = -1;    // last tax day: paid (-1: no tax day yet)
		int                   lastDue = 0;      // last tax day: what was due
		int                   athome = 0;       // grown-ups still living there
		int                   prepaid = 0;      // tax days already paid in kind (the next one is free)
		bool                  owned = false;    // bought: the Jarl keeps less of its taxes
		int                   price = 0;        // what it costs to buy
		int                   behind = 0;       // tax days in a row they've ended owing
		int                   mood = 0;         // the household's mood toward you (-100 to 100)
		int                   ahead = 0;        // tax days paid ahead in gold
		std::string           area;             // the part of the hold it's in: its town (and district), or the outskirts
		std::uint64_t         areaKey = 0;      // (0: the outskirts)
		int                   areaOrder = 3;    // 0 the main town (a city: its shops), 1 its homes, 2 its outskirts, 3 another town
		std::vector<Resident> residents;
	};

	struct Standing  // how a hold sees you
	{
		int  jarl = 0;           // the Jarl's standing, -100 to 100
		bool warned = false;     // the steward has warned you
		bool revoked = false;    // your right to tax the hold taken back (until it's 40 or more again)
		int  share = 75;         // the Jarl's share now (a house you haven't bought)
		int  shareOwned = 25;    // ... and one you have
		std::vector<std::pair<std::string, int>> towns;  // each town's opinion
	};

	struct HoldRow
	{
		int         i = 0;
		bool        thane = false;
		std::string title;
		std::string jarl;
		Standing    stand;
	};

	struct Line  // the account: a tax day's take from a house
	{
		float       day = 0.0f;  // game days
		std::string house;
		int         hold = -1;
		int         paid = 0;
		int         shortBy = 0;  // what they couldn't pay
		bool        kind = false; // paid in kind (no gold)
		int         jarl = 0;     // the Jarl's share of it (a house you haven't bought)
		int         note = 0;     // 0 taxes, 1 a fine, 2 jailed (owed: shortBy), 3 the housecarl's rounds, 4 paid ahead, 5 a gift
	};

	struct OtherHome  // someone you handed over to another mod's home: Hearthlord steps aside
	{
		RE::FormID  id = 0;
		std::string name;
		int         hold = -1;
		bool        child = false;
		bool        female = false;
		std::string now;    // where they are now (the cell, the place)
		std::string was;    // what Hearthlord had for them: the house they were moved into or kicked out of
	};

	struct View
	{
		bool                 ready = false;
		std::vector<HoldRow> holds;
		std::vector<House>   houses;  // in the holds where you're Thane
		std::vector<Line>    account; // newest first
		float                daysToTaxDay = 0.0f;
		float                now = 0.0f;  // game days
		int                  collected = 0;  // all the taxes paid you in this playthrough
		int                  homeless = 0;   // kicked out, all told
		int                  slotsFree = 0;  // more that can be kicked out (the homeless quest's aliases)
		bool                 uninstalled = false;  // ready to be removed: everything put back, Hearthlord idle
		std::vector<OtherHome> others; // homes from other mods
	};

	struct Candidate  // someone who could move into a house
	{
		RE::FormID  id = 0;
		std::string name;
		bool        child = false;
		bool        female = false;
		int         kind = 0;    // 0 kicked out (of `from`), 1 townsfolk with no house of their own, 2 living at an inn, 3 a follower, 4 an orphan (from: where)
		std::string from;
		RE::FormID  fromCell = 0;
	};



	View Snapshot();            // game thread: everything the ledger shows (the residents counted afresh now and then)
	View Cached();              // any thread: the last snapshot (for the SKSE Menu Framework page)
	void Refresh();             // game thread: that snapshot made again now
	bool EspOk();               // Hearthlord.esp is enabled and up to date (else no kicking out, no dialogue lines)

	// A door the player's looking at: the house behind it (or the one it's the way out of). 0, with why (translated), if
	// it isn't a house Hearthlord keeps, or not in a hold where you're Thane
	RE::FormID HouseAtDoor(RE::TESObjectREFR* a_door, std::string& a_why);

	// From the ledger (game thread). a_msg: a word for the page or the corner of the screen
	void SetTax(RE::FormID a_cell, int a_gold);
	void SetTaxAll(int a_hold, int a_gold);  // every house in the hold
	void Forgive(RE::FormID a_cell, std::string& a_msg);
	bool Evict(RE::FormID a_cell, RE::FormID a_actor, std::string& a_msg);
	bool LetBack(RE::FormID a_cell, RE::FormID a_actor, std::string& a_msg);
	int  EvictAll(RE::FormID a_cell, std::string& a_msg);
	// Someone living in a_from moves into a_to (a house in a hold where you're Thane): they live there from then on, and
	// pay its taxes. Into their own house again: SendHome
	bool MoveTo(RE::FormID a_from, RE::FormID a_actor, RE::FormID a_to, std::string& a_msg);
	bool SendHome(RE::FormID a_actor, std::string& a_msg);  // someone moved goes back to their own house
	bool Buy(RE::FormID a_cell, std::string& a_msg);        // buy the house: more of its taxes yours from then on
	bool LetOut(RE::FormID a_actor, std::string& a_msg);    // out of jail early (home again, the debt still served)
	std::vector<Candidate> Tenants(RE::FormID a_cell);      // who could move into it (its hold's kicked out and homeless)
	std::vector<Candidate> People(int a_hold);              // a hold's people without a house of their own (and the orphans)
	bool                   HandOver(RE::FormID a_actor, std::string& a_msg);  // someone moved or kicked out: another mod gives them a home now
	bool                   TakeBack(RE::FormID a_actor, std::string& a_msg);  // back to Hearthlord's home for them
	Standing  StandingOf(int a_hold);
	// Before removing Hearthlord from a save: everyone home (out of jail, the streets and other houses), no one following
	// you, the beds, doors and names given back; then Hearthlord stays idle until Resume. a_msg says what's left
	void PrepareUninstall(std::string& a_msg);
	void Resume(std::string& a_msg);
	// A house's name (in the rolls, and in the game: its doors, "Entering ..."); empty: its own name again
	void Rename(RE::FormID a_cell, std::string a_name, std::string& a_msg);
	// A tenant of an overdue household settles it in kind: an OStim scene with you, and once it's over what they owe
	// is forgiven and the next tax day is paid. From the dialogue line (Hearthlord.esp's info, said): false (a_msg why)
	// if it can't start
	bool PayInKind(RE::FormID a_actor, std::string& a_msg);
	void CollectNow();          // testing: tax day now (tax days unchanged)

	// From any thread: done on the game's thread
	void Queue(std::function<void()> a_fn);
	void Say(const std::string& a_text);  // game thread: a word in the corner of the screen
}

// Testing (only in builds made for testing): Thane of every hold at once, by the game's own thane flag for each
// hold's ruling Jarl (no housecarl, weapon or quest), or (a_on false) those titles taken back. Kept in the co-save.
namespace Houses::Test
{
	void Thane(bool a_on);
	bool Any();  // some titles are the test's
}
