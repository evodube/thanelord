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
#include "BuildFlags.h"
#include "Config.h"
#include "Houses.h"
#include "Hub.h"
#include "InKind.h"
#include "Lang.h"
#include "Menu.h"
#include "Portraits.h"
#include "WebUi.h"

namespace
{
	void SetupLog()
	{
		auto path = SKSE::log::log_directory();
		if (!path) {
			return;
		}
		*path /= "Hearthlord.log";
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
		auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%H:%M:%S.%e] [%l] %v");
	}

	bool Playing()
	{
		auto* ui = RE::UI::GetSingleton();
		return ui && !ui->GameIsPaused() && !ui->IsMenuOpen(RE::Console::MENU_NAME) && !ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) &&
		       !WebUi::IsOpen();
	}

	class KeySink final : public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>*) override
		{
			const int key = Config::Get().key;
			if (!a_event || key <= 0 || !Hub::OwnKeyOn() || !Playing()) {
				return RE::BSEventNotifyControl::kContinue;
			}
			for (auto* e = *a_event; e; e = e->next) {
				auto* btn = e->AsButtonEvent();
				if (btn && btn->IsDown() && e->GetDevice() == RE::INPUT_DEVICE::kKeyboard && static_cast<int>(btn->GetIDCode()) == key) {
					Houses::Queue(Hub::Pressed);
				}
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	void TickLoop()
	{
		static std::atomic<bool> queued{ false };
		for (;;) {
			std::this_thread::sleep_for(2s);
			if (queued.exchange(true)) {
				continue;
			}
			SKSE::GetTaskInterface()->AddTask([] {
				queued = false;
				Houses::Tick();
			});
		}
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoad:
			Lang::Load(Config::Get().language);  // (for the menu's page names)
			Menu::Register();
			Hub::Register();
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			Lang::Load(Config::Get().language);  // (the game's language is surely known by now)
			if (Houses::OnDataLoaded()) {
				InKind::Install();
				Portraits::Startup();
				WebUi::Startup();
				static KeySink keys;
				if (auto* mgr = RE::BSInputDeviceManager::GetSingleton()) {
					mgr->AddEventSink<RE::InputEvent*>(&keys);
				}
				std::thread(TickLoop).detach();
			}
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			Houses::OnGameLoaded();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();
	spdlog::info("Hearthlord {} loaded, game {}", SKSE::PluginDeclaration::GetSingleton()->GetVersion().string("."sv),
		REL::Module::get().version().string("."sv));
	spdlog::info("Testing tools: {}", TL_TESTING ? "in (a build for testing)" : "left out (a Nexus release)");
	Config::Load();
	Houses::Install();
	if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
		spdlog::error("Could not register with the SKSE messaging interface");
		return false;
	}
	return true;
}
