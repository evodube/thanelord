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
// Where you're Thane, as Thane Stipend tells it: the game's own flags, the ones the guards check before pardoning a
// Thane's bounty (FavorJarlsMakeFriendsScript.<Hold>ImpGetOutofJail / <Hold>SonsGetOutofJail, 1 or 2 once named
// Thane). Which one counts follows the Jarl ruling the hold (GovRuling): replaced by the other side's Jarl in the civil
// war or at Season Unending, you're no longer their Thane until the new Jarl names you Thane too.
#include "Holds.h"
#include "Lang.h"

namespace Holds
{
	namespace
	{
		RE::TESQuest*                            g_favor = nullptr;
		RE::TESFaction*                          g_govRuling = nullptr;
		std::array<RE::BGSLocation*, kCount>     g_loc{};

		RE::Actor* JarlRef(const Jarl& a_jarl)
		{
			auto* f = a_jarl.ref ? RE::TESForm::LookupByID(a_jarl.ref) : nullptr;
			return f ? f->As<RE::Actor>() : nullptr;
		}

		// An actor's rank in a faction as it stands now: its own changes before its base record's. -2: never in it.
		int RankIn(RE::Actor* a, RE::TESFaction* a_faction)
		{
			if (!a || !a_faction) {
				return -2;
			}
			if (auto* changes = a->extraList.GetByType<RE::ExtraFactionChanges>()) {
				for (auto& c : changes->factionChanges) {
					if (c.faction == a_faction) {
						return c.rank;
					}
				}
			}
			if (auto* base = a->GetActorBase()) {
				for (auto& f : base->factions) {
					if (f.faction == a_faction) {
						return f.rank;
					}
				}
			}
			return -2;
		}

		int RulingSide(const Hold& h)
		{
			if (!h.sons.ref) {
				return 0;
			}
			const bool imp = RankIn(JarlRef(h.imp), g_govRuling) >= 0;
			const bool sons = RankIn(JarlRef(h.sons), g_govRuling) >= 0;
			return imp == sons ? -1 : (imp ? 0 : 1);
		}

		class ThaneFlags
		{
		public:
			ThaneFlags()
			{
				auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
				auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
				if (!g_favor || !policy) {
					return;
				}
				const auto handle = policy->GetHandleForObject(RE::TESQuest::FORMTYPE, g_favor);
				if (handle != policy->EmptyHandle()) {
					vm->FindBoundObject(handle, "FavorJarlsMakeFriendsScript", _obj);
				}
			}

			[[nodiscard]] bool ok() const { return static_cast<bool>(_obj); }

			int Get(const char* a_prop) const
			{
				if (!_obj) {
					return 0;
				}
				const RE::BSScript::Variable* v = _obj->GetProperty(a_prop);
				if (!v) {
					v = _obj->GetVariable(fmt::format("::{}_var", a_prop).c_str());
				}
				return v && v->IsInt() ? v->GetSInt() : 0;
			}

		private:
			RE::BSTSmartPointer<RE::BSScript::Object> _obj;
		};

		// the top of a location's line below Tamriel: the hold (a location with no parent is Tamriel itself)
		RE::BGSLocation* HoldAbove(RE::BGSLocation* a_loc)
		{
			static auto* holdKw = RE::TESForm::LookupByEditorID<RE::BGSKeyword>("LocTypeHold");
			for (auto* l = a_loc; l; l = l->parentLoc) {
				if (holdKw && l->HasKeyword(holdKw)) {
					return l;
				}
				if (l->parentLoc && !l->parentLoc->parentLoc) {
					return l;  // (just under Tamriel)
				}
			}
			return nullptr;
		}
	}

	bool Init()
	{
		g_favor = RE::TESForm::LookupByID<RE::TESQuest>(kFavorJarlsMakeFriends);
		g_govRuling = RE::TESForm::LookupByID<RE::TESFaction>(kGovRuling);
		for (std::size_t i = 0; i < kCount; ++i) {
			for (const auto* j : { &kHolds[i].imp, &kHolds[i].sons }) {
				auto* a = JarlRef(*j);
				if (auto* hold = a ? HoldAbove(a->GetEditorLocation()) : nullptr; hold && !g_loc[i]) {
					g_loc[i] = hold;
				}
			}
			if (g_loc[i]) {
				spdlog::info("{}: its location {:08X} ({})", kHolds[i].title, g_loc[i]->GetFormID(), g_loc[i]->GetName());
			} else {
				spdlog::warn("{}: its location not found (its Jarls' editor locations): its houses can't be told apart", kHolds[i].title);
			}
		}
		return g_favor && g_govRuling;
	}

	std::array<Now, kCount> Check()
	{
		std::array<Now, kCount> out{};
		const ThaneFlags        flags;
		if (!flags.ok()) {
			static bool warned = false;
			if (!warned) {
				spdlog::error("FavorJarlsMakeFriendsScript isn't bound to FavorJarlsMakeFriends: can't tell where you're Thane");
				warned = true;
			}
			return out;
		}
		for (std::size_t i = 0; i < kCount; ++i) {
			const auto& h = kHolds[i];
			const bool  imp = flags.Get(h.impFlag) > 0;
			const bool  sons = flags.Get(h.sonsFlag) > 0;
			auto&       r = out[i];
			switch (RulingSide(h)) {
			case 0:
				r.thane = h.sons.ref ? imp : (imp || sons);  // (Haafingar's only Jarl sets its Sons flag)
				r.side = 0;
				break;
			case 1:
				r.thane = sons;
				r.side = 1;
				break;
			default:
				r.thane = imp || sons;
				r.side = (!imp && sons) ? 1 : 0;
				break;
			}
		}
		return out;
	}

	RE::BGSLocation* Location(std::size_t a_hold) { return a_hold < kCount ? g_loc[a_hold] : nullptr; }

	int HoldOf(RE::BGSLocation* a_loc)
	{
		for (auto* l = a_loc; l; l = l->parentLoc) {
			for (std::size_t i = 0; i < kCount; ++i) {
				if (g_loc[i] && g_loc[i] == l) {
					return static_cast<int>(i);
				}
			}
		}
		return -1;
	}

	std::string Title(std::size_t a_hold) { return Lang::T(fmt::format("hold.{}.title", kHolds[a_hold].key)); }
	std::string Name(std::size_t a_hold) { return Lang::T(fmt::format("hold.{}.name", kHolds[a_hold].key)); }
	std::string JarlName(std::size_t a_hold, int a_side)
	{
		const auto& h = kHolds[a_hold];
		return Lang::T(fmt::format("jarl.{}", a_side == 1 && h.sons.ref ? h.sons.key : h.imp.key));
	}
}
