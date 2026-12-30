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
// The nine holds, their Jarls and the game's thane flags (the same table as Thane Stipend's).
#pragma once

namespace Holds
{
	// Skyrim.esm
	inline constexpr RE::FormID kFavorJarlsMakeFriends = 0x087E24;  // FavorJarlsMakeFriendsScript: the thane flags
	inline constexpr RE::FormID kGovRuling = 0x03662A;              // the court that rules its hold right now
	inline constexpr RE::FormID kGold = 0x00000F;                   // Gold001
	inline constexpr RE::FormID kPlayerRef = 0x000014;

	struct Jarl
	{
		const char* key;   // Translations: jarl.<key>
		RE::FormID  ref;   // Skyrim.esm: the Jarl's reference
	};

	struct Hold
	{
		const char* key;       // the co-save; Translations: hold.<key>.name / .title
		const char* title;     // English, for the log
		const char* impFlag;   // FavorJarlsMakeFriendsScript property: Thane under the Imperial-side Jarl
		const char* sonsFlag;  // ... under the Stormcloak-side Jarl
		Jarl        imp;
		Jarl        sons;      // ref 0: the hold has only the one Jarl
	};

	inline constexpr std::size_t kCount = 9;
	inline constexpr std::array<Hold, kCount> kHolds{ {
		{ "Whiterun", "Whiterun Hold", "WhiterunImpGetOutofJail", "WhiterunSonsGetOutofJail", { "Balgruuf", 0x01A677 }, { "Vignar", 0x01A6A1 } },
		{ "Haafingar", "Haafingar", "HaafingarImpGetOutofJail", "HaafingarSonsGetOutofJail", { "Elisif", 0x0198C1 }, { "", 0 } },
		{ "Eastmarch", "Eastmarch", "EastmarchImpGetOutofJail", "EastmarchSonsGetOutofJail", { "Brunwulf", 0x01B117 }, { "Ulfric", 0x01B131 } },
		{ "Rift", "The Rift", "RiftImpGetOutofJail", "RiftSonsGetOutofJail", { "Maven", 0x019DD1 }, { "Laila", 0x019DEA } },
		{ "Reach", "The Reach", "ReachImpGetOutofJail", "ReachSonsGetOutofJail", { "Igmund", 0x019903 }, { "Thongvor", 0x0198E3 } },
		{ "Falkreath", "Falkreath Hold", "FalkreathImpGetOutofJail", "FalkreathSonsGetOutofJail", { "Siddgeir", 0x019822 }, { "Dengeir", 0x01981B } },
		{ "Hjaalmarch", "Hjaalmarch", "HjaalmarchImpGetOutofJail", "HjaalmarchSonsGetOutofJail", { "Idgrod", 0x01AA66 }, { "Sorli", 0x01AA57 } },
		{ "Pale", "The Pale", "PaleImpGetOutofJail", "PaleSonsGetOutofJail", { "Brina", 0x01A6B8 }, { "Skald", 0x01A6C0 } },
		{ "Winterhold", "Winterhold", "WinterholdImpGetOutofJail", "WinterholdSonsGetOutofJail", { "Kraldar", 0x01C190 }, { "Korir", 0x01C1B5 } },
	} };

	struct Now
	{
		bool thane = false;
		int  side = 0;  // the ruling Jarl: 0 the Imperial-side one (or the only one), 1 the Stormcloak-side one
	};

	bool                       Init();   // kDataLoaded: the forms (false: Hearthlord can't tell where you're Thane)
	std::array<Now, kCount>    Check();  // game thread: where you're Thane right now
	int RankIn(RE::Actor* a, RE::TESFaction* a_faction);  // an actor's rank in a faction in this save (-2: not in it)
	RE::BGSLocation*           Location(std::size_t a_hold);  // the hold's own location (from its Jarl's), or null
	int                        HoldOf(RE::BGSLocation* a_loc);  // which hold a location is in (-1: none of the nine)
	std::string                Title(std::size_t a_hold);  // "Whiterun Hold" (the player's language)
	std::string                Name(std::size_t a_hold);   // "Whiterun" (in messages)
	std::string                JarlName(std::size_t a_hold, int a_side);
}
