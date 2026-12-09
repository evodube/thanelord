// Thane Lord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
#include "BuildFlags.h"
#include "Config.h"
#include "Houses.h"
#include "InKind.h"
#include "Lang.h"
#include "Menu.h"
#include "WebUi.h"

namespace
{
	void SetupLog()
	{
		auto path = SKSE::log::log_directory();
		if (!path) {
			return;
		}
		*path /= "ThaneLord.log";
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
		auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%H:%M:%S.%e] [%l] %v");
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

	// The key: at a door (in reach, under the crosshair), the house behind it in the ledger; anywhere else, the ledger.
	// Without Magelight UI, a word in the corner (the rest is in SKSE Menu Framework > Thane Lord)
	void OnKey()
	{
		auto*      pick = RE::CrosshairPickData::GetSingleton();
		auto       target = pick ? pick->GetActiveTarget().get() : RE::NiPointer<RE::TESObjectREFR>{};
		auto*      base = target ? target->GetBaseObject() : nullptr;
		RE::FormID house = 0;
		if (base && base->Is(RE::FormType::Door)) {
			std::string why;
			house = Houses::HouseAtDoor(target.get(), why);
			if (!house) {
				Notify(why);
				return;
			}
		}
		if (WebUi::Available()) {
			WebUi::Open(house);
			return;
		}
		if (!house) {
			Notify(Lang::T("msg.lookAtDoor"));
			return;
		}
		for (const auto& h : Houses::Snapshot().houses) {
			if (h.cell == house) {
				std::string names;
				for (const auto& r : h.residents) {
					names += (names.empty() ? "" : ", ") + r.name;
				}
				Notify(Lang::F("msg.whoLives", h.name, names));
				Notify(Lang::F("msg.taxLine", h.tax, h.means, h.arrears));
				return;
			}
		}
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
			if (!a_event || key <= 0 || !Playing()) {
				return RE::BSEventNotifyControl::kContinue;
			}
			for (auto* e = *a_event; e; e = e->next) {
				auto* btn = e->AsButtonEvent();
				if (btn && btn->IsDown() && e->GetDevice() == RE::INPUT_DEVICE::kKeyboard && static_cast<int>(btn->GetIDCode()) == key) {
					Houses::Queue(OnKey);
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
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			Lang::Load(Config::Get().language);  // (the game's language is surely known by now)
			if (Houses::OnDataLoaded()) {
				InKind::Install();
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
	spdlog::info("Thane Lord {} loaded, game {}", SKSE::PluginDeclaration::GetSingleton()->GetVersion().string("."sv),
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
