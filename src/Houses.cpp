// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
#include <random>
#include "Houses.h"
#include "Config.h"
#include "EspIds.h"
#include "Holds.h"
#include "InKind.h"
#include "Portraits.h"
#include "Lang.h"

namespace Houses
{
	namespace
	{
		constexpr std::uint32_t kCosaveId = 'HLRD';
		constexpr std::uint32_t kRecTaxDay = 'TDAY';
		constexpr std::uint32_t kRecHouse = 'HOUS';
		constexpr std::uint32_t kRecAccount = 'ACCT';
		constexpr std::uint32_t kRecTest = 'TEST';
		constexpr std::uint32_t kRecKind = 'KIND';  // tax days paid in kind ahead, by house
		constexpr std::uint32_t kRecName = 'NAME';  // the names you gave houses
		constexpr std::uint32_t kRecMove = 'MOVE';  // who you moved into another house
		constexpr std::uint32_t kRecOwned = 'OWND'; // the houses you bought
		constexpr std::uint32_t kRecBehind = 'BHND';// tax days behind in a row, by house
		constexpr std::uint32_t kRecJail = 'JAIL';  // who's in jail for their household's debts
		constexpr std::uint32_t kRecClaims = 'CLAM';// beds and doors given to those moved in (and what they had before)
		constexpr std::uint32_t kRecCollect = 'COLL';// the holds whose housecarl collects back taxes
		constexpr std::uint32_t kRecMood = 'MOOD';  // each household's mood, and tax days paid ahead
		constexpr std::uint32_t kRecUninstall = 'UNIN'; // ready to be removed (idle)
		constexpr std::uint32_t kRecRepute = 'REPU';// the Jarls' standing, warnings and revoked rights, the towns' opinions
		constexpr std::uint32_t kRecHand = 'HAND';
		constexpr std::uint32_t kRecJarls = 'JSID';  // which Jarl each hold's standing is with  // those you handed over to another mod's home
		constexpr std::uint32_t kCosaveVersion = 1;
		constexpr std::size_t   kAccountLines = 120;
		constexpr int           kFactionHouseCap = 10;  // a faction owning a house with more members than this isn't a family

		// ---------------------------------------------------------------- what's kept (the co-save)
		struct State
		{
			int                  tax = -1;      // -1: not set (the default tax)
			int                  arrears = 0;
			int                  paid = 0;
			int                  lastPaid = -1;
			int                  lastDue = 0;
			RE::FormID           door = 0;      // the door to the street you last looked at it through
			int                  prepaid = 0;   // tax days paid in kind ahead (0 or 1)
			std::set<RE::FormID> evicted;       // kicked out (and not let back in)
			int                  behind = 0;    // tax days in a row they've ended owing something
			int                  mood = 0;      // the household's mood toward you, -100 (resentful) to 100 (content)
			int                  ahead = 0;     // tax days already paid in gold, ahead (a content household)
		};

		std::set<RE::FormID> g_owned;  // the houses you bought: the Jarl keeps less of their taxes

		// in the hold's jail for the household's debts, until a game day
		struct Jail
		{
			RE::FormID cell = 0;     // their household
			float      until = 0.0f; // game days
			bool       placed = false; // taken there (once; after that they're only linked to it)
		};
		std::map<RE::FormID, Jail> g_jail;  // by the actor

		// moved into another house: where they lived (their own home) and where they live now. Kept apart from those
		// kicked out; kicked out of the new house, they're homeless in its town (and let back in, back to the new one)
		struct Move
		{
			RE::FormID from = 0;
			RE::FormID to = 0;
		};
		std::map<RE::FormID, Move>        g_moves;  // by the actor
		std::map<RE::FormID, std::string> g_names;  // the name you gave a house, by its cell

		// A bed (and, in a house nobody else lives in, its doors) given to someone moved in: the owner it had of its own
		// (0: none, the house's), who has it now. Given back (back) once it's in memory again
		struct Claim
		{
			RE::FormID owner = 0;
			RE::FormID by = 0;
			RE::FormID cell = 0;
			bool       door = false;
			bool       back = false;
		};
		std::map<RE::FormID, Claim> g_claims;  // by the ref

		void GiveBack(RE::FormID a_actor)
		{
			for (auto& [ref, c] : g_claims) {
				if (c.by == a_actor) {
					c.back = true;
				}
			}
		}

		std::array<bool, Holds::kCount> g_collect{};  // the holds whose housecarl collects back taxes on tax day
		bool g_uninstalled = false;  // ready to be removed: everything put back, Hearthlord idle

		// Handed over (Hand over on their card): someone you moved or kicked out whom another mod gives a home now (a
		// follower framework's set home, a spouse mod). Hearthlord steps aside till you take them back: no household
		// counts them, and Hearthlord's nights (the new house, the street, the inn) stop; they're on their hold's Other
		// homes tab. Their move or their kicking out is kept, to go back to
		struct Other
		{
			int        hold = -1;
			RE::FormID was = 0;   // the house Hearthlord had them in (moved into, kicked out of)
			int        kind = 1;  // 1 moved there, 2 kicked out of it
		};
		std::map<RE::FormID, Other> g_others;

		std::mutex                            g_mtx;     // g_cached (the menu reads it)
		std::map<RE::FormID, State>           g_state;   // by the house's cell
		std::vector<Line>                     g_account; // oldest first
		float                                 g_nextTax = -1.0f;
		int                                   g_collected = 0;
		std::uint32_t                         g_testMask = 0;  // thane flags set by the test button: bit hold * 2 + side
		std::array<Holds::Now, Holds::kCount> g_now{};
		View                                  g_cached;
		std::atomic<std::int64_t>             g_cacheAsked{ 0 };  // when the menu last read g_cached (steady clock)
		std::atomic<bool>                     g_inGame{ false };
		bool                                  g_ready = false;
		bool                                  g_espOk = false;  // Hearthlord.esp's forms were all found

		// ---------------------------------------------------------------- the forms
		RE::TESBoundObject*        g_gold = nullptr;
		RE::BGSKeyword*            g_link = nullptr;      // Hearthlord.esp: the linked ref the homeless sandbox round
		RE::TESFaction*            g_evictedFaction = nullptr;
		RE::TESFaction*            g_movedFaction = nullptr;  // moved into another house: nights there (TLNewHomeSleep / Evening)
		RE::TESFaction*            g_innFaction = nullptr;    // kicked out with a place at the inn (TLInnSleep / Evening)
		RE::BGSKeyword*            g_innLink = nullptr;       // ... linked by it to a spot inside the inn
		std::map<RE::FormID, RE::FormID> g_atInn;             // who has a place at an inn (by the actor: the inn's cell)

		// out of the inn (back home, moved, jailed, following you)
		void LeaveInn(RE::Actor* a)
		{
			if (!a) {
				return;
			}
			if (g_innFaction && a->IsInFaction(g_innFaction)) {
				a->RemoveFromFaction(g_innFaction);
			}
			if (g_innLink && a->extraList.GetLinkedRef(g_innLink)) {
				a->extraList.SetLinkedRef(nullptr, g_innLink);
			}
			g_atInn.erase(a->GetFormID());
		}
		RE::TESQuest*              g_quest = nullptr;     // the homeless quest: its aliases carry the sandbox
		RE::BGSLocationRefType*    g_centre = nullptr;    // LocationCenterMarker
		std::vector<RE::BGSKeyword*> g_kwHouse, g_kwShop, g_kwFarm, g_kwNot, g_kwSettled, g_kwInn, g_kwTown, g_kwCity;

		// Hearthlord.esp's forms: the plugin's load-order prefix, found from a form of ours the game loaded (as Hearthshop
		// does), because on 1.5.97 light plugins load through Backported ESL Support, whose numbering CommonLib's lookup
		// by plugin name doesn't follow. The header's numbering is only the last try
		std::optional<RE::FormID> g_prefix;

