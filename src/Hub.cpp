// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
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
		constexpr const char* kEntryId = "Hearthlord.Tenants";  // never change it: Hearthhub keeps the player's choices by it

		std::atomic<bool> g_ownKey{ true };
		bool              g_registered = false;

		// The house behind the door under the crosshair (0: none, or a door that isn't one of your houses: a_why says why)
		RE::FormID HouseAhead(std::string& a_why)
		{
			a_why.clear();
			auto* pick = RE::CrosshairPickData::GetSingleton();
			auto  target = pick ? pick->GetActiveTarget().get() : RE::NiPointer<RE::TESObjectREFR>{};
			auto* base = target ? target->GetBaseObject() : nullptr;
			if (!base || !base->Is(RE::FormType::Door)) {
				return 0;
			}
			return Houses::HouseAtDoor(target.get(), a_why);
		}
	}

	// The rolls open wherever you are: at a house's door, at that house; at any other door, the rolls as they were with
	// a word on why not that door; anywhere else, the rolls as they were
	void Pressed()
	{
		std::string why;
		const auto  house = HouseAhead(why);
		if (WebUi::Available()) {
			WebUi::Open(house, -1, why);
			return;
		}
		// (no Magelight UI: a word in the corner; the rest is in SKSE Menu Framework)
		if (!house) {
			Houses::Say(why.empty() ? Lang::T("msg.lookAtDoor") : why);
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
			spdlog::info("Hearthhub isn't installed: Hearthlord's own key");
			return;
		}
		HearthhubAPI::EntryV1 e{};
		e.id = kEntryId;
		e.modName = "Hearthlord";
		e.label = Lang::T("hub.label").c_str();              // (Lang's strings stay put: safe to hand over)
		e.description = Lang::T("hub.description").c_str();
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
