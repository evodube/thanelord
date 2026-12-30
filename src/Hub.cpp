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
	}

	// Tenants open wherever you are, as you left them (no door needed); without Magelight UI, a word on where they are
	void Pressed()
	{
		if (WebUi::Available()) {
			WebUi::Open(0, -1, std::string{});
			return;
		}
		Houses::Say(Lang::T("msg.whereTenants"));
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