		RE::FormID FindPrefix()
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh) {
				return 0;
			}
			for (auto* f : dh->GetFormArray<RE::TESFaction>()) {
				auto* file = f ? f->GetFile(0) : nullptr;
				if (!file || _stricmp(std::string(file->GetFilename()).c_str(), EspIds::kPlugin) != 0) {
					continue;
				}
				const RE::FormID id = f->GetFormID();
				const RE::FormID prefix = (id >> 24) == 0xFE ? (id & 0xFFFFF000) : (id & 0xFF000000);
				spdlog::info("{} found: its forms are {:08X} and up (from {:08X})", EspIds::kPlugin, prefix, id);
				return prefix;
			}
			const RE::FormID viaLookup = dh->LookupFormID(EspIds::kEvictedFaction, EspIds::kPlugin);
			if (viaLookup) {
				return (viaLookup >> 24) == 0xFE ? (viaLookup & 0xFFFFF000) : (viaLookup & 0xFF000000);
			}
			return 0;
		}

		RE::FormID Ours(RE::FormID a_local)
		{
			if (!g_prefix) {
				g_prefix = FindPrefix();
			}
			return *g_prefix && a_local ? (*g_prefix | (a_local & 0xFFF)) : 0;
		}

		RE::TESForm* Local(RE::FormID a_id)
		{
			const auto id = Ours(a_id);
			return id ? RE::TESForm::LookupByID(id) : nullptr;
		}

		std::vector<RE::BGSKeyword*> Keywords(std::initializer_list<const char*> a_edids)
		{
			std::vector<RE::BGSKeyword*> out;
			for (const auto* e : a_edids) {
				if (auto* k = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(e)) {
					out.push_back(k);
				} else {
					spdlog::info("Keyword {} not found", e);
				}
			}
			return out;
		}

		bool HasAny(RE::BGSLocation* a_loc, const std::vector<RE::BGSKeyword*>& a_kws)
		{
			return a_loc && std::ranges::any_of(a_kws, [&](auto* k) { return a_loc->HasKeyword(k); });
		}

		float GameDays()
		{
			auto* cal = RE::Calendar::GetSingleton();
			return cal ? cal->GetDaysPassed() : 0.0f;
		}

		float NextTaxDay(float a_now)
		{
			const auto day = static_cast<std::int64_t>(std::floor(a_now));
			const int  want = Config::Get().taxDay;
			for (std::int64_t d = day; d < day + 8; ++d) {
				const float at = static_cast<float>(d) + Config::kTaxHour / 24.0f;
				if (d % 7 == want && at > a_now) {
					return at;
				}
			}
			return a_now + 7.0f;
		}

		void Notify(const std::string& a_text)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm || a_text.empty()) {
				return;
			}
			auto*                                                    args = RE::MakeFunctionArguments(RE::BSFixedString(a_text));
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> cb;
			vm->DispatchStaticCall("Debug", "Notification", args, cb);
		}

		// ---------------------------------------------------------------- the houses (worked out once: cells don't change)
		struct Info
		{
			RE::TESObjectCELL* cell = nullptr;
			RE::BGSLocation*   loc = nullptr;
			bool               ownLoc = false;  // the location is the house's own (a dwelling's, a shop's), not its town's
			int                hold = -1;
			int                kind = 0;
		};
		std::vector<Info>                         g_catalog;
		std::array<RE::BGSLocation*, Holds::kCount> g_capital{};  // each hold's main town
		std::unordered_map<RE::FormID, std::size_t> g_byCell;
		bool                                      g_catalogued = false;

		// Why a cell isn't a house Hearthlord keeps ("" : it is one). a_info filled when it is
		// Where a house's front door opens: the location out of doors of the first load door in it (a mod's house
		// whose interior has no location of its own)
		RE::BGSLocation* DoorLocation(RE::TESObjectCELL* a_cell)
		{
			RE::BGSLocation* out = nullptr;
			a_cell->ForEachReference([&](RE::TESObjectREFR* r) {
				auto other = r ? r->extraList.GetTeleportLinkedDoor().get() : nullptr;
				if (!other) {
					return RE::BSContainer::ForEachResult::kContinue;
				}
				auto* cell = other->GetParentCell();
				if (cell && cell->IsInteriorCell()) {
					return RE::BSContainer::ForEachResult::kContinue;  // (a door to another room)
				}
				out = other->GetEditorLocation();
				if (!out && cell) {
					out = cell->GetLocation();
				}
				return out ? RE::BSContainer::ForEachResult::kStop : RE::BSContainer::ForEachResult::kContinue;
			});
			return out;
		}

		// in a town: the location, or one above it, a city, town, settlement or homestead
		bool InSettled(RE::BGSLocation* a_loc)
		{
			for (auto* l = a_loc; l; l = l->parentLoc) {
				if (HasAny(l, g_kwSettled)) {
					return true;
				}
			}
			return false;
		}

		std::string Judge(RE::TESObjectCELL* a_cell, Info& a_info)
		{
			if (!a_cell || !a_cell->IsInteriorCell()) {
				return Lang::T("why.notHouse");
			}
			auto*      loc = a_cell->GetLocation();
			auto*      owner = a_cell->GetOwner();
			const bool ownerNpc = owner && owner->Is(RE::FormType::NPC);
			const bool ownerFac = owner && owner->Is(RE::FormType::Faction);
			if (owner && owner->GetFormID() == 0x7) {  // (the player's own: Player NPC)
				return Lang::T("why.yours");
			}
			if (HasAny(loc, g_kwNot)) {
				return Lang::T("why.notHouse");
			}
			Info i;
			i.cell = a_cell;
			i.loc = loc;
			if (HasAny(loc, g_kwInn)) {
				i.kind = 3;  // (an inn: its keeper and staff live there and pay; its lodgers are only staying)
				i.ownLoc = true;
			} else if (HasAny(loc, g_kwShop)) {
				i.kind = 1;
				i.ownLoc = true;
			} else if (HasAny(loc, g_kwHouse)) {
				i.kind = 0;
				i.ownLoc = true;
			} else if (HasAny(loc, g_kwFarm)) {
				i.kind = 2;
				i.ownLoc = true;
			} else if ((ownerNpc || ownerFac) && HasAny(loc, g_kwSettled)) {
				i.kind = 0;  // (a house that shares its town's location: known by its owner)
			} else if ((ownerNpc || ownerFac) && loc && InSettled(loc)) {
				i.kind = 0;  // (a mod's house: a location of its own with no type, in a town; known by its owner)
				i.ownLoc = true;
			} else if ((ownerNpc || ownerFac) && !loc) {
				// a mod's house with no location at all: the town its front door opens into
				auto* out = DoorLocation(a_cell);
				if (!out || !InSettled(out) || HasAny(out, g_kwNot)) {
					return Lang::T("why.notHouse");
				}
				i.loc = out;
				i.kind = 0;
			} else {
				return Lang::T("why.notHouse");
			}
			i.hold = Holds::HoldOf(i.loc);
			if (i.hold < 0) {
				return Lang::T("why.noHold");
			}
			a_info = i;
			return {};
		}

		void Catalogue()
		{
			if (g_catalogued) {
				return;
			}
			g_catalogued = true;
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh) {
				return;
			}
			std::array<int, Holds::kCount> per{};
			for (auto* c : dh->interiorCells) {
				Info i;
				if (c && Judge(c, i).empty()) {
					g_byCell[c->GetFormID()] = g_catalog.size();
					g_catalog.push_back(i);
					++per[i.hold];
				}
			}
			std::string counts;
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				counts += fmt::format("{}{} {}", h ? ", " : "", Holds::kHolds[h].title, per[h]);
			}
			spdlog::info("Houses: {} interior cells that could be lived in ({})", g_catalog.size(), counts);
			// each hold's main town: its city (LocTypeCity), else the town with the most houses; and, in the log, where
			// every house sits (location > parent > ...), to see the game's areas
			std::array<std::map<RE::BGSLocation*, int>, Holds::kCount> towns;
			for (const auto& i : g_catalog) {
				std::string chain;
				for (auto* l = i.loc; l; l = l->parentLoc) {
					chain += fmt::format("{}{} [{:08X}]", chain.empty() ? "" : " > ", l->GetFullName() ? l->GetFullName() : "", l->GetFormID());
				}
				spdlog::info("  {} ({}): {}", i.cell->GetFullName() ? i.cell->GetFullName() : "", Holds::kHolds[i.hold].key, chain);
				for (auto* l = i.loc; l; l = l->parentLoc) {
					if (HasAny(l, g_kwTown)) {
						++towns[i.hold][l];
						break;
					}
				}
			}
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				RE::BGSLocation* best = nullptr;
				int              most = -1;
				for (auto& [l, n] : towns[h]) {
					const int score = n + (HasAny(l, g_kwCity) ? 10000 : 0);
					if (score > most) {
						best = l;
						most = score;
					}
				}
				g_capital[h] = best;
			}
		}

		// Which part of its hold a house is in: its town (and the district within it, when the game has one between
		// the house and the town), or, with no town of its own, the main town's outskirts. A city (Solitude, Whiterun,
		// Windhelm, Riften, Markarth) splits in two: its shops (and inn), and its homes (and any farm). order: 0 the
		// main town (its shops), 1 its homes, 2 its outskirts, 3 any other town
		struct Area
		{
			std::string   name;
			std::uint64_t key = 0;
			int           order = 3;
		};
		Area AreaOf(const Info& a_i)
		{
			RE::BGSLocation* town = nullptr;
			RE::BGSLocation* below = nullptr;
			for (auto* l = a_i.loc; l; below = l, l = l->parentLoc) {
				if (HasAny(l, g_kwTown)) {
					town = l;
					break;
				}
			}
			auto* capital = a_i.hold >= 0 ? g_capital[static_cast<std::size_t>(a_i.hold)] : nullptr;
			const auto nameOf = [](RE::BGSLocation* l) { return std::string(l && l->GetFullName() ? l->GetFullName() : ""); };
			if (!town) {
				return { Lang::F("area.outskirts", capital ? nameOf(capital) : Holds::Title(static_cast<std::size_t>(a_i.hold))), 0, 2 };
			}
			Area a{ nameOf(town), town->GetFormID(), town == capital ? 0 : 3 };
			// a district: a place between the house and its town that's no house, shop, farm or inn itself
			if (below && a_i.ownLoc && below != a_i.loc && !HasAny(below, g_kwSettled) && !HasAny(below, g_kwHouse) &&
				!HasAny(below, g_kwShop) && !HasAny(below, g_kwFarm) && !HasAny(below, g_kwInn) && !nameOf(below).empty() &&
				nameOf(below) != nameOf(town)) {  // (a part named as its town, Solitude's: the town itself)
				a.name = Lang::F("area.district", a.name, nameOf(below));
				a.key = below->GetFormID();
			} else if (HasAny(town, g_kwCity)) {
				const bool shop = a_i.kind == 1 || a_i.kind == 3;
				a.name = Lang::F(shop ? "area.shops" : "area.homes", a.name);
				a.key = (static_cast<std::uint64_t>(shop ? 1 : 2) << 32) | town->GetFormID();
				if (town == capital && !shop) {
					a.order = 1;
				}
			}
			return a;
		}

		const Info* InfoOf(RE::FormID a_cell)
		{
			Catalogue();
			const auto it = g_byCell.find(a_cell);
			return it == g_byCell.end() ? nullptr : &g_catalog[it->second];
		}

		// a renamed house's own names, kept to put back (the cell's, and its location's when it's the house's own)
		std::unordered_map<RE::FormID, std::pair<std::string, std::string>> g_orig;

		std::string OriginalName(const Info& a_i)
		{
			if (const auto it = g_orig.find(a_i.cell->GetFormID()); it != g_orig.end()) {
				return !it->second.first.empty() ? it->second.first : it->second.second;
			}
			const char* n = a_i.cell->GetFullName();
			if (n && *n) {
				return n;
			}
			if (a_i.ownLoc && a_i.loc && a_i.loc->GetFullName() && *a_i.loc->GetFullName()) {
				return a_i.loc->GetFullName();
			}
			return fmt::format("{:08X}", a_i.cell->GetFormID());
		}

		// the name you gave it, in the game too: the cell's (doors, the map) and its own location's ("Entering ...")
		void ApplyName(const Info& a_i)
		{
			const auto id = a_i.cell->GetFormID();
			const auto it = g_names.find(id);
			const auto o = g_orig.find(id);
			if (it == g_names.end()) {
				if (o != g_orig.end()) {
					a_i.cell->fullName = o->second.first.c_str();
					if (a_i.ownLoc && a_i.loc) {
						a_i.loc->fullName = o->second.second.c_str();
					}
					g_orig.erase(o);
				}
				return;
			}
			if (o == g_orig.end()) {
				const char* c = a_i.cell->GetFullName();
				const char* l = a_i.ownLoc && a_i.loc ? a_i.loc->GetFullName() : nullptr;
				g_orig[id] = { c ? c : "", l ? l : "" };
			}
			a_i.cell->fullName = it->second.c_str();
			if (a_i.ownLoc && a_i.loc) {
				a_i.loc->fullName = it->second.c_str();
			}
		}

		std::string HouseName(const Info& a_i)
		{
			if (const auto it = g_names.find(a_i.cell->GetFormID()); it != g_names.end()) {
				return it->second;
			}
			const char* n = a_i.cell->GetFullName();
			if (n && *n) {
				return n;
			}
			if (a_i.ownLoc && a_i.loc && a_i.loc->GetFullName() && *a_i.loc->GetFullName()) {
				return a_i.loc->GetFullName();
			}
			return fmt::format("{:08X}", a_i.cell->GetFormID());
		}

		// ---------------------------------------------------------------- who lives where (counted afresh now and then)
		struct Who
		{
			RE::Actor* actor = nullptr;
			int        income = 0;
		};
		std::unordered_map<RE::FormID, std::vector<Who>> g_lives;  // by the house's cell
		std::chrono::steady_clock::time_point             g_livesAt{};
		bool                                              g_livesDirty = true;

		bool IsVendor(RE::Actor* a)
		{
			auto* base = a->GetActorBase();
			if (base) {
				for (auto& f : base->factions) {
					if (f.faction && f.rank >= 0 && f.faction->IsVendor()) {
						return true;
					}
				}
			}
			if (auto* ch = a->extraList.GetByType<RE::ExtraFactionChanges>()) {
				for (auto& f : ch->factionChanges) {
					if (f.faction && f.rank >= 0 && f.faction->IsVendor()) {
						return true;
					}
				}
			}
			return false;
		}

		// gold a week toward the taxes: a grown-up's means by what they wear, more for a shopkeeper
		int Income(RE::Actor* a)
		{
			if (InKind::IsMinor(a)) {
				return 0;
			}
			int   worth = 0;
			auto* base = a->GetActorBase();
			if (auto* outfit = base ? base->defaultOutfit : nullptr) {
				for (auto* item : outfit->outfitItems) {
					if (item && !item->Is(RE::FormType::LeveledItem)) {
						worth += (std::max)(0, item->GetGoldValue());
					}
				}
			}
			int income = 15 + (std::min)(worth, 300) / 3;
			if (IsVendor(a)) {
				income += 45;
			}
			return std::clamp(income, 10, 200);
		}

		// the factions an actor's in now (its base's and its own changes; rank < 0: left)
		void FactionsOf(RE::Actor* a, std::vector<RE::TESFaction*>& a_out)
		{
			a_out.clear();
			std::unordered_map<RE::TESFaction*, int> rank;
			if (auto* base = a->GetActorBase()) {
				for (auto& f : base->factions) {
					rank[f.faction] = f.rank;
				}
			}
			if (auto* ch = a->extraList.GetByType<RE::ExtraFactionChanges>()) {
				for (auto& f : ch->factionChanges) {
					rank[f.faction] = f.rank;
				}
			}
			for (auto& [f, r] : rank) {
				if (f && r >= 0) {
					a_out.push_back(f);
				}
			}
		}

		bool KeepsInn(RE::Actor* a, RE::BGSLocation* a_inn);  // (below: the innkeeper and the inn's own people)

		void CountResidents(bool a_force, std::chrono::seconds a_maxAge = 5s)
		{
			const auto now = std::chrono::steady_clock::now();
			if (!a_force && !g_livesDirty && now - g_livesAt < a_maxAge) {
				return;
			}
			Catalogue();
			g_livesAt = now;
			g_livesDirty = false;
			g_lives.clear();

			// who owns what: an NPC, or a faction (a family's)
			std::unordered_map<RE::FormID, RE::FormID>              byNpc;  // owner NPC -> cell
			std::unordered_map<RE::TESFaction*, std::vector<RE::FormID>> byFaction;
			std::unordered_map<RE::BGSLocation*, RE::FormID>        byLoc;  // the house's own location -> cell
			std::unordered_set<RE::FormID>                          inns;   // the inns' cells
			for (const auto& i : g_catalog) {
				if (i.kind == 3) {
					inns.insert(i.cell->GetFormID());
				}
				auto* owner = i.cell->GetOwner();
				if (owner && owner->Is(RE::FormType::NPC)) {
					byNpc.try_emplace(owner->GetFormID(), i.cell->GetFormID());
				} else if (owner && owner->Is(RE::FormType::Faction)) {
					byFaction[owner->As<RE::TESFaction>()].push_back(i.cell->GetFormID());
				}
				if (i.ownLoc && i.loc) {
					byLoc.try_emplace(i.loc, i.cell->GetFormID());
				}
			}
			// whoever's been kicked out stays listed at the house they were kicked out of
			std::unordered_map<RE::FormID, RE::FormID> evictedFrom;
			for (auto& [cell, s] : g_state) {
				for (auto id : s.evicted) {
					evictedFrom[id] = cell;
				}
			}

			std::unordered_map<RE::FormID, std::vector<RE::Actor*>> viaFaction;
			std::vector<RE::TESFaction*>                         facs;
			auto* player = RE::PlayerCharacter::GetSingleton();
			{
				const auto& [map, lock] = RE::TESForm::GetAllForms();
				RE::BSReadLockGuard guard(lock);
				if (map) for (auto& [id, form] : *map) {
					if (!form || form->GetFormType() != RE::FormType::ActorCharacter) {
						continue;
					}
					auto* a = form->As<RE::Actor>();
					if (!a || a == player || !a->GetActorBase() || a->IsDead(false) || a->IsDeleted()) {
						continue;
					}
					RE::FormID home = 0;
					if (auto it = evictedFrom.find(a->GetFormID()); it != evictedFrom.end()) {
						home = it->second;
					} else if (auto im = g_moves.find(a->GetFormID()); im != g_moves.end()) {
						home = im->second.to;
					} else if (auto in = byNpc.find(a->GetActorBase()->GetFormID()); in != byNpc.end()) {
						home = in->second;
					} else if (auto il = byLoc.find(a->GetEditorLocation()); il != byLoc.end()) {
						if (inns.contains(il->second) && !KeepsInn(a, il->first)) {
							continue;  // (a lodger: staying at the inn, not living there; one of the homeless)
						}
						home = il->second;
					}
					if (home) {
						if (g_others.contains(a->GetFormID())) {
							continue;  // (handed over to another mod's home: not counted in this one)
						}
						g_lives[home].push_back({ a, 0 });
						continue;
					}
					if (g_others.contains(a->GetFormID())) {
						continue;
					}
					if (byFaction.empty()) {
						continue;
					}
					FactionsOf(a, facs);
					for (auto* f : facs) {
						if (auto it = byFaction.find(f); it != byFaction.end()) {
							for (auto cell : it->second) {
								viaFaction[cell].push_back(a);
							}
						}
					}
				}
			}
			for (auto& [cell, list] : viaFaction) {
				if (list.size() > static_cast<std::size_t>(kFactionHouseCap)) {
					continue;  // (a faction that big isn't a family: the town's, the guards')
				}
				auto& lives = g_lives[cell];
				for (auto* a : list) {
					if (std::ranges::none_of(lives, [&](const Who& w) { return w.actor == a; })) {
						lives.push_back({ a, 0 });
					}
				}
			}
			for (auto& [cell, list] : g_lives) {
				for (auto& w : list) {
					w.income = Income(w.actor);
				}
				std::ranges::sort(list, [](const Who& x, const Who& y) {
					if (InKind::IsMinor(x.actor) != InKind::IsMinor(y.actor)) {
						return !InKind::IsMinor(x.actor);
					}
					return std::string_view(x.actor->GetDisplayFullName()) < std::string_view(y.actor->GetDisplayFullName());
				});
			}
			// (the dead and the gone: off the lists of those kicked out)
			for (auto& [cell, s] : g_state) {
				std::erase_if(s.evicted, [](RE::FormID id) {
					auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
					return !a || a->IsDead(false);
				});
			}
		}

		const std::vector<Who>& LivesIn(RE::FormID a_cell)
		{
			static const std::vector<Who> none;
			const auto it = g_lives.find(a_cell);
			return it == g_lives.end() ? none : it->second;
		}

		bool Evicted(RE::FormID a_cell, RE::FormID a_actor)
		{
			const auto it = g_state.find(a_cell);
			return it != g_state.end() && it->second.evicted.contains(a_actor);
		}

		bool Jailed(RE::FormID a_actor) { return g_jail.contains(a_actor); }

		// what the household can pay a week: those still living there (not those kicked out, nor those in jail)
		int Means(RE::FormID a_cell)
		{
			int m = 0;
			for (const auto& w : LivesIn(a_cell)) {
				if (!Evicted(a_cell, w.actor->GetFormID()) && !Jailed(w.actor->GetFormID())) {
					m += w.income;
				}
			}
			return m;
		}

		int AtHome(RE::FormID a_cell)
		{
			int n = 0;
			for (const auto& w : LivesIn(a_cell)) {
				n += (!InKind::IsMinor(w.actor) && !Evicted(a_cell, w.actor->GetFormID()) && !Jailed(w.actor->GetFormID())) ? 1 : 0;
			}
			return n;
		}

		int TaxOf(RE::FormID a_cell)
		{
			const auto it = g_state.find(a_cell);
			return it != g_state.end() && it->second.tax >= 0 ? it->second.tax : Config::Get().defaultTax;
		}

		// what someone kicked out pays to go home: double what the household owes, or double its weekly tax if that's more
		// (10 gold at least)
		int ReturnPrice(RE::FormID a_cell)
		{
			const auto it = g_state.find(a_cell);
			const int  owed = it != g_state.end() ? it->second.arrears : 0;
			return (std::max)(10, 2 * (std::max)(owed, TaxOf(a_cell)));
		}

		// what the pay-back line asks: the price above if the household owed anything when it was read, 0 if it owed nothing
		// (then only earning it back is offered)
		int BackPrice(RE::FormID a_cell)
		{
			const auto it = g_state.find(a_cell);
			return it != g_state.end() && it->second.arrears > 0 ? ReturnPrice(a_cell) : 0;
		}

		// the house someone was kicked out of (0: none)
		RE::FormID KickedOutOf(RE::FormID a_actor)
		{
			for (auto& [cell, s] : g_state) {
				if (s.evicted.contains(a_actor)) {
					return cell;
				}
			}
			return 0;
		}

		// Busy with a quest the player's on (one with an objective showing in the journal), or following the player:
		// not to be kicked out
		std::string Busy(RE::Actor* a)
		{
			if (a->IsPlayerTeammate()) {
				return Lang::T("why.follower");
			}
			auto* aliases = a->extraList.GetByType<RE::ExtraAliasInstanceArray>();
			if (!aliases) {
				return {};
			}
			RE::BSReadLockGuard guard(aliases->lock);
			for (auto* inst : aliases->aliases) {
				auto* q = inst ? inst->quest : nullptr;
				if (!q || q == g_quest || !q->IsRunning() || q->IsCompleted()) {
					continue;
				}
				for (auto* obj : q->objectives) {
					if (obj && obj->state.get() == RE::QUEST_OBJECTIVE_STATE::kDisplayed) {
						const char* n = q->GetFullName();
						return Lang::F("why.busy", n && *n ? std::string(n) : Lang::T("why.aQuest"));
					}
				}
			}
			return {};
		}

		// An inn's keeper and its own people (the cook, the server) are under the Jarl's protection: never kicked out of
		// the inn or moved from it
		std::string Guarded(RE::Actor* a, const Info* a_house)
		{
			if (!a_house || a_house->kind != 3) {
				return {};
			}
			if (IsVendor(a)) {
				return Lang::T("why.innkeeper");
			}
			return KeepsInn(a, a_house->loc) ? Lang::T("why.innStaff") : std::string{};
		}

		// ---------------------------------------------------------------- kicking out
		// Where someone kicked out lives now: the centre of their town (the first place above the house with a centre
		// marker out of doors), else the door to the street the house was last looked at through
		RE::TESObjectREFR* StreetSpot(const Info& a_i)
		{
			for (auto* l = a_i.loc; l && g_centre; l = l->parentLoc) {
				for (auto& sr : l->specialRefs) {
					if (sr.type != g_centre) {
						continue;
					}
					auto* ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(sr.refData.refID);
					auto* cell = ref ? ref->GetParentCell() : nullptr;
					if (ref && (!cell || !cell->IsInteriorCell())) {
						return ref;
					}
				}
				if (Holds::HoldOf(l) >= 0 && l == Holds::Location(static_cast<std::size_t>(Holds::HoldOf(l)))) {
					break;  // (not as far as the hold's own centre: that's out in the wilds)
				}
			}
			if (const auto it = g_state.find(a_i.cell->GetFormID()); it != g_state.end() && it->second.door) {
				return RE::TESForm::LookupByID<RE::TESObjectREFR>(it->second.door);
			}
			return nullptr;
		}

		RE::BGSRefAlias* Slot(std::uint32_t a_id)
		{
			if (!g_quest) {
				return nullptr;
			}
			for (auto* al : g_quest->aliases) {
				if (al && al->aliasID == a_id && al->GetVMTypeID() == RE::BGSRefAlias::VMTYPEID) {
					return static_cast<RE::BGSRefAlias*>(al);
				}
			}
			return nullptr;
		}

		bool QuestRunning()
		{
			if (!g_quest) {
				return false;
			}
			if (!g_quest->IsRunning()) {
				if (!g_quest->IsStarting() && !g_quest->IsStopping()) {
					const bool ok = g_quest->Start();
					spdlog::info("The homeless quest wasn't running: started ({})", ok ? "ok" : "it said no");
				}
				return false;
			}
			return true;
		}

		int SlotsFree()
		{
			int n = 0;
			for (std::uint32_t i = 0; i < EspIds::kHomelessSlots; ++i) {
				auto* al = Slot(i);
				auto* r = al ? al->GetReference() : nullptr;
				auto* a = r ? r->As<RE::Actor>() : nullptr;
				n += (!a || a->IsDead(false) || (!a->IsInFaction(g_evictedFaction) && !(g_movedFaction && a->IsInFaction(g_movedFaction)))) ? 1 : 0;
			}
			return n;
		}

		// Into the homeless quest's alias (whose sandbox runs for those in the evicted faction): false if the quest isn't
		// going yet, or no alias is free. An alias someone's been let back in from (out of the faction) is reused
		bool PutInAlias(RE::Actor* a)
		{
			if (!QuestRunning()) {
				return false;
			}
			for (std::uint32_t i = 0; i < EspIds::kHomelessSlots; ++i) {
				if (auto* al = Slot(i); al && al->GetReference() == a) {
					return true;
				}
			}
			for (std::uint32_t i = 0; i < EspIds::kHomelessSlots; ++i) {
				auto* al = Slot(i);
				auto* r = al ? al->GetReference() : nullptr;
				auto* other = r ? r->As<RE::Actor>() : nullptr;
				if (al && (!other || other->IsDead(false) || (!other->IsInFaction(g_evictedFaction) && !(g_movedFaction && other->IsInFaction(g_movedFaction))))) {
					al->ForceRefTo(a);
					if (al->GetReference() == a) {
						return true;
					}
				}
			}
			return false;
		}

		// kicked out, as far as the game goes: in the faction (the alias's sandbox runs), linked to the street, taken there
		// if they're inside the house or out of sight
		struct Pending
		{
			RE::FormID cell = 0;
			RE::FormID actor = 0;
			int        tries = 0;
			bool       move = false;  // moving into cell (not kicked out of it)
			bool       jail = false;  // in the hold's jail (cell: their household)
		};
		std::vector<Pending> g_pending;

		bool Apply(const Info& a_i, RE::Actor* a)
		{
			auto* spot = StreetSpot(a_i);
			if (!spot) {
				spdlog::warn("Evict: no street found for {} ({})", a->GetDisplayFullName(), HouseName(a_i));
				return false;
			}
			// rank 0 a grown-up, rank 1 a child: both live on the street (the sandbox runs from rank 0 up), but the lines to
			// go home again (rank 0 only) are never offered to a child. (Ranks 2 / 3: moved into another house)
			GiveBack(a->GetFormID());  // (kicked out of a house they'd moved into: its bed isn't theirs)
			const int rank = InKind::IsMinor(a) ? 1 : 0;
			if (a->IsInFaction(g_evictedFaction) && a->GetFactionRank(g_evictedFaction, false) != rank) {
				a->RemoveFromFaction(g_evictedFaction);
			}
			if (!a->IsInFaction(g_evictedFaction)) {
				a->AddToFaction(g_evictedFaction, static_cast<std::int8_t>(rank));
			}
			if (!PutInAlias(a)) {
				return false;  // (tried again in a moment)
			}
			a->extraList.SetLinkedRef(spot, g_link);
			if (a->GetParentCell() == a_i.cell || !a->Is3DLoaded()) {
				a->MoveTo(spot);
			}
			a->EvaluatePackage(true, false);
			spdlog::info("Evict: {} ({:08X}) kicked out of {}: homeless round {:08X}", a->GetDisplayFullName(), a->GetFormID(), HouseName(a_i), spot->GetFormID());
			return true;
		}

		// a spot inside a house: its door in (a load door: always in memory), else whatever else of the house is
		std::unordered_map<RE::FormID, RE::FormID> g_inside;
		RE::TESObjectREFR* InsideSpotOf(RE::TESObjectCELL* a_cell)
		{
			const auto key = a_cell->GetFormID();
			if (const auto it = g_inside.find(key); it != g_inside.end()) {
				if (auto* r = RE::TESForm::LookupByID<RE::TESObjectREFR>(it->second)) {
					return r;
				}
			}
			RE::TESObjectREFR* door = nullptr;
			RE::TESObjectREFR* any = nullptr;
			{
				const auto& [map, lock] = RE::TESForm::GetAllForms();
				RE::BSReadLockGuard guard(lock);
				if (map) for (auto& [id, form] : *map) {
					if (!form || form->GetFormType() != RE::FormType::Reference) {
						continue;
					}
					auto* r = form->As<RE::TESObjectREFR>();
					if (!r || r->GetParentCell() != a_cell || r->IsDeleted() || r->IsDisabled()) {
						continue;
					}
					auto* base = r->GetBaseObject();
					if (base && base->Is(RE::FormType::Door) && r->extraList.HasType<RE::ExtraTeleport>()) {
						door = r;
						break;
					}
					if (!any && base && (base->Is(RE::FormType::Furniture) || base->Is(RE::FormType::Static) || base->Is(RE::FormType::Container))) {
						any = r;
					}
				}
			}
			auto* spot = door ? door : any;
			if (spot) {
				g_inside[key] = spot->GetFormID();
			}
			return spot;
		}
		RE::TESObjectREFR* InsideSpot(const Info& a_i) { return InsideSpotOf(a_i.cell); }

		// moved, as far as the game goes: the same sandbox as the homeless (the homeless quest's alias, the faction at
		// rank 2 a grown-up / 3 a child: no lines), round a spot inside their new house
		bool ApplyMove(RE::Actor* a, const Info& a_to)
		{
			auto* spot = InsideSpot(a_to);
			if (!spot) {
				spdlog::warn("Move: no spot found inside {}", HouseName(a_to));
				return false;
			}
			if (!g_movedFaction) {
				return false;
			}
			// (no longer kicked out or in jail: the new house's nights instead)
			LeaveInn(a);
			if (a->IsInFaction(g_evictedFaction)) {
				a->RemoveFromFaction(g_evictedFaction);
			}
			const int rank = InKind::IsMinor(a) ? 1 : 0;
			if (a->IsInFaction(g_movedFaction) && a->GetFactionRank(g_movedFaction, false) != rank) {
				a->RemoveFromFaction(g_movedFaction);
			}
			if (!a->IsInFaction(g_movedFaction)) {
				a->AddToFaction(g_movedFaction, static_cast<std::int8_t>(rank));
			}
			if (!PutInAlias(a)) {
				return false;
			}
			a->extraList.SetLinkedRef(spot, g_link);
			// out of sight in the evening or at night: home already (in sight, or by day: they walk there when it's time)
			const float hour = RE::Calendar::GetSingleton() ? RE::Calendar::GetSingleton()->GetHour() : 12.0f;
			if (!a->Is3DLoaded() && (hour >= 20.0f || hour < 8.0f)) {
				a->MoveTo(spot);
			}
			a->EvaluatePackage(true, false);
			spdlog::info("Move: {} ({:08X}) lives in {} now (round {:08X})", a->GetDisplayFullName(), a->GetFormID(), HouseName(a_to), spot->GetFormID());
			return true;
		}

		// the hold's jail: its crime faction's jail marker (the cell the player is put in), from the hold's Jarl
		RE::TESObjectREFR* JailMarker(int a_hold)
		{
			if (a_hold < 0 || a_hold >= static_cast<int>(Holds::kCount)) {
				return nullptr;
			}
			const auto& h = Holds::kHolds[static_cast<std::size_t>(a_hold)];
			for (const auto ref : { h.imp.ref, h.sons.ref }) {
				auto* r = ref ? RE::TESForm::LookupByID<RE::TESObjectREFR>(ref) : nullptr;
				auto* jarl = r ? r->As<RE::Actor>() : nullptr;
				auto* crime = jarl ? jarl->GetCrimeFaction() : nullptr;
				if (crime && crime->crimeData.factionJailMarker) {
					return crime->crimeData.factionJailMarker;
				}
			}
			return nullptr;
		}

		// in jail, as far as the game goes: the homeless sandbox (rank 4: no lines) round the jail marker, taken there
		bool ApplyJail(RE::Actor* a, Jail& a_j)
		{
			if (InKind::IsMinor(a)) {
				return false;  // (never a child: Punish takes only grown-ups; this is the last word)
			}
			const auto* i = InfoOf(a_j.cell);
			auto*       marker = i ? JailMarker(i->hold) : nullptr;
			if (!marker) {
				return false;
			}
			LeaveInn(a);
			if (a->IsInFaction(g_evictedFaction) && a->GetFactionRank(g_evictedFaction, false) != 4) {
				a->RemoveFromFaction(g_evictedFaction);
			}
			if (!a->IsInFaction(g_evictedFaction)) {
				a->AddToFaction(g_evictedFaction, 4);
			}
			if (!PutInAlias(a)) {
				return false;
			}
			a->extraList.SetLinkedRef(marker, g_link);
			if (!a_j.placed || !a->Is3DLoaded()) {
				a->MoveTo(marker);
				a_j.placed = true;
			}
			a->EvaluatePackage(true, false);
			spdlog::info("Jail: {} ({:08X}) is in jail ({:08X}) until day {:.1f}", a->GetDisplayFullName(), a->GetFormID(), marker->GetFormID(), a_j.until);
			return true;
		}

		void Unapply(RE::Actor* a)
		{
			if (g_evictedFaction && a->IsInFaction(g_evictedFaction)) {
				a->RemoveFromFaction(g_evictedFaction);
			}
			if (g_movedFaction && a->IsInFaction(g_movedFaction)) {
				a->RemoveFromFaction(g_movedFaction);
			}
			LeaveInn(a);
			if (g_link && a->extraList.GetLinkedRef(g_link)) {  // (never the actor's own, unkeyworded linked ref)
				a->extraList.SetLinkedRef(nullptr, g_link);
			}
			a->EvaluatePackage(true, false);  // (their own packages again: home)
		}

		void PendingTick()
		{
			for (auto it = g_pending.begin(); it != g_pending.end();) {
				auto*       a = RE::TESForm::LookupByID<RE::Actor>(it->actor);
				const auto* i = InfoOf(it->cell);
				const auto mv = g_moves.find(it->actor);
				const auto jl = g_jail.find(it->actor);
				const bool still = it->jail ? jl != g_jail.end() :
				                   it->move ? (mv != g_moves.end() && mv->second.to == it->cell && !Evicted(it->cell, it->actor) && !Jailed(it->actor)) :
				                              Evicted(it->cell, it->actor);
				if (!a || !i || !still) {
					it = g_pending.erase(it);
					continue;
				}
				if ((it->jail ? ApplyJail(a, jl->second) : it->move ? ApplyMove(a, *i) : Apply(*i, a)) || ++it->tries > 30) {
					if (it->tries > 30) {
						spdlog::warn("Evict: {} couldn't be put in the homeless quest's alias (none free, or the quest didn't start)", a->GetDisplayFullName());
					}
					it = g_pending.erase(it);
				} else {
					++it;
				}
			}
		}

		// on loading: everyone kept as kicked out is kicked out as far as the game goes (a save made before
		// installing an update, an alias lost), and nobody else is in the faction
		void Reapply()
		{
			if (!g_espOk) {
				return;
			}
			Catalogue();
			for (auto& [cell, s] : g_state) {
				for (auto id : s.evicted) {
					auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
					if (a && !a->IsDead(false) && !a->IsPlayerTeammate() && (!a->IsInFaction(g_evictedFaction) || !a->extraList.GetLinkedRef(g_link))) {
						g_pending.push_back({ cell, id, 0 });
					}
				}
			}
			for (auto& [id, m] : g_moves) {
				auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
				if (a && !a->IsDead(false) && !a->IsPlayerTeammate() && !Evicted(m.to, id) && !Jailed(id) && (!g_movedFaction || !a->IsInFaction(g_movedFaction) || a->IsInFaction(g_evictedFaction) || !a->extraList.GetLinkedRef(g_link))) {
					g_pending.push_back({ m.to, id, 0, true });
				}
			}
			for (auto& [id, j] : g_jail) {
				auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
				if (a && !a->IsDead(false) && (!a->IsInFaction(g_evictedFaction) || !a->extraList.GetLinkedRef(g_link))) {
					g_pending.push_back({ j.cell, id, 0, false, true });
				}
			}
			for (auto& [cell, name] : g_names) {
				if (const auto* i = InfoOf(cell)) {
					ApplyName(*i);
				}
			}
		}

		// ---------------------------------------------------------------- tax day
		void AddLine(float a_day, const Info& a_i, int a_paid, int a_short, bool a_kind = false, int a_jarl = 0, int a_note = 0)
		{
			g_account.push_back({ a_day, HouseName(a_i), a_i.hold, a_paid, a_short, a_kind, a_jarl, a_note });
			if (g_account.size() > kAccountLines) {
				g_account.erase(g_account.begin(), g_account.begin() + static_cast<std::ptrdiff_t>(g_account.size() - kAccountLines));
			}
		}

		// ---------------------------------------------------------------- standing: the Jarl, the towns, each household
		// Each from -100 to 100. The Jarl's (per hold) sets his share of the taxes (10 / 15 points less when he favours
		// you, more when he doesn't), his gifts, his warnings and at worst a revoked right to tax the hold; the towns'
		// (per town) reach the Jarl; a household's mood decides whether it pays ahead or sends a gift
		std::array<int, Holds::kCount> g_jarlStanding{};
		std::array<int, Holds::kCount> g_standFlags{};  // 1 warned, 2 revoked
		std::array<int, Holds::kCount> g_standSide{ -1, -1, -1, -1, -1, -1, -1, -1, -1 };  // the Jarl it's with (Holds' side; -1 not yet)

		std::array<int, Holds::kCount> g_giftWait{};    // tax days since the Jarl's last gift
		std::map<RE::FormID, int>      g_townOpinion;   // by the town's location

		RE::BGSLocation* TownOf(RE::BGSLocation* a_loc);
		RE::FormID       TownKey(const Info& a_i)
		{
			auto* t = TownOf(a_i.loc);
			return t ? t->GetFormID() : 0;
		}
		bool StandingOn() { return Config::Get().standing; }

		// A new Jarl (the civil war, Season Unending, a mod's): your standing was with the one before. It starts over
		// with the new one: 0, no warning, the right to tax back (if you're their Thane)
		void JarlTick()
		{
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				const int side = g_now[h].side;
				if (g_standSide[h] < 0) {
					g_standSide[h] = side;
				} else if (g_standSide[h] != side) {
					spdlog::info("Standing: {} has a new Jarl ({}): standing {} starts over", Holds::Title(h), Holds::JarlName(h, side), g_jarlStanding[h]);
					g_standSide[h] = side;
					g_jarlStanding[h] = 0;
					g_standFlags[h] = 0;
					if (StandingOn()) {
						Notify(Lang::F("msg.newJarl", Holds::JarlName(h, side), Holds::Name(h)));
					}
				}
			}
		}
		void Nudge(int& a_v, int a_d) { a_v = std::clamp(a_v + a_d, -100, 100); }

		// something you did, as the household, its town and the Jarl see it
		void Affect(const Info& a_i, int a_mood, int a_town, int a_jarl, const char* a_why)
		{
			if (!StandingOn()) {
				return;
			}
			if (a_mood) {
				Nudge(g_state[a_i.cell->GetFormID()].mood, a_mood);
			}
			if (a_town) {
				if (const auto k = TownKey(a_i)) {
					Nudge(g_townOpinion[k], a_town);
				}
			}
			if (a_jarl && a_i.hold >= 0) {
				Nudge(g_jarlStanding[static_cast<std::size_t>(a_i.hold)], a_jarl);
			}
			spdlog::info("Standing: {} ({}): household {:+}, town {:+}, Jarl {:+}", HouseName(a_i), a_why, a_mood, a_town, a_jarl);
		}

		bool Revoked(int a_hold) { return StandingOn() && a_hold >= 0 && (g_standFlags[static_cast<std::size_t>(a_hold)] & 2) != 0; }

		// the Jarl's share in a hold: his base share, less when he favours you, more when he doesn't; all of it, revoked
		int JarlShare(int a_hold, bool a_owned)
		{
			if (Revoked(a_hold)) {
				return 100;
			}
			const int base = a_owned ? Config::Get().ownedJarlShare : Config::Get().jarlShare;
			int       adj = 0;
			if (StandingOn() && a_hold >= 0) {
				const int st = g_jarlStanding[static_cast<std::size_t>(a_hold)];
				adj = st >= 80 ? -15 : st >= 50 ? -10 : st <= -70 ? 15 : st <= -40 ? 10 : 0;
			}
			return std::clamp(base + adj, 0, 100);
		}

		// your share of what a house pays: what the Jarl leaves you (75% his until you buy the house, 25% once you have)
		int Yours(RE::FormID a_cell, int a_gold)
		{
			if (a_gold <= 0) {
				return a_gold;
			}
			const auto* i = InfoOf(a_cell);
			const int   jarl = JarlShare(i ? i->hold : -1, g_owned.contains(a_cell));
			return static_cast<int>(std::lround(a_gold * (100 - jarl) / 100.0));
		}

		// what a house costs to buy: a home 2000, a farm 3000, a shop 3500, an inn 4500, and 25 gold more for each gold a week the
		// household can pay (BuyPrice percent of it, to the nearest 50)
		int BuyPrice(const Info& a_i)
		{
			static constexpr std::array<int, 4> kBase{ 2000, 3500, 3000, 4500 };
			const int worth = kBase[static_cast<std::size_t>(std::clamp(a_i.kind, 0, 3))] + 25 * Means(a_i.cell->GetFormID());
			return (std::max)(50, static_cast<int>(std::lround(worth * Config::Get().buyPrice / 100.0 / 50.0)) * 50);
		}

		void       Release(RE::FormID a_actor, bool a_early);
		RE::Actor* Housecarl(int a_hold);
		int        CarlState(int a_hold);

		// JailWeeks tax days behind: the grown-ups at home go to the hold's jail for JailDays days, the debt served. If any of
		// them can't be taken away (on a quest, following you), or the hold has no jail, the household pays what it owes
		// and a fine instead. Children stay home
		void Punish(const Info& a_i, float a_now, int& a_gold)
		{
			const auto cell = a_i.cell->GetFormID();
			auto&      s = g_state[cell];
			const int  owed = s.arrears;
			std::vector<RE::Actor*> adults;
			std::string             busy;
			for (const auto& w : LivesIn(cell)) {
				const auto id = w.actor->GetFormID();
				if (InKind::IsMinor(w.actor) || Evicted(cell, id) || Jailed(id) || w.actor->IsDead(false)) {
					continue;
				}
				adults.push_back(w.actor);
				if (busy.empty()) {
					if (auto why = Busy(w.actor); !why.empty()) {
						busy = std::string(w.actor->GetDisplayFullName()) + ": " + why;
					}
				}
			}
			if (adults.empty()) {
				return;
			}
			s.arrears = 0;
			s.behind = 0;
			const std::string house = HouseName(a_i);
			if (!busy.empty() || !JailMarker(a_i.hold) || !g_espOk || SlotsFree() < static_cast<int>(adults.size())) {
				const int fine = static_cast<int>(std::lround(owed * Config::Get().finePercent / 100.0));
				const int total = owed + fine, mine = Yours(cell, total);
				a_gold += mine;
				s.paid += mine;
				AddLine(a_now, a_i, mine, 0, false, total - mine, 1);
				Affect(a_i, -10, -1, 0, "fined");
				spdlog::info("Fine: {} paid {} gold owed and a {} gold fine ({}; {} yours)", house, owed, fine, busy.empty() ? "no jail" : busy, mine);
				Notify(Lang::F("msg.fined", house, owed, fine));
				return;
			}
			const float until = a_now + static_cast<float>(Config::Get().jailDays);
			std::string names;
			for (auto* a : adults) {
				const auto id = a->GetFormID();
				auto&      j = g_jail[id];
				j = { cell, until, false };
				std::erase_if(g_pending, [&](const Pending& p) { return p.actor == id; });
				if (!ApplyJail(a, j)) {
					g_pending.push_back({ cell, id, 0, false, true });
				}
				names += (names.empty() ? "" : ", ") + std::string(a->GetDisplayFullName());
			}
			g_livesDirty = true;
			AddLine(a_now, a_i, 0, owed, false, 0, 2);
			Affect(a_i, -20, -4 * static_cast<int>(adults.size()), -static_cast<int>(adults.size()), "jailed");
			spdlog::info("Jail: {} ({}) jailed for {} gold owed, {} days", house, names, owed, Config::Get().jailDays);
			Notify(Lang::F("msg.jailed", names, house, owed, Config::Get().jailDays));
		}

		bool Chance(int a_pct)
		{
			static std::mt19937 rng{ std::random_device{}() };
			return std::uniform_int_distribution<int>(0, 99)(rng) < a_pct;
		}

		// Once a tax day: each town's opinion drifts toward how its households feel; each Jarl hears how the hold's houses
		// paid and what its towns say; then his warnings, a revoked right (and its return), and his favour
		void Weekly(int a_weeks)
		{
			std::map<RE::FormID, std::pair<int, int>>           townMood;  // sum, count
			std::array<int, Holds::kCount>                      taxed{}, full{}, late{};
			std::array<std::vector<RE::FormID>, Holds::kCount> towns;
			for (const auto& i : g_catalog) {
				if (!g_now[i.hold].thane) {
					continue;
				}
				const auto cell = i.cell->GetFormID();
				if (LivesIn(cell).empty()) {
					continue;
				}
				const auto& st = g_state[cell];
				if (const auto k = TownKey(i)) {
					auto& t = townMood[k];
					t.first += st.mood;
					t.second += 1;
					if (std::ranges::find(towns[i.hold], k) == towns[i.hold].end()) {
						towns[i.hold].push_back(k);
					}
				}
				if (TaxOf(cell) > 0 && AtHome(cell) > 0) {
					++taxed[i.hold];
					full[i.hold] += st.arrears == 0 ? 1 : 0;
					late[i.hold] += st.arrears > 0 ? 1 : 0;
				}
			}
			for (auto& [k, t] : townMood) {
				int&      o = g_townOpinion[k];
				const int avg = t.second ? t.first / t.second : 0;
				Nudge(o, static_cast<int>(std::lround((avg - o) * 0.15 * a_weeks)));
			}
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				if (!g_now[h].thane) {
					continue;
				}
				int& st = g_jarlStanding[h];
				int  d = 0;
				if (taxed[h] > 0) {
					d += full[h] * 4 >= taxed[h] * 3 ? 2 : late[h] * 2 >= taxed[h] ? -2 : 0;
				}
				int sum = 0;
				for (auto k : towns[h]) {
					sum += g_townOpinion[k];
				}
				if (!towns[h].empty()) {
					d += static_cast<int>(std::lround(sum / static_cast<double>(towns[h].size()) / 25.0));
				}
				if (g_standFlags[h] & 2) {
					d += 3;  // (revoked: mending, slowly)
				}
				Nudge(st, d * a_weeks);
				const auto jarl = Holds::JarlName(h, g_now[h].side);
				if (st <= -50 && !(g_standFlags[h] & 1)) {
					g_standFlags[h] |= 1;
					Notify(Lang::F("msg.warned", Holds::Title(h), jarl));
				} else if (st > -40) {
					g_standFlags[h] &= ~1;
				}
				if (st <= -80 && !(g_standFlags[h] & 2)) {
					g_standFlags[h] |= 2;
					spdlog::info("Standing: {} revoked your right to tax ({})", Holds::kHolds[h].title, st);
					Notify(Lang::F("msg.revoked", jarl, Holds::Title(h)));
				} else if ((g_standFlags[h] & 2) && st >= -40) {
					g_standFlags[h] &= ~2;
					spdlog::info("Standing: {} restored your right to tax ({})", Holds::kHolds[h].title, st);
					Notify(Lang::F("msg.restored", jarl, Holds::Title(h)));
				}
				g_giftWait[h] += a_weeks;
			}
		}

		// a Jarl who thinks well of you (60 and up) sends gold every 4 tax days: 50, and 3 more for each point
		int JarlGifts()
		{
			int total = 0;
			if (!StandingOn()) {
				return 0;
			}
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				if (!g_now[h].thane || g_jarlStanding[h] < 60 || g_giftWait[h] < 4) {
					continue;
				}
				g_giftWait[h] = 0;
				const int g = 50 + 3 * g_jarlStanding[h];
				total += g;
				Notify(Lang::F("msg.jarlGift", Holds::JarlName(h, g_now[h].side), g, Holds::Name(h)));
				spdlog::info("Standing: the Jarl of {} sent {} gold", Holds::kHolds[h].title, g);
			}
			return total;
		}

		// a_weeks of taxes from every taxed house in the holds where you're Thane: what each can pay, the rest owed
		void Collect(int a_weeks, float a_now)
		{
			CountResidents(true);
			std::array<int, Holds::kCount> gold{}, behind{}, houses{}, carlGot{}, carlCut{};
			int                            gifts = 0;
			for (const auto& i : g_catalog) {
				if (!g_now[i.hold].thane) {
					continue;
				}
				const auto cell = i.cell->GetFormID();
				const int  tax = TaxOf(cell);
				if (AtHome(cell) == 0) {
					continue;  // (no one left living there)
				}
				if (tax <= 0) {
					if (StandingOn()) {
						Nudge(g_state[cell].mood, 2 * a_weeks);  // (untaxed: grateful)
					}
					continue;
				}
				auto&     s = g_state[cell];
				const int means = Means(cell);
				const int before = s.arrears;  // (owed from earlier tax days: the only debt the housecarl comes for)
				int       paid = 0, due = 0, kind = 0, aheadUsed = 0;
				for (int w = 0; w < a_weeks; ++w) {
					if (s.prepaid > 0) {
						--s.prepaid;  // (paid in kind ahead)
						++kind;
						continue;
					}
					if (s.ahead > 0) {
						--s.ahead;  // (paid in gold ahead, last tax day)
						++aheadUsed;
						continue;
					}
					due += tax;
					const int pay = (std::min)(means, tax + s.arrears);
					s.arrears = (std::max)(0, s.arrears + tax - pay);
					paid += pay;
				}
				// the housecarl, on their rounds: a household still behind from earlier tax days gives up more toward that old
				// debt, CollectorSqueeze percent of a week's means (their cut, CollectorCut percent, before the shares). A
				// debt run up today stays owed (shown as a debt) till the next tax day
				int       got = 0;
				const int old = (std::min)(before, s.arrears);
				if (g_collect[static_cast<std::size_t>(i.hold)] && old > 0 && CarlState(i.hold) == 1 && !Revoked(i.hold)) {
					got = (std::min)(old, (std::max)(1, static_cast<int>(std::lround(means * Config::Get().collectorSqueeze / 100.0))));
					s.arrears -= got;
					carlGot[i.hold] += got;
				}
				const int mine = Yours(cell, paid);
				s.paid += mine;
				s.lastPaid = mine;
				s.lastDue = due;
				gold[i.hold] += mine;
				houses[i.hold] += 1;
				behind[i.hold] += s.arrears > 0 ? 1 : 0;
				s.behind = s.arrears > 0 ? s.behind + (a_weeks - kind - aheadUsed) : 0;
				if (kind > 0) {
					AddLine(a_now, i, 0, 0, true);
				}
				if (kind < a_weeks) {
					AddLine(a_now, i, mine, (std::max)(0, due - paid), false, paid - mine);
				}
				if (got > 0) {
					const int cut = static_cast<int>(std::lround(got * Config::Get().collectorCut / 100.0));
					const int gm = Yours(cell, got - cut);
					gold[i.hold] += gm;
					s.paid += gm;
					carlCut[i.hold] += cut;
					AddLine(a_now, i, gm, 0, false, got - cut - gm, 3);
				}
				if (Config::Get().jailWeeks > 0 && s.behind >= Config::Get().jailWeeks && s.arrears > 0 && !Revoked(i.hold)) {
					Punish(i, a_now, gold[i.hold]);
				}
				if (StandingOn()) {
					// the household's week: what the tax is to what they can pay (and the housecarl at the door)
					const double burden = means > 0 ? static_cast<double>(tax) / means : 9.0;
					int          d = burden <= 0.5 ? 3 : burden <= 0.8 ? 1 : burden <= 1.0 ? -1 : -4;
					d -= got > 0 ? 3 : 0;
					Nudge(s.mood, d * a_weeks);
					Nudge(s.mood, s.mood > 0 ? -1 : s.mood < 0 ? 1 : 0);  // (it fades)
					// content: now and then a week paid ahead, or a gift
					if (s.mood >= 20 && s.arrears == 0 && s.ahead == 0 && means >= 2 * tax && Chance(s.mood >= 60 ? 30 : 15)) {
						const int mine2 = Yours(cell, tax);
						s.ahead = 1;
						s.paid += mine2;
						gold[i.hold] += mine2;
						AddLine(a_now, i, mine2, 0, false, tax - mine2, 4);
						spdlog::info("Ahead: {} paid next week's {} gold ahead", HouseName(i), tax);
					}
					if (s.mood >= 60 && Chance(10)) {
						const int g = 5 + means / 10;
						gifts += g;
						AddLine(a_now, i, g, 0, false, 0, 5);
						Notify(Lang::F("msg.gift", HouseName(i), g));
					}
				}
			}
			if (StandingOn()) {
				Weekly(a_weeks);
			}
			auto* player = RE::PlayerCharacter::GetSingleton();
			int   total = 0;
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				if (houses[h] == 0) {
					continue;
				}
				total += gold[h];
				if (carlGot[h] > 0) {
					auto* carl = Housecarl(static_cast<int>(h));
					const std::string who = carl ? carl->GetDisplayFullName() : std::string{};
					spdlog::info("Collector: {} brought in {} gold of back taxes in {} (cut {})", who, carlGot[h], Holds::kHolds[h].title, carlCut[h]);
					Notify(Lang::F("msg.collector", who, carlGot[h], Holds::Name(h), carlCut[h]));
				}
				spdlog::info("Tax day: {} pays {} gold from {} house{} ({} behind)", Holds::kHolds[h].title, gold[h], houses[h], houses[h] == 1 ? "" : "s", behind[h]);
				if (Config::Get().msgCollected) {
					Notify(behind[h] > 0 ? Lang::F("msg.collected.behind", Holds::Name(h), gold[h], behind[h]) : Lang::F("msg.collected", Holds::Name(h), gold[h]));
				}
			}
			g_collected += total;
			total += gifts + JarlGifts();
			if (total > 0 && player && g_gold) {
				player->AddObjectToContainer(g_gold, nullptr, total, nullptr);
			}
		}

		// out of jail: home again (to the house they were moved into, if they were), the debt served
		void Release(RE::FormID a_actor, bool a_early)
		{
			const auto it = g_jail.find(a_actor);
			if (it == g_jail.end()) {
				return;
			}
			const auto cell = it->second.cell;
			g_jail.erase(it);
			std::erase_if(g_pending, [&](const Pending& p) { return p.actor == a_actor; });
			g_livesDirty = true;
			auto*       a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
			const auto* i = InfoOf(cell);
			if (!a || !i) {
				return;
			}
			if (const auto mv = g_moves.find(a_actor); mv != g_moves.end() && mv->second.to == cell) {
				if (!ApplyMove(a, *i)) {
					g_pending.push_back({ cell, a_actor, 0, true });
				}
			} else {
				Unapply(a);
			}
			if (auto* spot = InsideSpot(*i)) {
				a->MoveTo(spot);  // (the cell doors are locked: home at once)
			}
			spdlog::info("Jail: {} ({:08X}) goes home to {}{}", a->GetDisplayFullName(), a_actor, HouseName(*i), a_early ? " (let out early)" : "");
			if (!a_early) {
				Notify(Lang::F("msg.released", a->GetDisplayFullName(), HouseName(*i)));
			}
		}

		void JailTick(float a_now)
		{
			std::vector<RE::FormID> out;
			for (auto& [id, j] : g_jail) {
				auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
				if (!a || a->IsDead(false) || a_now >= j.until || InKind::IsMinor(a)) {
					out.push_back(id);
				}
			}
			for (auto id : out) {
				Release(id, false);
			}
		}

		// ---------------------------------------------------------------- nights at the inn
		// The town a location's in (its first settled parent: a city, a town, a settlement)
		RE::BGSLocation* TownOf(RE::BGSLocation* a_loc)
		{
			for (auto* l = a_loc; l; l = l->parentLoc) {
				if (HasAny(l, g_kwSettled)) {
					return l;
				}
			}
			return nullptr;
		}

		// the town's inn (an interior cell whose location is an inn in that town), cached by the town
		std::map<RE::BGSLocation*, RE::TESObjectCELL*> g_inns;
		RE::TESObjectCELL* InnOf(RE::BGSLocation* a_town)
		{
			if (!a_town) {
				return nullptr;
			}
			if (const auto it = g_inns.find(a_town); it != g_inns.end()) {
				return it->second;
			}
			RE::TESObjectCELL* found = nullptr;
			if (auto* dh = RE::TESDataHandler::GetSingleton()) {
				for (auto* c : dh->interiorCells) {
					auto* loc = c ? c->GetLocation() : nullptr;
					if (loc && HasAny(loc, g_kwInn) && TownOf(loc) == a_town) {
						found = c;
						break;
					}
				}
			}
			g_inns[a_town] = found;
			return found;
		}

		// Those kicked out spend their evenings and nights at their town's inn, InnBeds of them an inn at most (the rest on
		// the street); a place frees up when someone goes home, moves or goes to jail, and the next one takes it
		// Following you: Hearthlord's nights (the new house's, the street's, the inn's) stop while they do, so they
		// follow you day and night; let go, they go back to them (the new house you gave them, or the street)
		void FollowTick()
		{
			if (!g_evictedFaction) {
				return;
			}
			const auto pending = [](RE::FormID id) { return std::ranges::any_of(g_pending, [&](const Pending& p) { return p.actor == id; }); };
			const auto drop = [](RE::Actor* a) {
				bool changed = false;
				if (g_movedFaction && a->IsInFaction(g_movedFaction)) {
					a->RemoveFromFaction(g_movedFaction);
					changed = true;
				}
				if (a->IsInFaction(g_evictedFaction)) {
					a->RemoveFromFaction(g_evictedFaction);
					changed = true;
				}
				if (g_innFaction && a->IsInFaction(g_innFaction)) {
					LeaveInn(a);
					changed = true;
				}
				if (changed) {
					a->EvaluatePackage(false, false);
					spdlog::info("{}: following you or in another mod's home: Hearthlord's nights wait", a->GetDisplayFullName());
				}
			};
			// (handed over, then sent home, let back in or the like: nothing of Hearthlord's left to hand back)
			std::erase_if(g_others, [](const auto& kv) { return !g_moves.contains(kv.first) && KickedOutOf(kv.first) == 0; });
			const auto paused = [](RE::Actor* a) { return a->IsPlayerTeammate() || g_others.contains(a->GetFormID()); };
			for (auto& [cell, s] : g_state) {
				for (auto id : s.evicted) {
					auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
					if (!a || a->IsDead(false) || Jailed(id)) {
						continue;
					}
					if (paused(a)) {
						drop(a);
					} else if (!a->IsInFaction(g_evictedFaction) && !pending(id)) {
						g_pending.push_back({ cell, id, 0 });  // (let go: back on the street)
					}
				}
			}
			for (auto& [id, m] : g_moves) {
				auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
				if (!a || a->IsDead(false) || Jailed(id) || Evicted(m.to, id)) {
					continue;
				}
				if (paused(a)) {
					drop(a);
				} else if (g_movedFaction && !a->IsInFaction(g_movedFaction) && !pending(id)) {
					g_pending.push_back({ m.to, id, 0, true });  // (let go: back to the house you gave them)
				}
			}
		}

		void InnTick()
		{
			if (!g_innFaction || !g_innLink || !g_evictedFaction) {
				return;
			}
			const int max = Config::Get().innBeds;
			for (auto it = g_atInn.begin(); it != g_atInn.end();) {
				auto* a = RE::TESForm::LookupByID<RE::Actor>(it->first);
				const bool stay = a && !a->IsDead(false) && max > 0 && KickedOutOf(it->first) != 0 && !Jailed(it->first) && a->IsInFaction(g_innFaction);
				if (stay) {
					++it;
					continue;
				}
				const auto id = it->first;
				++it;
				LeaveInn(a);
				g_atInn.erase(id);
			}
			if (max <= 0) {
				return;
			}
			std::map<RE::FormID, int> used;
			for (auto& [id, inn] : g_atInn) {
				++used[inn];
			}
			for (auto& [cell, st] : g_state) {
				if (st.evicted.empty()) {
					continue;
				}
				const auto* i = InfoOf(cell);
				auto*       innCell = i && i->kind != 3 ? InnOf(TownOf(i->loc)) : nullptr;  // (kicked out of the inn: the street)
				if (!innCell) {
					continue;
				}
				for (auto id : st.evicted) {
					if (g_atInn.contains(id) || Jailed(id)) {
						continue;
					}
					auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
					if (!a || a->IsDead(false) || !a->IsInFaction(g_evictedFaction)) {
						continue;
					}
					if (a->IsInFaction(g_innFaction)) {  // (kept a place across a load)
						g_atInn[id] = innCell->GetFormID();
						++used[innCell->GetFormID()];
						continue;
					}
					if (used[innCell->GetFormID()] >= max) {
						continue;
					}
					auto* spot = InsideSpotOf(innCell);
					if (!spot) {
						continue;
					}
					a->AddToFaction(g_innFaction, 0);
					a->extraList.SetLinkedRef(spot, g_innLink);
					a->EvaluatePackage(true, false);
					g_atInn[id] = innCell->GetFormID();
					++used[innCell->GetFormID()];
					spdlog::info("Inn: {} ({:08X}) has a place at {} for the night", a->GetDisplayFullName(), id, innCell->GetFullName() ? innCell->GetFullName() : "the inn");
				}
			}
		}

		std::string InnName(RE::FormID a_actor)
		{
			const auto it = g_atInn.find(a_actor);
			auto*      c = it != g_atInn.end() ? RE::TESForm::LookupByID<RE::TESObjectCELL>(it->second) : nullptr;
			return c && c->GetFullName() ? c->GetFullName() : std::string{};
		}

		// ---------------------------------------------------------------- the new house's beds and doors
		void ClaimTick()
		{
			for (auto it = g_claims.begin(); it != g_claims.end();) {
				if (!it->second.back) {
					++it;
					continue;
				}
				auto* r = RE::TESForm::LookupByID<RE::TESObjectREFR>(it->first);
				if (!r) {
					++it;  // (not in memory: when it is)
					continue;
				}
				r->SetOwner(it->second.owner ? RE::TESForm::LookupByID(it->second.owner) : nullptr);
				it = g_claims.erase(it);
			}
			for (auto& [id, m] : g_moves) {
				const auto* i = InfoOf(m.to);
				if (!i || !i->cell->IsAttached() || Evicted(m.to, id) || Jailed(id)) {
					continue;
				}
				const bool has = std::ranges::any_of(g_claims, [&](const auto& c) { return c.second.by == id && c.second.cell == m.to && !c.second.back && !c.second.door; });
				if (has) {
					continue;
				}
				auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
				auto* base = a ? a->GetActorBase() : nullptr;
				if (!base) {
					continue;
				}
				// the household still living there (not those moved in): their beds stay theirs
				std::vector<RE::Actor*> family;
				for (const auto& w : LivesIn(m.to)) {
					const auto fid = w.actor->GetFormID();
					if (!g_moves.contains(fid) && !Evicted(m.to, fid) && !Jailed(fid)) {
						family.push_back(w.actor);
					}
				}
				const auto theirs = [&](RE::TESForm* o) {
					if (!o) {
						return false;
					}
					for (auto* f : family) {
						if (o == f->GetActorBase()) {
							return true;
						}
						if (auto* fac = o->As<RE::TESFaction>(); fac && f->IsInFaction(fac)) {
							return true;
						}
					}
					return false;
				};
				const auto own = [](RE::TESObjectREFR* r) {
					auto* o = r->extraList.GetOwner();
					return o ? o->GetFormID() : 0u;
				};
				RE::TESObjectREFR*              bed = nullptr;
				std::vector<RE::TESObjectREFR*> doors;
				i->cell->ForEachReference([&](RE::TESObjectREFR* r) {
					auto* b = r ? r->GetBaseObject() : nullptr;
					if (!b || r->IsDisabled() || r->IsDeleted() || g_claims.contains(r->GetFormID())) {
						return RE::BSContainer::ForEachResult::kContinue;
					}
					if (auto* furn = b->As<RE::TESFurniture>(); furn && !bed && furn->furnFlags.any(RE::TESFurniture::ActiveMarker::kCanSleep) && !theirs(r->GetOwner())) {
						bed = r;
					} else if (b->Is(RE::FormType::Door) && r->extraList.HasType<RE::ExtraTeleport>()) {
						doors.push_back(r);
					}
					return RE::BSContainer::ForEachResult::kContinue;
				});
				if (bed) {
					g_claims[bed->GetFormID()] = { own(bed), id, m.to, false, false };
					bed->SetOwner(base);
					spdlog::info("Move: {}'s bed in {} is {:08X}", a->GetDisplayFullName(), HouseName(*i), bed->GetFormID());
				}
				// nobody else living there: the doors theirs too (in and out, locked at night or not)
				if (family.empty() && !std::ranges::any_of(g_claims, [&](const auto& c) { return c.second.cell == m.to && c.second.door && !c.second.back; })) {
					for (auto* d : doors) {
						std::array<RE::TESObjectREFR*, 2> both{ d, d->extraList.GetTeleportLinkedDoor().get().get() };
						for (auto* r : both) {
							if (r && !g_claims.contains(r->GetFormID())) {
								g_claims[r->GetFormID()] = { own(r), id, m.to, true, false };
								r->SetOwner(base);
							}
						}
					}
				}
			}
		}

		// ---------------------------------------------------------------- new tenants
		// who keeps an inn (its cells' owners: the innkeeper, or the inn's faction, cook and staff in it), by its location
		std::map<RE::BGSLocation*, std::vector<RE::TESForm*>> g_innOwners;
		const std::vector<RE::TESForm*>& InnOwners(RE::BGSLocation* a_loc)
		{
			if (g_innOwners.empty()) {
				if (auto* dh = RE::TESDataHandler::GetSingleton()) {
					for (auto* c : dh->interiorCells) {
						auto* loc = c ? c->GetLocation() : nullptr;
						if (auto* o = loc ? c->GetOwner() : nullptr) {
							g_innOwners[loc].push_back(o);
						}
					}
				}
				g_innOwners[nullptr];  // (built)
			}
			static const std::vector<RE::TESForm*> none;
			const auto it = g_innOwners.find(a_loc);
			return it != g_innOwners.end() ? it->second : none;
		}

		bool KeepsInn(RE::Actor* a, RE::BGSLocation* a_inn)
		{
			if (IsVendor(a)) {
				return true;  // (the innkeeper)
			}
			for (auto* o : InnOwners(a_inn)) {
				if (o == a->GetActorBase()) {
					return true;
				}
				if (auto* f = o->As<RE::TESFaction>(); f && a->IsInFaction(f)) {
					return true;  // (the inn's own people: the cook, the server)
				}
			}
			return false;
		}

		// ---------------------------------------------------------------- orphans, and children you adopt
		// Hearthfire's orphans (in Honorhall, and on the streets) are in BYOHRelationshipAdoptableFaction (HearthFires.esm
		// 004290); a child you've adopted is in an alias of its adoption quest (the quest with BYOHRelationshipAdoptionScript)
		RE::TESFaction* Adoptable()
		{
			static RE::TESFaction* f = [] {
				auto* dh = RE::TESDataHandler::GetSingleton();
				return dh ? dh->LookupForm<RE::TESFaction>(0x004290, "HearthFires.esm") : nullptr;
			}();
			return f;
		}

		bool HasScript(RE::TESQuest* a_q, const char* a_script)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
			if (!policy) {
				return false;
			}
			const auto handle = policy->GetHandleForObject(RE::TESQuest::FORMTYPE, a_q);
			if (handle == policy->EmptyHandle()) {
				return false;
			}
			RE::BSTSmartPointer<RE::BSScript::Object> obj;
			return vm->FindBoundObject(handle, a_script, obj) && obj;
		}

		bool IsAdopted(RE::Actor* a)
		{
			auto* aliases = a ? a->extraList.GetByType<RE::ExtraAliasInstanceArray>() : nullptr;
			if (!aliases || !InKind::IsMinor(a)) {
				return false;
			}
			RE::BSReadLockGuard lk(aliases->lock);
			for (auto* d : aliases->aliases) {
				auto* q = d ? const_cast<RE::TESQuest*>(d->quest) : nullptr;
				auto* file = q ? q->GetFile(0) : nullptr;
				if (!q || !file || !q->IsRunning() || _stricmp(std::string(file->GetFilename()).c_str(), "HearthFires.esm") != 0) {
					continue;
				}
				if (HasScript(q, "BYOHRelationshipAdoptionScript")) {
					return true;
				}
			}
			return false;
		}

		// an orphan: only a child you could adopt (Hearthfire's adoptable faction), not yet adopted
		bool IsOrphan(RE::Actor* a)
		{
			auto* f = Adoptable();
			return a && f && InKind::IsMinor(a) && a->IsInFaction(f) && !IsAdopted(a);
		}

		// Children you've adopted (Hearthfire) are yours to look after: Hearthlord lets go of them (out of other houses,
		// off the streets and out of the inn), once a few seconds
		void AdoptedTick()
		{
			std::vector<RE::FormID> ids;
			for (auto& [id, mv] : g_moves) {
				ids.push_back(id);
			}
			for (auto& [cell, st] : g_state) {
				for (auto id : st.evicted) {
					ids.push_back(id);
				}
			}
			for (auto id : ids) {
				auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
				if (!a || !IsAdopted(a)) {
					continue;
				}
				for (auto& [cell, st] : g_state) {
					st.evicted.erase(id);
				}
				GiveBack(id);
				g_moves.erase(id);
				std::erase_if(g_pending, [&](const Pending& p) { return p.actor == id; });
				Unapply(a);
				g_livesDirty = true;
				spdlog::info("Adopted: {} ({:08X}) is yours now: Hearthlord lets them be", a->GetDisplayFullName(), id);
				Notify(Lang::F("msg.adopted", a->GetDisplayFullName()));
			}
		}

		// Who could move into a house of a hold: its orphans (children you could adopt); those kicked out of its houses; its townsfolk with no house of their own
		// (their editor location the town or the hold itself, not a house, a farm, a shop, a castle, a temple, a guild,
		// barracks or a camp; no guards); those living at its inns who don't keep them (not the innkeeper, the cook, the
		// inn's staff); and followers (any, modded ones too) who are in the hold now and not following you. Nobody already
		// housed, moved, or in jail
		std::vector<Candidate> FindTenants(int a_hold)
		{
			CountResidents(false, 5s);
			std::vector<Candidate> out;
			std::set<RE::FormID> housed;
			std::map<RE::FormID, RE::FormID> houseOf;
			for (auto& [cell, list] : g_lives) {
				for (const auto& w : list) {
					housed.insert(w.actor->GetFormID());
					houseOf[w.actor->GetFormID()] = cell;
				}
			}
			for (auto& [cell, st] : g_state) {
				const auto* i = InfoOf(cell);
				if (!i || i->hold != a_hold) {
					continue;
				}
				for (auto id : st.evicted) {
					auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
					if (a && !a->IsDead(false)) {
						auto* base = a->GetActorBase();
						out.push_back({ id, a->GetDisplayFullName(), InKind::IsMinor(a), base && base->IsFemale(), 0, HouseName(*i), cell });
					}
				}
			}
			auto*        player = RE::PlayerCharacter::GetSingleton();
			auto*        npcKw = RE::TESForm::LookupByID<RE::BGSKeyword>(0x00013794);  // ActorTypeNPC
			auto*        potential = RE::TESForm::LookupByID<RE::TESFaction>(0x0005C84D);  // PotentialFollowerFaction
			auto*        current = RE::TESForm::LookupByID<RE::TESFaction>(0x0005C84E);    // CurrentFollowerFaction
			const auto& [map, lock] = RE::TESForm::GetAllForms();
			RE::BSReadLockGuard guard(lock);
			if (map) for (auto& [fid, form] : *map) {
				if (!form || form->GetFormType() != RE::FormType::ActorCharacter) {
					continue;
				}
				auto* a = form->As<RE::Actor>();
				auto* base = a ? a->GetActorBase() : nullptr;
				if (!a || !base || a == player || a->IsDead(false) || a->IsDeleted() || a->IsDisabled() ||
					g_moves.contains(a->GetFormID()) || Jailed(a->GetFormID()) || a->IsPlayerTeammate() || a->IsGuard() || g_others.contains(a->GetFormID())) {
					continue;
				}
				if (npcKw && !a->HasKeyword(npcKw)) {
					continue;
				}
				if (std::ranges::any_of(out, [&](const Candidate& c) { return c.id == a->GetFormID(); })) {
					continue;
				}
				const auto name = [](RE::BGSLocation* l) { return std::string(l && l->GetFullName() ? l->GetFullName() : ""); };
				// an orphan of this hold: a child you could adopt (Hearthfire's, even in Honorhall), not yet adopted, and not
				// already given a house
				if (base->IsUnique() && IsOrphan(a)) {
					auto* whose = a->GetEditorLocation() ? a->GetEditorLocation() : a->GetCurrentLocation();
					if (housed.contains(a->GetFormID()) || !whose || Holds::HoldOf(whose) != a_hold) {
						continue;
					}
					const auto hc = houseOf.find(a->GetFormID());
					const auto* hi = hc != houseOf.end() ? InfoOf(hc->second) : nullptr;
					auto*       where = a->GetEditorLocation() ? a->GetEditorLocation() : a->GetCurrentLocation();
					out.push_back({ a->GetFormID(), a->GetDisplayFullName(), true, base->IsFemale(), 4, hi ? HouseName(*hi) : name(where), hc != houseOf.end() ? hc->second : 0 });
					continue;
				}
				auto*      loc = a->GetEditorLocation();
				if (housed.contains(a->GetFormID())) {
					continue;
				}
				// a follower (PotentialFollowerFaction / CurrentFollowerFaction: modded ones join them too), here now
				const bool follower = (potential && a->IsInFaction(potential)) || (current && a->IsInFaction(current));
				if (follower) {
					auto* here = a->GetCurrentLocation();
					if (here && Holds::HoldOf(here) == a_hold) {
						out.push_back({ a->GetFormID(), a->GetDisplayFullName(), InKind::IsMinor(a), base->IsFemale(), 3, name(here), 0 });
					}
					continue;
				}
				if (!base->IsUnique() || !loc || Holds::HoldOf(loc) != a_hold) {
					continue;
				}
				if (HasAny(loc, g_kwInn)) {
					if (!KeepsInn(a, loc)) {
						out.push_back({ a->GetFormID(), a->GetDisplayFullName(), InKind::IsMinor(a), base->IsFemale(), 2, name(loc), 0 });
					}
					continue;
				}
				if (HasAny(loc, g_kwNot) || HasAny(loc, g_kwHouse) || HasAny(loc, g_kwShop) || HasAny(loc, g_kwFarm)) {
					continue;
				}
				out.push_back({ a->GetFormID(), a->GetDisplayFullName(), InKind::IsMinor(a), base->IsFemale(), 1, name(loc), 0 });
			}
			std::ranges::sort(out, [](const Candidate& x, const Candidate& y) { return x.kind != y.kind ? x.kind < y.kind : x.name < y.name; });
			return out;
		}

		// ---------------------------------------------------------------- the debt collector: the hold's housecarl
		// Found by their crime faction (Housecarl<Town>CrimeFaction; the Hearthfire three in Hearthfires.esm)
		struct Carl
		{
			RE::FormID  faction;
			const char* file;
		};
		constexpr std::array<Carl, Holds::kCount> kCarls{ {
			{ 0x10336E, "Skyrim.esm" },     // Whiterun: Lydia
			{ 0x10336D, "Skyrim.esm" },     // Haafingar: Jordis
			{ 0x10336F, "Skyrim.esm" },     // Eastmarch: Calder
			{ 0x10336C, "Skyrim.esm" },     // The Rift: Iona
			{ 0x10336B, "Skyrim.esm" },     // The Reach: Argis
			{ 0x005211, "Hearthfires.esm" },// Falkreath: Rayya
			{ 0x005212, "Hearthfires.esm" },// Hjaalmarch: Valdimar
			{ 0x005213, "Hearthfires.esm" },// The Pale: Gregor
			{ 0, nullptr },                 // Winterhold: none
		} };
		std::array<RE::FormID, Holds::kCount> g_carl{};  // the housecarl found (0: not yet / none)

		RE::Actor* Housecarl(int a_hold)
		{
			if (a_hold < 0 || a_hold >= static_cast<int>(Holds::kCount) || !kCarls[static_cast<std::size_t>(a_hold)].file) {
				return nullptr;
			}
			auto& found = g_carl[static_cast<std::size_t>(a_hold)];
			if (found) {
				return RE::TESForm::LookupByID<RE::Actor>(found);
			}
			static std::array<bool, Holds::kCount> looked{};
			if (looked[static_cast<std::size_t>(a_hold)]) {
				return nullptr;  // (searched once: none)
			}
			looked[static_cast<std::size_t>(a_hold)] = true;
			auto* dh = RE::TESDataHandler::GetSingleton();
			const auto& c = kCarls[static_cast<std::size_t>(a_hold)];
			auto* fac = dh ? dh->LookupForm<RE::TESFaction>(c.faction, c.file) : nullptr;
			if (!fac) {
				return nullptr;
			}
			const auto& [map, lock] = RE::TESForm::GetAllForms();
			RE::BSReadLockGuard guard(lock);
			if (map) for (auto& [fid, form] : *map) {
				if (!form || form->GetFormType() != RE::FormType::ActorCharacter) {
					continue;
				}
				// (read from the base record only: actors of every mod pass here, some not set up yet, whose own faction
				// data can't be read safely; a housecarl's faction is on their base record)
				auto* a = form->As<RE::Actor>();
				auto* base = a && form->IsInitialized() && !a->IsDeleted() ? a->GetActorBase() : nullptr;
				if (!base || !base->IsUnique()) {
					continue;
				}
				bool ours = base->crimeFaction == fac;
				for (const auto& r : base->factions) {
					ours = ours || r.faction == fac;
				}
				if (ours) {
					found = a->GetFormID();
					return a;
				}
			}
			return nullptr;
		}

		// Where you're Thane: the game's Thane flags (Holds::Check); and, for a mod that names you Thane some other way,
		// the hold's housecarl given to you (the five the Jarls give a Thane: in PotentialFollowerFaction, or
		// following you; not Hearthfire's three, who come with a house, not a title)
		std::array<Holds::Now, Holds::kCount> ThaneNow()
		{
			auto        now = Holds::Check();
			static auto* potential = RE::TESForm::LookupByID<RE::TESFaction>(0x0005C84D);
			for (std::size_t h = 0; h < Holds::kCount; ++h) {
				if (now[h].thane || !kCarls[h].file || std::string_view(kCarls[h].file) != "Skyrim.esm") {
					continue;
				}
				auto* carl = Housecarl(static_cast<int>(h));
				if (carl && !carl->IsDead(false) && (carl->IsPlayerTeammate() || (potential && carl->IsInFaction(potential)))) {
					now[h].thane = true;
					static std::array<bool, Holds::kCount> said{};
					if (!said[h]) {
						said[h] = true;
						spdlog::info("{}: Thane by its housecarl {} (the Thane flags aren't set: a mod's way)", Holds::kHolds[h].title, carl->GetDisplayFullName());
					}
				}
			}
			return now;
		}

		// 0 none in this hold, 1 ready, 2 following you (not collecting), 3 dead
		int CarlState(int a_hold)
		{
			auto* a = Housecarl(a_hold);
			return !a ? 0 : a->IsDead(false) ? 3 : a->IsPlayerTeammate() ? 2 : 1;
		}

		bool InGameNow()
		{
			auto* ui = RE::UI::GetSingleton();
			auto* player = RE::PlayerCharacter::GetSingleton();
			return g_ready && g_inGame && ui && player && player->Is3DLoaded() && !ui->IsMenuOpen(RE::MainMenu::MENU_NAME) &&
			       !ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME);
		}

		// ---------------------------------------------------------------- testing: the thane flags (as Thane Stipend's)
		bool SetFlag(const char* a_prop, std::int32_t a_value)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			auto* policy = vm ? vm->GetObjectHandlePolicy() : nullptr;
			auto* favor = RE::TESForm::LookupByID<RE::TESQuest>(Holds::kFavorJarlsMakeFriends);
			if (!policy || !favor) {
				return false;
			}
			RE::BSTSmartPointer<RE::BSScript::Object> obj;
			const auto handle = policy->GetHandleForObject(RE::TESQuest::FORMTYPE, favor);
			if (handle == policy->EmptyHandle() || !vm->FindBoundObject(handle, "FavorJarlsMakeFriendsScript", obj) || !obj) {
				return false;
			}
			RE::BSScript::Variable* v = obj->GetProperty(a_prop);
			if (!v) {
				v = obj->GetVariable(fmt::format("::{}_var", a_prop).c_str());
			}
			if (!v) {
				return false;
			}
			v->SetSInt(a_value);
			return true;
		}

		// ---------------------------------------------------------------- overdue: the pay-in-kind line
		// The grown-ups of overdue households are kept in TLOverdueFaction (whose members are offered "You can pay your
		// taxes in other ways."), while they're loaded: added when they owe, taken out when they don't (forgiven, paid,
		// kicked out, the hold no longer yours, paying in kind switched off)
		RE::TESFaction* g_overdueFaction = nullptr;
		RE::FormID      g_payInKindInfo = 0;
		RE::FormID      g_buyBackInfo = 0;
		RE::FormID      g_earnBackInfo = 0;
		RE::TESGlobal*  g_returnPrice = nullptr;  // TLReturnPrice: shown in "Pay me <price> gold and you can go home."
		RE::TESGlobal*  g_inKindOn = nullptr;     // TLInKindOn: the kicked-out's in-kind line shows while it's 1
		RE::TESGlobal*  g_favorsWomen = nullptr;  // TLFavorsWomen / TLFavorsMen: who the lines show to (Settings' "with")
		RE::TESGlobal*  g_favorsMen = nullptr;

		// Following you to a spot: whoever said yes to a scene follows you (TLEscortFaction gates TLEscortQuest's follow,
		// its one alias filled with them) until you tell them the spot is good enough (held still there, then the scene)
		// or send them off. One at a time
		RE::TESFaction* g_escortFaction = nullptr;
		RE::TESQuest*   g_escortQuest = nullptr;
		RE::FormID      g_spotInfo = 0;
		RE::FormID      g_neverMindInfo = 0;
		RE::FormID      g_escort = 0;

		// the game's own "don't move" (Actor.SetDontMove), as OStim sets it on its scene's actors
		void SetDontMove(RE::Actor* a, bool a_on)
		{
			using func_t = bool(RE::Actor*, bool);
			static REL::Relocation<func_t> func{ RELOCATION_ID(36490, 37489) };
			func(a, a_on);
		}
		void StopMovement(RE::Actor* a)
		{
			using func_t = void(RE::Actor*);
			static REL::Relocation<func_t> func{ RELOCATION_ID(36802, 37818) };
			func(a);
		}

		RE::BGSRefAlias* EscortAlias()
		{
			if (!g_escortQuest) {
				return nullptr;
			}
			for (auto* al : g_escortQuest->aliases) {
				if (al && al->GetVMTypeID() == RE::BGSRefAlias::VMTYPEID) {
					return static_cast<RE::BGSRefAlias*>(al);
				}
			}
			return nullptr;
		}

		bool EscortQuestRunning()
		{
			if (!g_escortQuest) {
				return false;
			}
			if (!g_escortQuest->IsRunning()) {
				if (!g_escortQuest->IsStarting() && !g_escortQuest->IsStopping()) {
					const bool ok = g_escortQuest->Start();
					spdlog::info("The escort quest wasn't running: started ({})", ok ? "ok" : "it said no");
				}
				return false;
			}
			return true;
		}

		// no longer following (sent off, or the scene fell through): free to move and go about their life again
		void Release(RE::Actor* a)
		{
			if (!a) {
				return;
			}
			if (g_escortFaction && a->IsInFaction(g_escortFaction)) {
				a->RemoveFromFaction(g_escortFaction);
			}
			SetDontMove(a, false);
			a->EvaluatePackage(true, false);
			if (g_escort == a->GetFormID()) {
				g_escort = 0;
			}
			spdlog::info("Escort: {} ({:08X}) no longer follows you", a->GetDisplayFullName(), a->GetFormID());
		}

		// follows you to a spot of your choosing
		bool Escort(RE::Actor* a, std::string& a_msg)
		{
			if (!a || !g_escortFaction || !EscortAlias()) {
				a_msg = Lang::T("msg.noEsp");
				return false;
			}
			if (auto why = InKind::Why(a); !why.empty()) {
				a_msg = Lang::F("kind.cant", a->GetDisplayFullName(), why);
				return false;
			}
			if (!EscortQuestRunning()) {
				a_msg = Lang::F("kind.notReady", a->GetDisplayFullName());
				return false;
			}
			if (g_escort && g_escort != a->GetFormID()) {
				Release(RE::TESForm::LookupByID<RE::Actor>(g_escort));
			}
			auto* al = EscortAlias();
			al->ForceRefTo(a);
			if (al->GetReference() != a) {
				a_msg = Lang::F("kind.notReady", a->GetDisplayFullName());
				return false;
			}
			a->AddToFaction(g_escortFaction, 0);
			if (auto* avo = a->AsActorValueOwner(); avo && avo->GetActorValue(RE::ActorValue::kWaitingForPlayer) > 0.0f) {
				avo->SetActorValue(RE::ActorValue::kWaitingForPlayer, 0.0f);  // (the follow waits while it's 1)
			}
			SetDontMove(a, false);
			a->EvaluatePackage(true, false);
			g_escort = a->GetFormID();
			a_msg = Lang::F("kind.follow", a->GetDisplayFullName());
			spdlog::info("Escort: {} ({:08X}) follows you to a spot", a->GetDisplayFullName(), a->GetFormID());
			return true;
		}

		// "I think this spot is good enough.": held where they stand until OStim takes them (it sets the same, and lets go
		// at the scene's end)
		void Hold(RE::Actor* a)
		{
			if (!a) {
				return;
			}
			SetDontMove(a, true);
			StopMovement(a);
			spdlog::info("Escort: {} ({:08X}) waits right there", a->GetDisplayFullName(), a->GetFormID());
		}

		// the scene began: the follow's done (OStim holds them now)
		void EscortStarted()
		{
			if (auto* a = g_escort ? RE::TESForm::LookupByID<RE::Actor>(g_escort) : nullptr; a && g_escortFaction) {
				a->RemoveFromFaction(g_escortFaction);
			}
			g_escort = 0;
		}

		// the scene never began: let them go
		void EscortFailed()
		{
			if (auto* a = g_escort ? RE::TESForm::LookupByID<RE::Actor>(g_escort) : nullptr) {
				const std::string name = a->GetDisplayFullName();
				Release(a);
				Notify(Lang::F("kind.fellThrough", name));
			}
			g_escort = 0;
		}

		// once a tick: whoever's following (found again after a load), let go if they died
		void EscortTick()
		{
			if (!g_escortFaction) {
				return;
			}
			if (!g_escort) {
				auto* al = EscortAlias();
				auto* r = al ? al->GetReference() : nullptr;
				auto* a = r ? r->As<RE::Actor>() : nullptr;
				if (a && a->IsInFaction(g_escortFaction) && !InKind::Busy()) {
					g_escort = a->GetFormID();
					SetDontMove(a, false);  // (a load between "this spot" and the scene: following again)
				}
				return;
			}
			auto* a = RE::TESForm::LookupByID<RE::Actor>(g_escort);
			if (!a || !a->IsInFaction(g_escortFaction)) {
				g_escort = 0;
			} else if (a->IsDead(false)) {
				Release(a);
			}
		}

		// someone kicked out under the crosshair: their price in TLReturnPrice, before the dialogue's topics are read
		class CrosshairSink final : public RE::BSTEventSink<SKSE::CrosshairRefEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const SKSE::CrosshairRefEvent* a_e, RE::BSTEventSource<SKSE::CrosshairRefEvent>*) override
			{
				auto* a = a_e && a_e->crosshairRef ? a_e->crosshairRef->As<RE::Actor>() : nullptr;
				if (a && g_returnPrice && g_evictedFaction && a->IsInFaction(g_evictedFaction)) {
					const auto cell = KickedOutOf(a->GetFormID());
					g_returnPrice->value = static_cast<float>(cell ? BackPrice(cell) : 0);
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		void SyncOverdue()
		{
			if (!g_overdueFaction) {
				return;
			}
			std::unordered_set<RE::FormID> owe;
			if (Config::Get().inKind && InKind::Available() && !g_uninstalled) {
				CountResidents(false, 60s);  // (who lives where hardly changes: counted again a minute later at most)
				for (auto& [cell, list] : g_lives) {
					const auto it = g_state.find(cell);
					const auto* i = InfoOf(cell);
					if (it == g_state.end() || it->second.arrears <= 0 || !i || !g_now[i->hold].thane) {
						continue;
					}
					for (const auto& w : list) {
						if (!InKind::IsMinor(w.actor) && !it->second.evicted.contains(w.actor->GetFormID())) {
							owe.insert(w.actor->GetFormID());
						}
					}
				}
			}
			auto* pl = RE::ProcessLists::GetSingleton();
			if (!pl) {
				return;
			}
			for (auto* list : { &pl->highActorHandles, &pl->middleHighActorHandles }) {
				for (auto& h : *list) {
					auto a = h.get();
					if (!a) {
						continue;
					}
					const bool want = owe.contains(a->GetFormID()) && !InKind::IsMinor(a.get()) && InKind::Offers(a.get());  // (never a child; women, men or both)
					const bool in = a->IsInFaction(g_overdueFaction);
					if (want && !in) {
						a->AddToFaction(g_overdueFaction, 0);
					} else if (!want && in) {
						a->RemoveFromFaction(g_overdueFaction);
					}
				}
			}
		}

		// Talking to someone kicked out or overdue: what Hearthlord's lines would need, in the log (why a line isn't
		// offered: their faction ranks, TLInKindOn, and each line's own conditions as the game reads them)
		void LogTalk(RE::Actor* a)
		{
			if (!a || !g_evictedFaction) {
				return;
			}
			const bool kicked = a->IsInFaction(g_evictedFaction);
			const bool overdue = g_overdueFaction && a->IsInFaction(g_overdueFaction);
			if (!kicked && !overdue) {
				return;
			}
			auto* player = RE::PlayerCharacter::GetSingleton();
			std::string lines;
			for (const auto& [name, id] : { std::pair{ "pay in kind", g_payInKindInfo }, std::pair{ "buy back", g_buyBackInfo }, std::pair{ "earn back", g_earnBackInfo } }) {
				auto* info = id ? RE::TESForm::LookupByID<RE::TESTopicInfo>(id) : nullptr;
				lines += fmt::format("; {} {:08X}: {}", name, id, !info ? "not loaded" : info->objConditions.IsTrue(a, player) ? "offered" : "conditions say no");
			}
			spdlog::info("Talk: {} ({:08X}) kicked out {} (rank {}), overdue {}, child {}, TLInKindOn {}, quest {}{}", a->GetDisplayFullName(),
				a->GetFormID(), kicked, a->GetFactionRank(g_evictedFaction, false), overdue, InKind::IsMinor(a), g_inKindOn ? g_inKindOn->value : -1.0f,
				g_quest && g_quest->IsRunning() ? "running" : "NOT running", lines);
		}

		class DialogueSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_e, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				if (a_e && a_e->opening && a_e->menuName == RE::DialogueMenu::MENU_NAME) {
					Queue([] {
						auto* mtm = RE::MenuTopicManager::GetSingleton();
						auto  who = mtm ? mtm->speaker.get() : RE::NiPointer<RE::TESObjectREFR>{};
						LogTalk(who ? who->As<RE::Actor>() : nullptr);
					});
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// An answer to one of the lines said (each a goodbye): what follows, once the dialogue's closed
		enum class Said { kPayInKind, kBuyBack, kEarnBack, kSpot, kNeverMind, kJailDeal };
		RE::FormID g_jailDealInfo = 0;
		// what whoever's following you to a spot agreed to (kPay: overdue taxes; kEarn: their way home; kJail: out of jail)
		enum class For { kPay, kEarn, kJail };
		For g_escortFor = For::kPay;

		void AfterTalk(Said a_line, RE::FormID a_actor);

		class TopicSink final : public RE::BSTEventSink<RE::TESTopicInfoEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::TESTopicInfoEvent* a_e, RE::BSTEventSource<RE::TESTopicInfoEvent>*) override
			{
				if (!a_e || a_e->type.get() != RE::TESTopicInfoEvent::TopicInfoEventType::kTopicEnd || !a_e->topicInfoFormID) {
					return RE::BSEventNotifyControl::kContinue;
				}
				Said line;
				if (a_e->topicInfoFormID == g_payInKindInfo) {
					line = Said::kPayInKind;
				} else if (a_e->topicInfoFormID == g_buyBackInfo) {
					line = Said::kBuyBack;
				} else if (a_e->topicInfoFormID == g_earnBackInfo) {
					line = Said::kEarnBack;
				} else if (a_e->topicInfoFormID == g_spotInfo) {
					line = Said::kSpot;
				} else if (a_e->topicInfoFormID == g_neverMindInfo) {
					line = Said::kNeverMind;
				} else if (a_e->topicInfoFormID == g_jailDealInfo) {
					line = Said::kJailDeal;
				} else {
					return RE::BSEventNotifyControl::kContinue;
				}
				auto* a = a_e->speakerRef ? a_e->speakerRef->As<RE::Actor>() : nullptr;
				if (!a) {
					return RE::BSEventNotifyControl::kContinue;
				}
				const RE::FormID id = a->GetFormID();
				spdlog::info("Talk: {} answered ({})", a->GetDisplayFullName(), static_cast<int>(line));
				if (line == Said::kSpot) {
					Queue([id] { Hold(RE::TESForm::LookupByID<RE::Actor>(id)); });  // (still, from the moment they answer)
				}
				std::thread([id, line] {
					for (int n = 0; n < 300; ++n) {
						std::this_thread::sleep_for(100ms);
						auto* ui = RE::UI::GetSingleton();
						if (ui && !ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) && !ui->GameIsPaused()) {
							std::this_thread::sleep_for(400ms);
							Queue([id, line] { AfterTalk(line, id); });
							return;
						}
					}
				}).detach();
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// ---------------------------------------------------------------- the co-save
		void WriteStr(SKSE::SerializationInterface* a_intfc, const std::string& a_s)
		{
			const auto n = static_cast<std::uint16_t>((std::min)(a_s.size(), std::size_t{ 0xFFFF }));
			a_intfc->WriteRecordData(n);
			if (n) {
				a_intfc->WriteRecordData(a_s.data(), n);
			}
		}
		std::string ReadStr(SKSE::SerializationInterface* a_intfc)
		{
			std::uint16_t n = 0;
			a_intfc->ReadRecordData(n);
			std::string s(n, '\0');
			if (n) {
				a_intfc->ReadRecordData(s.data(), n);
			}
			return s;
		}

		void OnSave(SKSE::SerializationInterface* a_intfc)
		{
			if (a_intfc->OpenRecord(kRecTaxDay, kCosaveVersion)) {
				a_intfc->WriteRecordData(g_nextTax);
				a_intfc->WriteRecordData(g_collected);
			}
			if (a_intfc->OpenRecord(kRecTest, kCosaveVersion)) {
				a_intfc->WriteRecordData(g_testMask);
			}
			if (a_intfc->OpenRecord(kRecHouse, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_state.size()));
				for (auto& [cell, s] : g_state) {
					a_intfc->WriteRecordData(cell);
					a_intfc->WriteRecordData(s.tax);
					a_intfc->WriteRecordData(s.arrears);
					a_intfc->WriteRecordData(s.paid);
					a_intfc->WriteRecordData(s.lastPaid);
					a_intfc->WriteRecordData(s.lastDue);
					a_intfc->WriteRecordData(s.door);
					a_intfc->WriteRecordData(static_cast<std::uint32_t>(s.evicted.size()));
					for (auto id : s.evicted) {
						a_intfc->WriteRecordData(id);
					}
				}
			}
			if (a_intfc->OpenRecord(kRecOwned, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_owned.size()));
				for (auto cell : g_owned) {
					a_intfc->WriteRecordData(cell);
				}
			}
			if (a_intfc->OpenRecord(kRecBehind, kCosaveVersion)) {
				std::uint32_t n = 0;
				for (auto& [cell, st] : g_state) {
					n += st.behind > 0 ? 1 : 0;
				}
				a_intfc->WriteRecordData(n);
				for (auto& [cell, st] : g_state) {
					if (st.behind > 0) {
						a_intfc->WriteRecordData(cell);
						a_intfc->WriteRecordData(st.behind);
					}
				}
			}
			if (a_intfc->OpenRecord(kRecJail, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_jail.size()));
				for (auto& [id, j] : g_jail) {
					a_intfc->WriteRecordData(id);
					a_intfc->WriteRecordData(j.cell);
					a_intfc->WriteRecordData(j.until);
				}
			}
			if (a_intfc->OpenRecord(kRecClaims, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_claims.size()));
				for (auto& [ref, c] : g_claims) {
					a_intfc->WriteRecordData(ref);
					a_intfc->WriteRecordData(c.owner);
					a_intfc->WriteRecordData(c.by);
					a_intfc->WriteRecordData(c.cell);
					a_intfc->WriteRecordData(static_cast<std::uint8_t>((c.door ? 1 : 0) | (c.back ? 2 : 0)));
				}
			}
			if (a_intfc->OpenRecord(kRecCollect, kCosaveVersion)) {
				std::uint32_t mask = 0;
				for (std::size_t h = 0; h < Holds::kCount; ++h) {
					mask |= g_collect[h] ? (1u << h) : 0u;
				}
				a_intfc->WriteRecordData(mask);
			}
			if (a_intfc->OpenRecord(kRecJarls, kCosaveVersion)) {
				for (std::size_t h = 0; h < Holds::kCount; ++h) {
					a_intfc->WriteRecordData(g_standSide[h]);
				}
			}
			if (a_intfc->OpenRecord(kRecHand, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_others.size()));
				for (auto& [id, o] : g_others) {
					a_intfc->WriteRecordData(id);
					a_intfc->WriteRecordData(o.was);
					a_intfc->WriteRecordData(o.kind);
					a_intfc->WriteRecordData(o.hold);
				}
			}
			if (a_intfc->OpenRecord(kRecUninstall, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint8_t>(g_uninstalled ? 1 : 0));
			}
			if (a_intfc->OpenRecord(kRecMood, kCosaveVersion)) {
				std::uint32_t n = 0;
				for (auto& [cell, st] : g_state) {
					n += (st.mood != 0 || st.ahead != 0) ? 1 : 0;
				}
				a_intfc->WriteRecordData(n);
				for (auto& [cell, st] : g_state) {
					if (st.mood != 0 || st.ahead != 0) {
						a_intfc->WriteRecordData(cell);
						a_intfc->WriteRecordData(st.mood);
						a_intfc->WriteRecordData(st.ahead);
					}
				}
			}
			if (a_intfc->OpenRecord(kRecRepute, kCosaveVersion)) {
				for (std::size_t h = 0; h < Holds::kCount; ++h) {
					a_intfc->WriteRecordData(g_jarlStanding[h]);
					a_intfc->WriteRecordData(g_standFlags[h]);
					a_intfc->WriteRecordData(g_giftWait[h]);
				}
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_townOpinion.size()));
				for (auto& [k, o] : g_townOpinion) {
					a_intfc->WriteRecordData(k);
					a_intfc->WriteRecordData(o);
				}
			}
			if (a_intfc->OpenRecord(kRecAccount, 3)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_account.size()));
				for (auto& l : g_account) {
					a_intfc->WriteRecordData(l.day);
					WriteStr(a_intfc, l.house);
					a_intfc->WriteRecordData(l.hold);
					a_intfc->WriteRecordData(l.paid);
					a_intfc->WriteRecordData(l.shortBy);
					a_intfc->WriteRecordData(static_cast<std::uint8_t>(l.kind ? 1 : 0));
					a_intfc->WriteRecordData(l.jarl);
					a_intfc->WriteRecordData(static_cast<std::uint8_t>(l.note));
				}
			}
			if (a_intfc->OpenRecord(kRecName, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_names.size()));
				for (auto& [cell, name] : g_names) {
					a_intfc->WriteRecordData(cell);
					WriteStr(a_intfc, name);
				}
			}
			if (a_intfc->OpenRecord(kRecMove, kCosaveVersion)) {
				a_intfc->WriteRecordData(static_cast<std::uint32_t>(g_moves.size()));
				for (auto& [id, m] : g_moves) {
					a_intfc->WriteRecordData(id);
					a_intfc->WriteRecordData(m.from);
					a_intfc->WriteRecordData(m.to);
				}
			}
			if (a_intfc->OpenRecord(kRecKind, kCosaveVersion)) {
				std::uint32_t n = 0;
				for (auto& [cell, st] : g_state) {
					n += st.prepaid > 0 ? 1 : 0;
				}
				a_intfc->WriteRecordData(n);
				for (auto& [cell, st] : g_state) {
					if (st.prepaid > 0) {
						a_intfc->WriteRecordData(cell);
						a_intfc->WriteRecordData(st.prepaid);
					}
				}
			}
		}

		void OnRevert(SKSE::SerializationInterface*)
		{
			std::lock_guard lk(g_mtx);
			// (the houses you renamed get their own names back: the next save may not have them renamed)
			for (auto& [cell, o] : g_orig) {
				if (const auto* i = InfoOf(cell)) {
					i->cell->fullName = o.first.c_str();
					if (i->ownLoc && i->loc) {
						i->loc->fullName = o.second.c_str();
					}
				}
			}
			g_orig.clear();
			g_names.clear();
			g_moves.clear();
			g_owned.clear();
			g_jail.clear();
			g_claims.clear();
			g_collect = {};
			g_atInn.clear();
			g_jarlStanding = {};
			g_uninstalled = false;
			g_others.clear();
			g_standSide.fill(-1);
			g_standFlags = {};
			g_giftWait = {};
			g_townOpinion.clear();
			g_state.clear();
			g_account.clear();
			g_pending.clear();
			g_nextTax = -1.0f;
			g_collected = 0;
			g_testMask = 0;
			g_escort = 0;
			g_now = {};
			g_livesDirty = true;
			g_cached = {};
		}

		void OnLoad(SKSE::SerializationInterface* a_intfc)
		{
			std::uint32_t type, version, length;
			auto          resolve = [&](RE::FormID& a_id) {
                RE::FormID now = 0;
                if (a_id && a_intfc->ResolveFormID(a_id, now)) {
                    a_id = now;
                    return true;
                }
                a_id = 0;
                return false;
			};
			while (a_intfc->GetNextRecordInfo(type, version, length)) {
				if (version != kCosaveVersion && !(type == kRecAccount && (version == 2 || version == 3))) {
					continue;
				}
				if (type == kRecTaxDay) {
					a_intfc->ReadRecordData(g_nextTax);
					a_intfc->ReadRecordData(g_collected);
				} else if (type == kRecTest) {
					a_intfc->ReadRecordData(g_testMask);
				} else if (type == kRecHouse) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID cell = 0;
						State      s;
						a_intfc->ReadRecordData(cell);
						a_intfc->ReadRecordData(s.tax);
						a_intfc->ReadRecordData(s.arrears);
						a_intfc->ReadRecordData(s.paid);
						a_intfc->ReadRecordData(s.lastPaid);
						a_intfc->ReadRecordData(s.lastDue);
						a_intfc->ReadRecordData(s.door);
						resolve(s.door);
						std::uint32_t m = 0;
						a_intfc->ReadRecordData(m);
						for (std::uint32_t j = 0; j < m; ++j) {
							RE::FormID id = 0;
							a_intfc->ReadRecordData(id);
							if (resolve(id)) {
								s.evicted.insert(id);
							}
						}
						if (resolve(cell)) {
							g_state[cell] = std::move(s);
						}
					}
				} else if (type == kRecAccount) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						Line l;
						a_intfc->ReadRecordData(l.day);
						l.house = ReadStr(a_intfc);
						a_intfc->ReadRecordData(l.hold);
						a_intfc->ReadRecordData(l.paid);
						a_intfc->ReadRecordData(l.shortBy);
						if (version >= 2) {
							std::uint8_t k = 0;
							a_intfc->ReadRecordData(k);
							l.kind = k != 0;
						}
						if (version >= 3) {
							std::uint8_t note = 0;
							a_intfc->ReadRecordData(l.jarl);
							a_intfc->ReadRecordData(note);
							l.note = note;
						}
						g_account.push_back(std::move(l));
					}
				} else if (type == kRecJarls) {
					for (std::size_t h = 0; h < Holds::kCount; ++h) {
						a_intfc->ReadRecordData(g_standSide[h]);
					}
				} else if (type == kRecHand) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID id = 0, was = 0;
						Other      o;
						a_intfc->ReadRecordData(id);
						a_intfc->ReadRecordData(was);
						a_intfc->ReadRecordData(o.kind);
						a_intfc->ReadRecordData(o.hold);
						if (resolve(id) && resolve(was)) {
							o.was = was;
							g_others[id] = o;
						}
					}
				} else if (type == kRecUninstall) {
					std::uint8_t u = 0;
					a_intfc->ReadRecordData(u);
					g_uninstalled = u != 0;
				} else if (type == kRecMood) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID cell = 0;
						int        mood = 0, ahead = 0;
						a_intfc->ReadRecordData(cell);
						a_intfc->ReadRecordData(mood);
						a_intfc->ReadRecordData(ahead);
						if (resolve(cell)) {
							g_state[cell].mood = mood;
							g_state[cell].ahead = ahead;
						}
					}
				} else if (type == kRecRepute) {
					for (std::size_t h = 0; h < Holds::kCount; ++h) {
						a_intfc->ReadRecordData(g_jarlStanding[h]);
						a_intfc->ReadRecordData(g_standFlags[h]);
						a_intfc->ReadRecordData(g_giftWait[h]);
					}
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID key = 0;
						int        o = 0;
						a_intfc->ReadRecordData(key);
						a_intfc->ReadRecordData(o);
						if (resolve(key)) {
							g_townOpinion[key] = o;
						}
					}
				} else if (type == kRecClaims) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID   ref = 0;
						Claim        c;
						std::uint8_t f = 0;
						a_intfc->ReadRecordData(ref);
						a_intfc->ReadRecordData(c.owner);
						a_intfc->ReadRecordData(c.by);
						a_intfc->ReadRecordData(c.cell);
						a_intfc->ReadRecordData(f);
						c.door = (f & 1) != 0;
						c.back = (f & 2) != 0;
						if (resolve(ref) && resolve(c.cell)) {
							if (c.owner) {
								resolve(c.owner);
							}
							resolve(c.by);
							g_claims[ref] = c;
						}
					}
				} else if (type == kRecCollect) {
					std::uint32_t mask = 0;
					a_intfc->ReadRecordData(mask);
					for (std::size_t h = 0; h < Holds::kCount; ++h) {
						g_collect[h] = (mask & (1u << h)) != 0;
					}
				} else if (type == kRecOwned) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID cell = 0;
						a_intfc->ReadRecordData(cell);
						if (resolve(cell)) {
							g_owned.insert(cell);
						}
					}
				} else if (type == kRecBehind) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID cell = 0;
						int        b = 0;
						a_intfc->ReadRecordData(cell);
						a_intfc->ReadRecordData(b);
						if (resolve(cell)) {
							g_state[cell].behind = b;
						}
					}
				} else if (type == kRecJail) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID id = 0;
						Jail       j;
						a_intfc->ReadRecordData(id);
						a_intfc->ReadRecordData(j.cell);
						a_intfc->ReadRecordData(j.until);
						j.placed = true;
						if (resolve(id) && resolve(j.cell)) {
							g_jail[id] = j;
						}
					}
				} else if (type == kRecName) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID cell = 0;
						a_intfc->ReadRecordData(cell);
						std::string name = ReadStr(a_intfc);
						if (resolve(cell) && !name.empty()) {
							g_names[cell] = std::move(name);
						}
					}
				} else if (type == kRecMove) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID id = 0;
						Move       m;
						a_intfc->ReadRecordData(id);
						a_intfc->ReadRecordData(m.from);
						a_intfc->ReadRecordData(m.to);
						if (resolve(id) && resolve(m.to)) {
							resolve(m.from);
							g_moves[id] = m;
						}
					}
				} else if (type == kRecKind) {
					std::uint32_t n = 0;
					a_intfc->ReadRecordData(n);
					for (std::uint32_t k = 0; k < n; ++k) {
						RE::FormID cell = 0;
						int        pre = 0;
						a_intfc->ReadRecordData(cell);
						a_intfc->ReadRecordData(pre);
						if (resolve(cell)) {
							g_state[cell].prepaid = std::clamp(pre, 0, 1);
						}
					}
				}
			}
			int out = 0;
			for (auto& [c, s] : g_state) {
				out += static_cast<int>(s.evicted.size());
			}
			spdlog::info("Loaded: {} houses kept, {} kicked out, next tax day day {:.2f}", g_state.size(), out, g_nextTax);
		}

		std::vector<std::function<void()>> g_queue;
		std::mutex                         g_qMx;
	}

	// ==================================================================== the public part
	void Install()
	{
		auto* ser = SKSE::GetSerializationInterface();
		ser->SetUniqueID(kCosaveId);
		ser->SetSaveCallback(OnSave);
		ser->SetLoadCallback(OnLoad);
		ser->SetRevertCallback(OnRevert);
	}

	bool OnDataLoaded()
	{
		g_gold = RE::TESForm::LookupByID<RE::TESBoundObject>(Holds::kGold);
		auto* link = Local(EspIds::kLinkKeyword);
		auto* fac = Local(EspIds::kEvictedFaction);
		auto* quest = Local(EspIds::kHomelessQuest);
		g_link = link ? link->As<RE::BGSKeyword>() : nullptr;
		g_evictedFaction = fac ? fac->As<RE::TESFaction>() : nullptr;
		g_quest = quest ? quest->As<RE::TESQuest>() : nullptr;
		auto* movedf = Local(EspIds::kMovedFaction);
		g_movedFaction = movedf ? movedf->As<RE::TESFaction>() : nullptr;
		auto* innf = Local(EspIds::kInnFaction);
		auto* innk = Local(EspIds::kInnLink);
		auto* deal = Local(EspIds::kJailDealInfo);
		g_innFaction = innf ? innf->As<RE::TESFaction>() : nullptr;
		g_innLink = innk ? innk->As<RE::BGSKeyword>() : nullptr;
		g_jailDealInfo = deal ? deal->GetFormID() : Ours(EspIds::kJailDealInfo);
		auto* overdue = Local(EspIds::kOverdueFaction);
		auto* info = Local(EspIds::kPayInKindInfo);
		g_overdueFaction = overdue ? overdue->As<RE::TESFaction>() : nullptr;
		g_payInKindInfo = info ? info->GetFormID() : Ours(EspIds::kPayInKindInfo);  // (an info may not be in the form map: its id will do)
		auto* buy = Local(EspIds::kBuyBackInfo);
		auto* earn = Local(EspIds::kEarnBackInfo);
		auto* price = Local(EspIds::kReturnPrice);
		auto* on = Local(EspIds::kInKindOn);
		g_buyBackInfo = buy ? buy->GetFormID() : Ours(EspIds::kBuyBackInfo);
		g_earnBackInfo = earn ? earn->GetFormID() : Ours(EspIds::kEarnBackInfo);
		g_returnPrice = price ? price->As<RE::TESGlobal>() : nullptr;
		g_inKindOn = on ? on->As<RE::TESGlobal>() : nullptr;
		if (auto* f = Local(EspIds::kFavorsWomen)) {
			g_favorsWomen = f->As<RE::TESGlobal>();
		}
		if (auto* m = Local(EspIds::kFavorsMen)) {
			g_favorsMen = m->As<RE::TESGlobal>();
		}
		auto* escort = Local(EspIds::kEscortFaction);
		auto* equest = Local(EspIds::kEscortQuest);
		auto* spot = Local(EspIds::kSpotInfo);
		auto* never = Local(EspIds::kNeverMindInfo);
		g_escortFaction = escort ? escort->As<RE::TESFaction>() : nullptr;
		g_escortQuest = equest ? equest->As<RE::TESQuest>() : nullptr;
		g_spotInfo = spot ? spot->GetFormID() : Ours(EspIds::kSpotInfo);
		g_neverMindInfo = never ? never->GetFormID() : Ours(EspIds::kNeverMindInfo);
		if (auto* src = SKSE::GetCrosshairRefEventSource()) {
			static CrosshairSink s_crosshair;
			src->AddEventSink(&s_crosshair);
		}
		if (auto* ui = RE::UI::GetSingleton()) {
			static DialogueSink s_dialogue;
			ui->AddEventSink<RE::MenuOpenCloseEvent>(&s_dialogue);
		}
		if (auto* src = RE::ScriptEventSourceHolder::GetSingleton()) {
			static TopicSink s_topics;
			src->AddEventSink<RE::TESTopicInfoEvent>(&s_topics);
		}
		g_centre = RE::TESForm::LookupByEditorID<RE::BGSLocationRefType>("LocationCenterMarker");
		if (!g_centre) {
			spdlog::warn("LocationCenterMarker not found: those kicked out wait by their house's door");
		}
		g_kwHouse = Keywords({ "LocTypeDwelling", "LocTypeHouse" });
		g_kwShop = Keywords({ "LocTypeStore" });
		g_kwFarm = Keywords({ "LocTypeFarm" });
		g_kwInn = Keywords({ "LocTypeInn" });
		g_kwSettled = Keywords({ "LocTypeCity", "LocTypeTown", "LocTypeSettlement", "LocTypeHabitation" });
		g_kwTown = Keywords({ "LocTypeCity", "LocTypeTown", "LocTypeSettlement" });
		g_kwCity = Keywords({ "LocTypeCity" });
		g_kwNot = Keywords({ "LocTypePlayerHouse", "LocTypeCastle", "LocTypeJail", "LocTypeBarracks", "LocTypeTemple",
			"LocTypeGuild", "LocTypeDungeon", "LocTypeMine", "LocTypeShip", "LocTypeOrcStronghold", "LocTypeMilitaryFort",
			"LocTypeMilitaryCamp", "LocTypeStewardsDwelling", "LocTypeJarlsDwelling" });
		const bool holds = Holds::Init();
		// Hearthlord.esp: without it the rolls and the taxes still work; kicking out and the dialogue lines don't
		const std::pair<const char*, bool> forms[]{ { "TLHomelessLink", g_link != nullptr }, { "TLEvictedFaction", g_evictedFaction != nullptr },
			{ "TLHomelessQuest", g_quest != nullptr }, { "TLOverdueFaction", g_overdueFaction != nullptr }, { "the pay-in-kind line", g_payInKindInfo != 0 },
			{ "the buy-back line", g_buyBackInfo != 0 }, { "the earn-back line", g_earnBackInfo != 0 }, { "TLReturnPrice", g_returnPrice != nullptr },
			{ "TLInKindOn", g_inKindOn != nullptr }, { "TLEscortFaction", g_escortFaction != nullptr }, { "TLEscortQuest", g_escortQuest != nullptr }, { "TLMovedFaction", g_movedFaction != nullptr }, { "TLInnFaction", g_innFaction != nullptr }, { "TLInnLink", g_innLink != nullptr } };
		std::string missing;
		for (const auto& [name, ok] : forms) {
			if (!ok) {
				missing += fmt::format("{}{}", missing.empty() ? "" : ", ", name);
			}
		}
		auto* dh = RE::TESDataHandler::GetSingleton();
		const bool loaded = dh && dh->LookupModByName(EspIds::kPlugin);
		g_espOk = missing.empty();
		if (!g_espOk) {
			spdlog::critical("{} {}: kicking out and the dialogue lines are off ({} not found). Tenants and the taxes still work.",
				EspIds::kPlugin, loaded ? "is out of date" : "isn't enabled in the load order", missing);
		}
		if (!holds || !g_gold) {
			spdlog::critical("Skyrim.esm forms not found (FavorJarlsMakeFriends, GovRuling, Gold): Hearthlord does nothing");
			return false;
		}
		g_ready = true;
		spdlog::info("Ready");
		return true;
	}

	void OnGameLoaded()
	{
		g_inGame = true;
		Queue([] {
			g_livesDirty = true;
			if (g_ready) {
				Reapply();
			}
		});
	}

	void Say(const std::string& a_text) { Notify(a_text); }

	void Queue(std::function<void()> a_fn)
	{
		{
			std::scoped_lock lk(g_qMx);
			g_queue.push_back(std::move(a_fn));
		}
		SKSE::GetTaskInterface()->AddTask([] {
			std::vector<std::function<void()>> q;
			{
				std::scoped_lock lk(g_qMx);
				q.swap(g_queue);
			}
			for (auto& f : q) {
				f();
			}
		});
	}

	void Tick()
	{
		if (!InGameNow()) {
			return;
		}
		g_now = ThaneNow();
		JarlTick();
		if (g_uninstalled) {
			// (idle: only what's still being given back, and no one left overdue)
			ClaimTick();
			SyncOverdue();
			if (g_inKindOn) {
				g_inKindOn->value = 0.0f;
			}
			return;
		}
		PendingTick();
		JailTick(GameDays());
		ClaimTick();
		FollowTick();
		InnTick();
		{
			static int n = 0;
			if (++n % 5 == 0) {  // (every ten seconds or so)
				AdoptedTick();
			}
		}
		SyncOverdue();
		EscortTick();
		Portraits::Tick();
		if (g_inKindOn) {
			g_inKindOn->value = Config::Get().inKind && InKind::Available() ? 1.0f : 0.0f;
		}
		if (g_favorsWomen && g_favorsMen) {
			const int with = Config::Get().favorsWith;
			g_favorsWomen->value = with != 2 ? 1.0f : 0.0f;
			g_favorsMen->value = with != 1 ? 1.0f : 0.0f;
		}
		const float now = GameDays();
		const bool  otherDay = static_cast<std::int64_t>(std::floor(g_nextTax)) % 7 != Config::Get().taxDay;
		if (g_nextTax < 0.0f || g_nextTax > now + 7.5f || otherDay) {
			g_nextTax = NextTaxDay(now);
			spdlog::info("Next tax day: day {:.2f} ({})", g_nextTax, Config::kDays[Config::Get().taxDay]);
		} else if (now >= g_nextTax) {
			const int days = 1 + static_cast<int>(std::floor((now - g_nextTax) / 7.0f));
			Collect((std::min)(days, Config::Get().backPayWeeks), now);
			g_nextTax += 7.0f * static_cast<float>(days);
		}
		// (the menu's copy, now and then: only while the menu's reading it, since counting the residents goes through
		// every actor in the game)
		static auto last = std::chrono::steady_clock::time_point{};
		const auto  asked = std::chrono::steady_clock::time_point(std::chrono::steady_clock::duration(g_cacheAsked.load()));
		if (std::chrono::steady_clock::now() - asked < 10s && std::chrono::steady_clock::now() - last > 3s) {
			last = std::chrono::steady_clock::now();
			Refresh();
		}
	}

	View Snapshot()
	{
		View v;
		v.ready = g_ready && g_inGame;
		if (!v.ready) {
			return v;
		}
		for (auto& [id, o] : g_others) {
			auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
			if (!a) {
				continue;
			}
			const auto* i = InfoOf(o.was);
			auto*       base = a->GetActorBase();
			// where they are now: the cell they're in (a named interior), and the place
			std::string now;
			auto*       cell = a->GetParentCell();
			auto*       loc = a->GetCurrentLocation();
			const char* cn = cell && cell->IsInteriorCell() ? cell->GetFullName() : nullptr;
			const char* ln = loc ? loc->GetFullName() : nullptr;
			if (cn && *cn) {
				now = ln && *ln && std::string_view(ln) != cn ? fmt::format("{}, {}", cn, ln) : std::string(cn);
			} else if (ln && *ln) {
				now = ln;
			}
			v.others.push_back({ id, a->GetDisplayFullName(), o.hold, InKind::IsMinor(a), base && base->IsFemale(), now,
				i ? Lang::F(o.kind == 2 ? "other.was.out" : "other.was.moved", HouseName(*i)) : std::string{} });
		}
		g_now = ThaneNow();
		CountResidents(false);
		v.now = GameDays();
		v.daysToTaxDay = g_nextTax >= 0.0f ? (std::max)(0.0f, g_nextTax - v.now) : 0.0f;
		v.collected = g_collected;
		v.slotsFree = SlotsFree();
		v.uninstalled = g_uninstalled;
		for (std::size_t h = 0; h < Holds::kCount; ++h) {
			v.holds.push_back({ static_cast<int>(h), g_now[h].thane, Holds::Title(h), Holds::JarlName(h, g_now[h].side), StandingOf(static_cast<int>(h)), CollectorOf(static_cast<int>(h)) });
		}
		for (const auto& i : g_catalog) {
			const auto  cell = i.cell->GetFormID();
			const auto& lives = LivesIn(cell);
			if (lives.empty()) {
				continue;  // (no one lives there)
			}
			for (const auto& w : lives) {
				v.homeless += Evicted(cell, w.actor->GetFormID()) ? 1 : 0;
			}
			if (!g_now[i.hold].thane) {
				continue;
			}
			House h;
			h.cell = cell;
			h.hold = i.hold;
			h.kind = i.kind;
			h.name = HouseName(i);
			h.orig = OriginalName(i);
			h.renamed = g_names.contains(i.cell->GetFormID());
			h.tax = TaxOf(cell);
			if (const auto it = g_state.find(cell); it != g_state.end()) {
				h.taxSet = it->second.tax >= 0;
				h.arrears = it->second.arrears;
				h.paid = it->second.paid;
				h.lastPaid = it->second.lastPaid;
				h.lastDue = it->second.lastDue;
				h.prepaid = it->second.prepaid;
				h.behind = it->second.behind;
				h.mood = it->second.mood;
				h.ahead = it->second.ahead;
			}
			h.owned = g_owned.contains(cell);
			h.price = h.owned ? 0 : BuyPrice(i);
			{
				auto ar = AreaOf(i);
				h.area = std::move(ar.name);
				h.areaKey = ar.key;
				h.areaOrder = ar.order;
			}
			h.means = Means(cell);
			h.athome = AtHome(cell);
			for (const auto& w : lives) {
				auto*    a = w.actor;
				Resident r;
				r.id = a->GetFormID();
				r.name = a->GetDisplayFullName();
				auto* base = a->GetActorBase();
				r.female = base && base->IsFemale();
				r.child = InKind::IsMinor(a);
				r.evicted = Evicted(cell, r.id);
				r.home = a->GetParentCell() == i.cell;
				if (const auto jl = g_jail.find(r.id); jl != g_jail.end()) {
					r.jailed = true;
					r.jailLeft = (std::max)(0.0f, jl->second.until - GameDays());
				}
				r.income = r.evicted || r.jailed ? 0 : w.income;
				if (r.child) {
					r.role = Lang::T("role.child");
				} else if (IsVendor(a)) {
					r.role = Lang::T("role.merchant");
				} else if (base && base->npcClass && base->npcClass->GetFullName() && *base->npcClass->GetFullName()) {
					r.role = base->npcClass->GetFullName();
				} else {
					r.role = Lang::T("role.resident");
				}
				if (r.jailed) {
					r.why = Lang::T("why.jailed");
				} else if (!r.evicted) {
					r.why = Guarded(a, &i);
					if (r.why.empty()) {
						r.why = Busy(a);
					}
				}
				if (!r.evicted && r.why.empty() && !g_espOk) {
					r.why = Lang::T("why.noEsp");
				}
				r.canEvict = !r.evicted && r.why.empty();
				r.overdue = !r.child && !r.evicted && !r.jailed && h.arrears > 0;
				if (const auto mv = g_moves.find(r.id); mv != g_moves.end() && mv->second.to == cell) {
					const auto* from = InfoOf(mv->second.from);
					r.moved = true;
					r.from = from ? HouseName(*from) : std::string{};
				}
				if (r.evicted) {
					r.inn = InnName(r.id);
				}
				r.orphan = r.child && IsOrphan(a);
				r.back = r.evicted && !r.child ? BackPrice(cell) : 0;  // (a child has no lines: let back in from the rolls; owing nothing, no price)
				h.residents.push_back(std::move(r));
			}
			v.houses.push_back(std::move(h));
		}
		std::ranges::sort(v.houses, [](const House& x, const House& y) { return x.hold != y.hold ? x.hold < y.hold : x.name < y.name; });
		for (auto it = g_account.rbegin(); it != g_account.rend() && v.account.size() < 60; ++it) {
			v.account.push_back(*it);
		}
		return v;
	}

	void Refresh()
	{
		auto v = Snapshot();
		std::lock_guard lk(g_mtx);
		g_cached = std::move(v);
	}

	bool EspOk() { return g_espOk; }

	View Cached()
	{
		g_cacheAsked = std::chrono::steady_clock::now().time_since_epoch().count();
		std::lock_guard lk(g_mtx);
		return g_cached;
	}

	RE::FormID HouseAtDoor(RE::TESObjectREFR* a_door, std::string& a_why)
	{
		a_why.clear();
		auto* base = a_door ? a_door->GetBaseObject() : nullptr;
		if (!base || !base->Is(RE::FormType::Door)) {
			a_why = Lang::T("why.notDoor");
			return 0;
		}
		auto* tp = a_door->extraList.GetByType<RE::ExtraTeleport>();
		auto* data = tp ? tp->teleportData : nullptr;
		auto  other = data ? data->linkedDoor.get() : RE::NiPointer<RE::TESObjectREFR>{};
		if (!other) {
			a_why = Lang::T("why.notDoor");
			return 0;
		}
		// the house it leads into, or (from inside) the house it's the way out of
		auto* inside = other->GetParentCell();
		auto* street = a_door;
		if (!inside || !inside->IsInteriorCell()) {
			inside = a_door->GetParentCell();
			street = other.get();
		}
		Info info;
		if (auto why = Judge(inside, info); !why.empty()) {
			a_why = why;
			return 0;
		}
		const auto* i = InfoOf(inside->GetFormID());
		if (!i) {
			a_why = Lang::T("why.notHouse");
			return 0;
		}
		g_now = ThaneNow();
		if (!g_now[i->hold].thane) {
			a_why = Lang::F("why.notThane", Holds::Title(static_cast<std::size_t>(i->hold)));
			return 0;
		}
		CountResidents(true);
		if (LivesIn(inside->GetFormID()).empty()) {
			a_why = Lang::F("why.empty", HouseName(*i));
			return 0;
		}
		auto* streetCell = street ? street->GetParentCell() : nullptr;
		if (street && streetCell && !streetCell->IsInteriorCell()) {
			g_state[inside->GetFormID()].door = street->GetFormID();
		}
		return inside->GetFormID();
	}

	void SetTax(RE::FormID a_cell, int a_gold)
	{
		if (!InfoOf(a_cell)) {
			return;
		}
		if (const auto* i = InfoOf(a_cell); i && Revoked(i->hold) && a_gold > TaxOf(a_cell)) {
			return;  // (revoked: no raising taxes there)
		}
		g_state[a_cell].tax = std::clamp(a_gold, 0, Config::Get().maxTax);
		spdlog::info("Tax: {:08X} set to {} gold a week", a_cell, g_state[a_cell].tax);
	}

	void SetTaxAll(int a_hold, int a_gold)
	{
		CountResidents(false);
		int n = 0;
		for (const auto& i : g_catalog) {
			if (i.hold == a_hold && !LivesIn(i.cell->GetFormID()).empty()) {
				g_state[i.cell->GetFormID()].tax = std::clamp(a_gold, 0, Config::Get().maxTax);
				++n;
			}
		}
		spdlog::info("Tax: every house in {} ({}) set to {} gold a week", a_hold >= 0 ? Holds::kHolds[a_hold].title : "?", n, a_gold);
	}

	void Forgive(RE::FormID a_cell, std::string& a_msg)
	{
		const auto* i = InfoOf(a_cell);
		auto        it = g_state.find(a_cell);
		if (!i || it == g_state.end() || it->second.arrears <= 0) {
			return;
		}
		a_msg = Lang::F("msg.forgiven", it->second.arrears, HouseName(*i));
		spdlog::info("Forgiven: {} gold owed by {}", it->second.arrears, HouseName(*i));
		it->second.arrears = 0;
		it->second.behind = 0;
		Affect(*i, 15, 3, 2, "forgiven");
	}

	bool Evict(RE::FormID a_cell, RE::FormID a_actor, std::string& a_msg)
	{
		const auto* i = InfoOf(a_cell);
		auto*       a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
		if (!i || !a) {
			return false;
		}
		CountResidents(false);
		const auto& lives = LivesIn(a_cell);
		if (std::ranges::none_of(lives, [&](const Who& w) { return w.actor == a; })) {
			return false;
		}
		const char* name = a->GetDisplayFullName();
		if (Evicted(a_cell, a_actor)) {
			return false;
		}
		if (!g_espOk) {
			a_msg = Lang::T("msg.noEsp");
			return false;
		}
		if (auto guard = Guarded(a, i); !guard.empty()) {
			a_msg = Lang::F("msg.cantEvict", name, guard);
			return false;
		}
		if (auto busy = Busy(a); !busy.empty()) {
			a_msg = Lang::F("msg.cantEvict", name, busy);
			return false;
		}
		if (!g_now[i->hold].thane) {
			a_msg = Lang::F("why.notThane", Holds::Title(static_cast<std::size_t>(i->hold)));
			return false;
		}
		if (Revoked(i->hold)) {
			a_msg = Lang::F("msg.revokedNo", Holds::Title(static_cast<std::size_t>(i->hold)));
			return false;
		}
		if (SlotsFree() <= 0) {
			a_msg = Lang::T("msg.full");
			return false;
		}
		if (!StreetSpot(*i)) {
			a_msg = Lang::F("msg.noStreet", name);
			return false;
		}
		g_state[a_cell].evicted.insert(a_actor);
		if (!Apply(*i, a)) {
			g_pending.push_back({ a_cell, a_actor, 0 });
		}
		a_msg = Lang::F("msg.evicted", name, HouseName(*i));
		const bool child = InKind::IsMinor(a);
		Affect(*i, -25, child ? -10 : -5, child ? -6 : -3, "kicked out");
		return true;
	}

	bool LetBack(RE::FormID a_cell, RE::FormID a_actor, std::string& a_msg)
	{
		const auto* i = InfoOf(a_cell);
		auto        it = g_state.find(a_cell);
		if (!i || it == g_state.end() || !it->second.evicted.erase(a_actor)) {
			return false;
		}
		std::erase_if(g_pending, [&](const Pending& p) { return p.actor == a_actor; });
		if (const auto mv = g_moves.find(a_actor); mv != g_moves.end() && mv->second.to == a_cell) {
			// (moved here: back in this house, not their old one)
			if (auto* a = RE::TESForm::LookupByID<RE::Actor>(a_actor); a && !ApplyMove(a, *i)) {
				g_pending.push_back({ a_cell, a_actor, 0, true });
			}
			g_livesDirty = true;
			if (auto* a = RE::TESForm::LookupByID<RE::Actor>(a_actor)) {
				a_msg = Lang::F("msg.letBack", a->GetDisplayFullName(), HouseName(*i));
			}
			return true;
		}
		if (auto* a = RE::TESForm::LookupByID<RE::Actor>(a_actor)) {
			Unapply(a);
			a_msg = Lang::F("msg.letBack", a->GetDisplayFullName(), HouseName(*i));
			spdlog::info("Let back in: {} ({:08X}) to {}", a->GetDisplayFullName(), a_actor, HouseName(*i));
		}
		Affect(*i, 10, 2, 1, "let back in");
		return true;
	}

	int EvictAll(RE::FormID a_cell, std::string& a_msg)
	{
		const auto* i = InfoOf(a_cell);
		if (!i) {
			return 0;
		}
		CountResidents(false);
		std::vector<RE::FormID> ids;
		for (const auto& w : LivesIn(a_cell)) {
			ids.push_back(w.actor->GetFormID());
		}
		int         n = 0, kept = 0;
		std::string m;
		for (auto id : ids) {
			auto* a = RE::TESForm::LookupByID<RE::Actor>(id);
			if (!a || Evicted(a_cell, id)) {
				continue;
			}
			if (Evict(a_cell, id, m)) {
				++n;
			} else {
				++kept;
			}
		}
		a_msg = kept > 0 ? Lang::F("msg.evictedAll.some", n, HouseName(*i), kept) : Lang::F("msg.evictedAll", n, HouseName(*i));
		return n;
	}

	namespace
	{
		// the household an overdue grown-up pays for (0, with a_msg, if they can't)
		RE::FormID OwesFor(RE::Actor* a, std::string& a_msg)
		{
			if (!a || !Config::Get().inKind) {
				return 0;
			}
			CountResidents(false, 60s);
			RE::FormID cell = 0;
			for (auto& [c, list] : g_lives) {
				if (std::ranges::any_of(list, [&](const Who& w) { return w.actor == a; })) {
					cell = c;
					break;
				}
			}
			const auto* i = cell ? InfoOf(cell) : nullptr;
			if (!i || Evicted(cell, a->GetFormID()) || InKind::IsMinor(a) || !g_now[i->hold].thane) {
				return 0;
			}
			if (g_state[cell].arrears <= 0) {
				a_msg = Lang::F("kind.nothingDue", HouseName(*i));
				return 0;
			}
			return cell;
		}

		bool Scene(RE::Actor* a, std::function<void()> a_done, std::string& a_msg)
		{
			return InKind::Start(a, std::move(a_done), a_msg, [] { EscortStarted(); }, [] { EscortFailed(); });
		}
	}

	bool PayInKind(RE::FormID a_actor, std::string& a_msg)
	{
		auto*      a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
		const auto cell = OwesFor(a, a_msg);
		if (!cell) {
			return false;
		}
		const std::string name = a->GetDisplayFullName();
		const std::string house = HouseName(*InfoOf(cell));
		return Scene(a, [cell, name, house] {
			auto*     info = InfoOf(cell);
			auto&     st = g_state[cell];
			const int owed = st.arrears;
			st.arrears = 0;
			st.prepaid = 1;
			if (info) {
				AddLine(GameDays(), *info, 0, 0, true);
			}
			spdlog::info("In kind: {} settled {}'s taxes ({} gold owed forgiven, the next tax day paid)", name, house, owed);
			Notify(Lang::F("msg.inKind.owed", name, house, owed));
		}, a_msg);
	}

	namespace
	{
		// earning the way home: the scene, then home
		bool EarnBack(RE::Actor* a, RE::FormID a_cell, std::string& a_msg)
		{
			const auto        a_actor = a->GetFormID();
			const std::string name = a->GetDisplayFullName();
			const std::string house = HouseName(*InfoOf(a_cell));
			return Scene(a, [a_cell, a_actor, name, house] {
				std::string m;
				auto&       st = g_state[a_cell];
				st.arrears = 0;
				if (auto* info = InfoOf(a_cell)) {
					AddLine(GameDays(), *info, 0, 0, true);
				}
				LetBack(a_cell, a_actor, m);
				spdlog::info("Earned back: {} goes home to {} (in kind)", name, house);
				Notify(Lang::F("msg.earnedBack", name, house));
			}, a_msg);
		}

		void AfterTalk(Said a_line, RE::FormID a_actor)
		{
			std::string msg;
			auto*       a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
			if (!a) {
				return;
			}
			if (a_line == Said::kNeverMind) {
				Release(a);
				return;
			}
			const auto  cell = KickedOutOf(a_actor);
			const auto* i = cell ? InfoOf(cell) : nullptr;
			if (a_line == Said::kSpot) {
				// the scene for whichever they agreed to: kicked out, their way home; overdue, the taxes
				if (g_escort != a_actor) {
					g_escort = a_actor;  // (after a load: found again here at the latest)
				}
				bool ok = false;
				if (g_escortFor == For::kJail) {
					const std::string name = a->GetDisplayFullName();
					ok = Config::Get().inKind && InKind::Available() && Scene(a, [name] { Notify(Lang::F("msg.jailDeal", name)); }, msg);
				} else if (i) {
					ok = g_now[i->hold].thane && Config::Get().inKind && InKind::Available() && EarnBack(a, cell, msg);
				} else {
					ok = PayInKind(a_actor, msg);
				}
				if (!ok) {
					Release(a);
					Notify(!msg.empty() ? msg : Lang::F("kind.fellThrough", a->GetDisplayFullName()));
				}
				return;
			}
			if (a_line == Said::kJailDeal) {
				// out of the cell and following you: the deal's done where you choose (the debt counts as served)
				const auto jl = g_jail.find(a_actor);
				const auto* home = jl != g_jail.end() ? InfoOf(jl->second.cell) : nullptr;
				if (!home || !Config::Get().inKind || !InKind::Available() || !g_now[home->hold].thane) {
					return;
				}
				if (!Escort(a, msg)) {
					Notify(msg);
					return;
				}
				g_escortFor = For::kJail;
				const auto cellId = jl->second.cell;
				g_jail.erase(jl);
				std::erase_if(g_pending, [&](const Pending& p) { return p.actor == a_actor; });
				if (const auto mv = g_moves.find(a_actor); mv != g_moves.end() && mv->second.to == cellId) {
					ApplyMove(a, *home);
				} else {
					Unapply(a);
				}
				if (auto* player = RE::PlayerCharacter::GetSingleton()) {
					a->MoveTo(player);  // (out through the bars: beside you)
				}
				g_livesDirty = true;
				spdlog::info("Jail: {} ({:08X}) out on a deal, following you", a->GetDisplayFullName(), a_actor);
				Notify(msg);
				return;
			}
			if (a_line == Said::kPayInKind) {
				g_escortFor = For::kPay;
				if (OwesFor(a, msg) && Escort(a, msg)) {
					Notify(msg);
				} else if (!msg.empty()) {
					Notify(msg);
				}
				return;
			}
			if (!i) {
				return;
			}
			if (!g_now[i->hold].thane) {
				Notify(Lang::F("why.notThane", Holds::Title(static_cast<std::size_t>(i->hold))));
				return;
			}
			const std::string name = a->GetDisplayFullName();
			const std::string house = HouseName(*i);
			if (a_line == Said::kBuyBack) {
				const int price = BackPrice(cell);
				if (price <= 0) {
					return;  // (owed nothing: the line isn't offered)
				}
				if (auto* player = RE::PlayerCharacter::GetSingleton(); player && g_gold) {
					player->AddObjectToContainer(g_gold, nullptr, price, nullptr);
				}
				g_collected += price;
				g_state[cell].paid += price;
				g_state[cell].arrears = 0;
				AddLine(GameDays(), *i, price, 0);
				LetBack(cell, a_actor, msg);
				spdlog::info("Bought back: {} paid {} gold to go home to {}", name, price, house);
				Notify(Lang::F("msg.boughtBack", name, price, house));
				return;
			}
			// earning it back: they follow you to a spot first
			if (!Config::Get().inKind || !InKind::Available()) {
				return;
			}
			g_escortFor = For::kEarn;
			Escort(a, msg);
			if (!msg.empty()) {
				Notify(msg);
			}
		}
	}

	bool MoveTo(RE::FormID a_from, RE::FormID a_actor, RE::FormID a_to, std::string& a_msg)
	{
		const auto* to = InfoOf(a_to);
		auto*       a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
		if (!to || !a || a_from == a_to) {
			return false;
		}
		const std::string name = a->GetDisplayFullName();
		if (!g_espOk) {
			a_msg = Lang::T("msg.noEsp");
			return false;
		}
		if (!g_now[to->hold].thane) {
			a_msg = Lang::F("why.notThane", Holds::Title(static_cast<std::size_t>(to->hold)));
			return false;
		}
		if (auto guard = Guarded(a, InfoOf(a_from)); !guard.empty()) {
			a_msg = Lang::F("msg.cantMove", name, guard);
			return false;
		}
		if (auto busy = Busy(a); !busy.empty()) {
			a_msg = Lang::F("msg.cantMove", name, busy);
			return false;
		}
		if (IsAdopted(a)) {
			a_msg = Lang::F("msg.adoptedNo", name);
			return false;
		}
		const auto mv = g_moves.find(a_actor);
		const RE::FormID home = mv != g_moves.end() ? mv->second.from : a_from;
		if (a_to == home) {
			return SendHome(a_actor, a_msg);  // (into their own house: home)
		}
		// only within the hold they're from (a Whiterun family doesn't move to Eastmarch)
		if (const auto* own = InfoOf(home); own && own->hold != to->hold) {
			a_msg = Lang::F("msg.otherHold", name, Holds::Title(static_cast<std::size_t>(own->hold)));
			return false;
		}
		const bool inAlias = a->IsInFaction(g_evictedFaction);
		if (!inAlias && SlotsFree() <= 0) {
			a_msg = Lang::T("msg.full");
			return false;
		}
		// no longer kicked out of where they were, nor moved anywhere else
		for (auto& [cell, st] : g_state) {
			st.evicted.erase(a_actor);
		}
		std::erase_if(g_pending, [&](const Pending& p) { return p.actor == a_actor; });
		GiveBack(a_actor);
		g_moves[a_actor] = { home, a_to };
		Affect(*to, 5, 2, 0, "a new tenant");
		if (!ApplyMove(a, *to)) {
			g_pending.push_back({ a_to, a_actor, 0, true });
		}
		g_livesDirty = true;
		a_msg = Lang::F("msg.moved", name, HouseName(*to));
		return true;
	}

	bool SendHome(RE::FormID a_actor, std::string& a_msg)
	{
		const auto mv = g_moves.find(a_actor);
		if (mv == g_moves.end()) {
			return false;
		}
		const auto from = mv->second.from, to = mv->second.to;
		g_moves.erase(mv);
		GiveBack(a_actor);
		if (auto it = g_state.find(to); it != g_state.end()) {
			it->second.evicted.erase(a_actor);
		}
		std::erase_if(g_pending, [&](const Pending& p) { return p.actor == a_actor; });
		g_livesDirty = true;
		if (auto* a = RE::TESForm::LookupByID<RE::Actor>(a_actor)) {
			Unapply(a);
			const auto* i = InfoOf(from);
			a_msg = i ? Lang::F("msg.sentHome", a->GetDisplayFullName(), HouseName(*i)) : Lang::F("msg.sentAway", a->GetDisplayFullName());
			spdlog::info("Move: {} ({:08X}) goes home", a->GetDisplayFullName(), a_actor);
		}
		return true;
	}

	void Rename(RE::FormID a_cell, std::string a_name, std::string& a_msg)
	{
		const auto* i = InfoOf(a_cell);
		if (!i) {
			return;
		}
		while (!a_name.empty() && std::isspace(static_cast<unsigned char>(a_name.back()))) {
			a_name.pop_back();
		}
		while (!a_name.empty() && std::isspace(static_cast<unsigned char>(a_name.front()))) {
			a_name.erase(a_name.begin());
		}
		if (a_name.size() > 60) {
			a_name.resize(60);
		}
		const std::string was = HouseName(*i);
		if (a_name.empty() || a_name == OriginalName(*i)) {
			g_names.erase(a_cell);
			ApplyName(*i);
			a_msg = Lang::F("msg.renamed", was, HouseName(*i));
		} else {
			g_names[a_cell] = a_name;
			ApplyName(*i);
			a_msg = Lang::F("msg.renamed", was, a_name);
		}
		spdlog::info("Rename: {:08X} is called {} now", a_cell, HouseName(*i));
	}

	bool Buy(RE::FormID a_cell, std::string& a_msg)
	{
		const auto* i = InfoOf(a_cell);
		auto*       player = RE::PlayerCharacter::GetSingleton();
		if (!i || !player || !g_gold || g_owned.contains(a_cell)) {
			return false;
		}
		if (!g_now[i->hold].thane) {
			a_msg = Lang::F("why.notThane", Holds::Title(static_cast<std::size_t>(i->hold)));
			return false;
		}
		if (Revoked(i->hold)) {
			a_msg = Lang::F("msg.revokedNo", Holds::Title(static_cast<std::size_t>(i->hold)));
			return false;
		}
		const int price = BuyPrice(*i);
		const int have = player->GetGoldAmount();
		if (have < price) {
			a_msg = Lang::F("msg.cantAfford", HouseName(*i), price, have);
			return false;
		}
		player->RemoveItem(g_gold, price, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
		g_owned.insert(a_cell);
		Affect(*i, 0, 0, 5, "bought");
		spdlog::info("Bought: {} for {} gold", HouseName(*i), price);
		a_msg = Lang::F("msg.bought", HouseName(*i), price, 100 - Config::Get().ownedJarlShare);
		return true;
	}

	Standing StandingOf(int a_hold)
	{
		Standing s;
		if (a_hold < 0 || a_hold >= static_cast<int>(Holds::kCount)) {
			return s;
		}
		const auto h = static_cast<std::size_t>(a_hold);
		s.jarl = g_jarlStanding[h];
		s.warned = (g_standFlags[h] & 1) != 0;
		s.revoked = Revoked(a_hold);
		s.share = JarlShare(a_hold, false);
		s.shareOwned = JarlShare(a_hold, true);
		std::set<RE::FormID> seen;
		for (const auto& i : g_catalog) {
			if (i.hold != a_hold) {
				continue;
			}
			auto* t = TownOf(i.loc);
			if (t && seen.insert(t->GetFormID()).second) {
				const auto it = g_townOpinion.find(t->GetFormID());
				s.towns.push_back({ t->GetFullName() ? t->GetFullName() : "", it != g_townOpinion.end() ? it->second : 0 });
			}
		}
		return s;
	}

	std::vector<Candidate> Tenants(RE::FormID a_cell)
	{
		const auto* i = InfoOf(a_cell);
		return i ? FindTenants(i->hold) : std::vector<Candidate>{};
	}

	bool HandOver(RE::FormID a_actor, std::string& a_msg)
	{
		auto* a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
		if (!a || g_others.contains(a_actor)) {
			return false;
		}
		Other o;
		if (const auto mv = g_moves.find(a_actor); mv != g_moves.end()) {
			o = { -1, mv->second.to, 1 };
		} else if (const auto out = KickedOutOf(a_actor); out != 0) {
			o = { -1, out, 2 };
		} else {
			return false;
		}
		const auto* i = InfoOf(o.was);
		o.hold = i ? i->hold : -1;
		g_others[a_actor] = o;
		CountResidents(true);
		a_msg = Lang::F("msg.handOver", a->GetDisplayFullName());
		return true;
	}

	bool TakeBack(RE::FormID a_actor, std::string& a_msg)
	{
		auto* a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
		if (!a || g_others.erase(a_actor) == 0) {
			return false;
		}
		CountResidents(true);
		a_msg = Lang::F("msg.takeBack", a->GetDisplayFullName());
		return true;
	}

	std::vector<Candidate> People(int a_hold)
	{
		if (a_hold < 0 || a_hold >= static_cast<int>(Holds::kCount)) {
			return {};
		}
		return FindTenants(a_hold);
	}

	bool SetCollector(int a_hold, bool a_on, std::string& a_msg)
	{
		if (a_hold < 0 || a_hold >= static_cast<int>(Holds::kCount)) {
			return false;
		}
		auto* carl = Housecarl(a_hold);
		if (a_on && !carl) {
			a_msg = Lang::F("msg.noCarl", Holds::Name(static_cast<std::size_t>(a_hold)));
			return false;
		}
		g_collect[static_cast<std::size_t>(a_hold)] = a_on;
		const std::string who = carl ? carl->GetDisplayFullName() : std::string{};
		a_msg = Lang::F(a_on ? "msg.carlOn" : "msg.carlOff", who, Holds::Name(static_cast<std::size_t>(a_hold)));
		spdlog::info("Collector: {} {} in {}", who, a_on ? "collects" : "no longer collects", Holds::kHolds[static_cast<std::size_t>(a_hold)].title);
		return true;
	}

	Collector CollectorOf(int a_hold)
	{
		Collector c;
		if (a_hold < 0 || a_hold >= static_cast<int>(Holds::kCount)) {
			return c;
		}
		c.state = CarlState(a_hold);
		if (auto* a = Housecarl(a_hold)) {
			c.id = a->GetFormID();
			c.name = a->GetDisplayFullName();
			auto* base = a->GetActorBase();
			c.female = base && base->IsFemale();
		}
		c.on = g_collect[static_cast<std::size_t>(a_hold)];
		return c;
	}

	bool LetOut(RE::FormID a_actor, std::string& a_msg)
	{
		const auto it = g_jail.find(a_actor);
		if (it == g_jail.end()) {
			return false;
		}
		const auto* i = InfoOf(it->second.cell);
		auto*       a = RE::TESForm::LookupByID<RE::Actor>(a_actor);
		const std::string name = a ? a->GetDisplayFullName() : std::string{};
		Release(a_actor, true);
		a_msg = Lang::F("msg.letOut", name, i ? HouseName(*i) : std::string{});
		if (i) {
			Affect(*i, 10, 2, 1, "let out of jail");
		}
		return true;
	}

	void PrepareUninstall(std::string& a_msg)
	{
		std::string m;
		int         home = 0;
		if (g_escort) {
			Release(RE::TESForm::LookupByID<RE::Actor>(g_escort));
		}
		std::vector<RE::FormID> ids;
		for (auto& [id, j] : g_jail) {
			ids.push_back(id);
		}
		for (auto id : ids) {
			Release(id, true);
			++home;
		}
		ids.clear();
		for (auto& [id, mv] : g_moves) {
			ids.push_back(id);
		}
		for (auto id : ids) {
			home += SendHome(id, m) ? 1 : 0;
		}
		std::vector<std::pair<RE::FormID, RE::FormID>> out;
		for (auto& [cell, st] : g_state) {
			for (auto id : st.evicted) {
				out.emplace_back(cell, id);
			}
		}
		for (auto& [cell, id] : out) {
			home += LetBack(cell, id, m) ? 1 : 0;
		}
		g_pending.clear();
		for (auto& [ref, c] : g_claims) {
			c.back = true;
		}
		ClaimTick();
		const auto names = g_names;
		for (auto& [cell, name] : names) {
			g_names.erase(cell);
			if (const auto* i = InfoOf(cell)) {
				ApplyName(*i);
			}
		}
		g_collect = {};
		g_others.clear();
		g_uninstalled = true;
		SyncOverdue();
		if (g_inKindOn) {
			g_inKindOn->value = 0.0f;
		}
		if (g_returnPrice) {
			g_returnPrice->value = 0.0f;
		}
		g_livesDirty = true;
		const int left = static_cast<int>(g_claims.size());
		spdlog::info("Uninstall: {} sent home, {} names given back, {} beds or doors still to give back", home, names.size(), left);
		a_msg = left > 0 ? Lang::F("msg.uninstall.left", home, left) : Lang::F("msg.uninstall.done", home);
	}

	void Resume(std::string& a_msg)
	{
		g_uninstalled = false;
		spdlog::info("Uninstall: called off, Hearthlord runs again");
		a_msg = Lang::T("msg.uninstall.resumed");
	}

	void CollectNow()
	{
		if (!InGameNow()) {
			return;
		}
		g_now = ThaneNow();
		Collect(1, GameDays());
	}
}

// testing (only in builds for testing): every hold's thane flag for its ruling Jarl, or the ones the test set taken back
namespace Houses::Test
{
	void Thane(bool a_on)
	{
		const auto now = Holds::Check();
		for (std::size_t h = 0; h < Holds::kCount; ++h) {
			const auto& hold = Holds::kHolds[h];
			if (a_on && !now[h].thane) {
				// (the ruling Jarl's side; Haafingar's only Jarl, Elisif, sets the Sons flag)
				const bool  sons = !hold.sons.ref || now[h].side == 1;
				const char* flag = sons ? hold.sonsFlag : hold.impFlag;
				if (SetFlag(flag, 1)) {
					g_testMask |= 1u << (h * 2 + (sons ? 1 : 0));
				}
			} else if (!a_on) {
				for (int side = 0; side < 2; ++side) {
					if ((g_testMask >> (h * 2 + side)) & 1u) {
						SetFlag(side ? hold.sonsFlag : hold.impFlag, 0);
					}
				}
			}
		}
		if (!a_on) {
			g_testMask = 0;
		}
		g_now = ThaneNow();
		spdlog::info("Test: thane of every hold {}", a_on ? "made" : "taken back");
	}

	bool Any() { return g_testMask != 0; }
}
