// Thane Lord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
#include "Hub.h"
#include "Config.h"
#include "Houses.h"
#include "Lang.h"
#include "WebUi.h"

#include "HearthhubAPI.h"  // Hearthhub's interface (usable under any licence)

namespace Hub
{
	namespace
	{
		constexpr const char* kEntryId = "ThaneLord.Rolls";  // never change it: Hearthhub keeps the player's choices by it

		std::atomic<bool> g_ownKey{ true };
		bool              g_registered = false;

		// The house behind the door under the crosshair (0: none), or 0 with a word in the corner if it's a door that isn't
		// one of yours; a_door: whether a door was looked at at all
		RE::FormID HouseAhead(bool& a_door)
		{
			a_door = false;
			auto* pick = RE::CrosshairPickData::GetSingleton();
			auto  target = pick ? pick->GetActiveTarget().get() : RE::NiPointer<RE::TESObjectREFR>{};
			auto* base = target ? target->GetBaseObject() : nullptr;
			if (!base || !base->Is(RE::FormType::Door)) {
				return 0;
			}
			a_door = true;
			std::string why;
			const auto  house = Houses::HouseAtDoor(target.get(), why);
			if (!house) {
				Houses::Say(why);
			}
			return house;
		}
	}

	void Pressed()
	{
		bool       door = false;
		const auto house = HouseAhead(door);
		if (door && !house) {
			return;  // (a door, but not to one of your houses: said why)
		}
		if (WebUi::Available()) {
			WebUi::Open(house);
			return;
		}
		if (!house) {
			Houses::Say(Lang::T("msg.lookAtDoor"));
			return;
		}
		for (const auto& h : Houses::Snapshot().houses) {
			if (h.cell == house) {
				std::string names;
				for (const auto& r : h.residents) {
					names += (names.empty() ? "" : ", ") + r.name;
				}
				Houses::Say(Lang::F("msg.whoLives", h.name, names));
				Houses::Say(Lang::F("msg.taxLine", h.tax, h.means, h.arrears));
				return;
			}
		}
	}

	bool OwnKeyOn() { return g_ownKey; }

	void Register()
	{
		auto* hub = HearthhubAPI::Get();
		if (!hub) {
			spdlog::info("Hearthhub isn't installed: Thane Lord's own key");
			return;
		}
		HearthhubAPI::EntryV1 e{};
		e.id = kEntryId;
		e.modName = "Thane Lord";
		e.label = "The rolls";
		e.description = "Your holds' houses, their taxes and tenants (at a door: that house)";
		e.nativeKey = Config::KeyName(Config::Get().key);
		e.accent = 0xD3AB55;
		e.Open = [](void*) {
			Pressed();
			return true;
		};
		e.Close = [](void*) { WebUi::Close(); };
		e.IsOpen = [](void*) { return WebUi::IsOpen(); };
		e.SetNativeKeyEnabled = [](void*, bool a_on) { g_ownKey = a_on; };
		g_registered = hub->RegisterEntry(&e);
		if (g_registered && hub->IsManaged(kEntryId)) {
			g_ownKey = false;
		}
		spdlog::info("Hearthhub: {} ({})", g_registered ? "in its launcher" : "couldn't join", g_ownKey ? "own key on" : "own key off while in the launcher");
	}

	void KeyChanged()
	{
		if (auto* hub = g_registered ? HearthhubAPI::Get() : nullptr) {
			hub->SetNativeKey(kEntryId, Config::KeyName(Config::Get().key));
		}
	}
}
