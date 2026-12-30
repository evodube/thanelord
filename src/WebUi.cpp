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
#include "WebUi.h"
#include "GameCursor.h"
#include "BuildFlags.h"
#include "Config.h"
#include "Holds.h"
#include "Houses.h"
#include "Hub.h"
#include "InKind.h"
#include "Portraits.h"
#include "Lang.h"

#include "magelight/MagelightUI_API.h"  // Magelight UI's public API (MIT, src/magelight/LICENSE-MagelightUI.txt)

namespace WebUi
{
	namespace
	{
		namespace ML = MAGELIGHT_API;
		using json = nlohmann::json;

		const ML::MagelightApi4* g_api = nullptr;
		ML::ModId                g_mod = 0;
		ML::ViewId               g_view = 0;
		std::atomic<bool>        g_dead{ false };
		std::atomic<bool>        g_open{ false };
		std::atomic<bool>        g_wantOpen{ false };
		std::atomic<bool>        g_needState{ true };
		std::atomic<bool>        g_needLang{ true };
		std::size_t              g_lastHash = 0;
		std::chrono::steady_clock::time_point g_lastBuild{};
		RE::FormID               g_focusHouse = 0;
		int                      g_focusHold = -1;
		bool                     g_binding = false;  // waiting for a key to bind (from the Settings page)
		std::atomic<RE::FormID>  g_shownHouse{ 0 };  // the house the page shows (its tenants' portraits asked for)
		std::string              g_note;             // a word for the page once it's open (why not the door looked at)

		bool Host(std::uint32_t a_version) { return g_api && g_api->hostVersionNumber >= a_version; }

		void Call(const char* a_fn, const std::string& a_arg)
		{
			if (g_api && g_view) {
				g_api->InteropCall(g_view, a_fn, a_arg.c_str());
			}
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

		void Toast(const std::string& a_text, const char* a_kind = "")
		{
			if (!a_text.empty() && g_open) {
				Call("tlToast", json{ { "text", a_text }, { "kind", a_kind } }.dump());
			}
		}

		// ---------------------------------------------------------------- what the page shows
		std::string Serialize()
		{
			const auto v = Houses::Snapshot();
			const auto& c = Config::Get();
			json        j;
			j["ready"] = v.ready;
			j["esp"] = Houses::EspOk();
			auto* player = RE::PlayerCharacter::GetSingleton();
			j["gold"] = player ? player->GetGoldAmount() : 0;
			j["now"] = v.now;
			j["nextIn"] = v.daysToTaxDay;
			j["collected"] = v.collected;
			j["homeless"] = v.homeless;
			j["slotsFree"] = v.slotsFree;
			j["uninstalled"] = v.uninstalled;
			json days = json::array();
			for (int d = 0; d < 7; ++d) {
				days.push_back(Lang::Day(d));
			}
			j["cfg"] = { { "key", c.key }, { "keyName", Config::KeyName(c.key) }, { "taxDay", c.taxDay }, { "days", days },
				{ "backPay", c.backPayWeeks }, { "jarlShare", c.jarlShare }, { "ownedShare", c.ownedJarlShare }, { "jailWeeks", c.jailWeeks }, { "jailDays", c.jailDays }, { "finePct", c.finePercent }, { "innBeds", c.innBeds }, { "standing", c.standing }, { "maxTax", c.maxTax }, { "defaultTax", c.defaultTax }, { "msg", c.msgCollected },
				{ "inKind", c.inKind }, { "manualScenes", c.manualScenes }, { "ostim", InKind::Available() }, { "sceneMod", InKind::Mod() }, { "favorsWith", c.favorsWith }, { "scenes", json::array({ InKind::Has(0), InKind::Has(1) }) }, { "testing", TL_TESTING != 0 }, { "testThane", Houses::Test::Any() }, { "binding", g_binding }, { "hub", !Hub::OwnKeyOn() },
				{ "uiScale", c.uiScale }, { "fontScale", c.fontScale }, { "scrollSpeed", c.scrollSpeed } };
			json holds = json::array();
			for (const auto& h : v.holds) {
				int n = 0, weekly = 0, behind = 0, out = 0;
				for (const auto& x : v.houses) {
					if (x.hold == h.i) {
						++n;
						weekly += x.athome > 0 ? x.tax : 0;
						behind += x.arrears > 0 ? 1 : 0;
						for (const auto& r : x.residents) {
							out += r.evicted ? 1 : 0;
						}
					}
				}
				holds.push_back({ { "i", h.i }, { "key", Holds::kHolds[h.i].key }, { "title", h.title }, { "jarl", h.jarl }, { "thane", h.thane },
					{ "n", n }, { "weekly", weekly }, { "behind", behind }, { "out", out }, { "stand", [&] {
						const auto st = Houses::StandingOf(h.i);
						json towns = json::array();
						for (const auto& [name, o] : st.towns) {
							towns.push_back({ { "name", name }, { "o", o } });
						}
						return json{ { "jarl", st.jarl }, { "warned", st.warned }, { "revoked", st.revoked }, { "share", st.share }, { "shareOwned", st.shareOwned }, { "towns", std::move(towns) } };
					}() } });
			}
			j["holds"] = std::move(holds);
			json houses = json::array();
			for (const auto& h : v.houses) {
				json res = json::array();
				for (const auto& r : h.residents) {
					res.push_back({ { "id", r.id }, { "name", r.name }, { "role", r.role }, { "f", r.female }, { "c", r.child }, { "ev", r.evicted },
						{ "home", r.home }, { "can", r.canEvict }, { "why", r.why }, { "inc", r.income }, { "overdue", r.overdue }, { "back", r.back },
						{ "mv", r.moved }, { "from", r.from }, { "jail", r.jailed ? r.jailLeft : -1.0f }, { "inn", r.inn }, { "orphan", r.orphan },
						{ "pic", h.cell == g_shownHouse ? Portraits::Url(r.id) : std::string{} } });
				}
				houses.push_back({ { "id", h.cell }, { "hold", h.hold }, { "kind", h.kind }, { "name", h.name }, { "orig", h.orig }, { "renamed", h.renamed }, { "owned", h.owned }, { "price", h.price }, { "area", h.area }, { "areaKey", h.areaKey }, { "areaOrder", h.areaOrder }, { "behind", h.behind }, { "mood", h.mood }, { "ahead", h.ahead }, { "tax", h.tax }, { "set", h.taxSet },
					{ "means", h.means }, { "arrears", h.arrears }, { "paid", h.paid }, { "lastPaid", h.lastPaid }, { "lastDue", h.lastDue },
					{ "athome", h.athome }, { "prepaid", h.prepaid }, { "res", std::move(res) } });
			}
			j["houses"] = std::move(houses);
			json others = json::array();
			for (const auto& o : v.others) {
				others.push_back({ { "id", o.id }, { "name", o.name }, { "hold", o.hold }, { "c", o.child }, { "f", o.female }, { "now", o.now }, { "was", o.was } });
			}
			j["others"] = std::move(others);
			json acct = json::array();
			for (const auto& l : v.account) {
				acct.push_back({ { "ago", static_cast<int>(std::floor(v.now) - std::floor(l.day)) }, { "house", l.house }, { "hold", l.hold }, { "paid", l.paid }, { "short", l.shortBy }, { "kind", l.kind }, { "jarl", l.jarl }, { "note", l.note } });
			}
			j["account"] = std::move(acct);
			return j.dump(-1, ' ', false, json::error_handler_t::replace);
		}

		void PushState(bool a_force)
		{
			auto s = Serialize();
			const auto h = std::hash<std::string>{}(s);
			if (!a_force && h == g_lastHash) {
				return;
			}
			g_lastHash = h;
			Call("tlState", s);
		}

		void PushFocus()
		{
			if (g_focusHouse || g_focusHold >= 0) {
				Call("tlFocus", json{ { "house", g_focusHouse }, { "hold", g_focusHold } }.dump());
				g_focusHouse = 0;
				g_focusHold = -1;
			}
		}

		void PushLang()
		{
			Call("tlLang", Lang::AllJson());
		}

		// ---------------------------------------------------------------- what the page asks for (game thread)
		int Int(const json& a_j, const char* a_k, int a_def = 0)
		{
			const auto it = a_j.find(a_k);
			return it != a_j.end() && it->is_number() ? it->get<int>() : a_def;
		}
		RE::FormID Id(const json& a_j, const char* a_k)
		{
			const auto it = a_j.find(a_k);
			return it != a_j.end() && it->is_number() ? static_cast<RE::FormID>(it->get<std::int64_t>()) : 0;
		}

		void DoAct(const json& m)
		{
			const std::string k = m.value("k", "");
			std::string       msg;
			if (k == "tax") {
				Houses::SetTax(Id(m, "house"), Int(m, "v"));
			} else if (k == "taxAll") {
				Houses::SetTaxAll(Int(m, "hold", -1), Int(m, "v"));
			} else if (k == "forgive") {
				Houses::Forgive(Id(m, "house"), msg);
				Toast(msg, "gold");
			} else if (k == "evict") {
				const bool ok = Houses::Evict(Id(m, "house"), Id(m, "id"), msg);
				Toast(msg, ok ? "" : "warn");
			} else if (k == "letBack") {
				Houses::LetBack(Id(m, "house"), Id(m, "id"), msg);
				Toast(msg);
			} else if (k == "uninstall") {
				Houses::PrepareUninstall(msg);
				Toast(msg, "gold");
			} else if (k == "resume") {
				Houses::Resume(msg);
				Toast(msg);
			} else if (k == "tenants") {
				json list = json::array();
				for (const auto& c : Houses::Tenants(Id(m, "house"))) {
					list.push_back({ { "id", c.id }, { "name", c.name }, { "c", c.child }, { "f", c.female }, { "kind", c.kind }, { "from", c.from }, { "fromCell", c.fromCell } });
				}
				Call("tlTenants", json{ { "house", Id(m, "house") }, { "list", std::move(list) } }.dump(-1, ' ', false, json::error_handler_t::replace));
			} else if (k == "people") {
				const int hold = m.value("hold", -1);
				json      list = json::array();
				for (const auto& c : Houses::People(hold)) {
					list.push_back({ { "id", c.id }, { "name", c.name }, { "c", c.child }, { "f", c.female }, { "kind", c.kind }, { "from", c.from }, { "fromCell", c.fromCell } });
				}
				Call("tlPeople", json{ { "hold", hold }, { "list", std::move(list) } }.dump(-1, ' ', false, json::error_handler_t::replace));
			} else if (k == "moveIn") {
				const bool ok = Houses::MoveTo(Id(m, "from"), Id(m, "id"), Id(m, "house"), msg);
				Toast(msg, ok ? "" : "warn");
			} else if (k == "buy") {
				const bool ok = Houses::Buy(Id(m, "house"), msg);
				Toast(msg, ok ? "gold" : "warn");
			} else if (k == "handOver") {
				Houses::HandOver(Id(m, "id"), msg);
				Toast(msg);
			} else if (k == "takeBack") {
				Houses::TakeBack(Id(m, "id"), msg);
				Toast(msg);
			} else if (k == "letOut") {
				Houses::LetOut(Id(m, "id"), msg);
				Toast(msg);
			} else if (k == "move") {
				const bool ok = Houses::MoveTo(Id(m, "house"), Id(m, "id"), Id(m, "to"), msg);
				Toast(msg, ok ? "" : "warn");
			} else if (k == "home") {
				Houses::SendHome(Id(m, "id"), msg);
				Toast(msg);
			} else if (k == "rename") {
				Houses::Rename(Id(m, "house"), m.value("name", ""), msg);
				Toast(msg);
			} else if (k == "evictAll") {
				Houses::EvictAll(Id(m, "house"), msg);
				Toast(msg);
			} else if (k == "cfg") {
				auto&             c = Config::Edit();
				const std::string n = m.value("n", "");
				const int         v = Int(m, "v");
				if (n == "taxDay") {
					c.taxDay = std::clamp(v, 0, 6);
				} else if (n == "backPay") {
					c.backPayWeeks = std::clamp(v, 1, 52);
				} else if (n == "standing") {
					c.standing = v != 0;
				} else if (n == "innBeds") {
					c.innBeds = std::clamp(v, 0, 20);
				} else if (n == "jarlShare") {
					c.jarlShare = std::clamp(v, 0, 100);
				} else if (n == "ownedShare") {
					c.ownedJarlShare = std::clamp(v, 0, 100);
				} else if (n == "jailWeeks") {
					c.jailWeeks = std::clamp(v, 0, 52);
				} else if (n == "jailDays") {
					c.jailDays = std::clamp(v, 1, 30);
				} else if (n == "finePct") {
					c.finePercent = std::clamp(v, 0, 500);
				} else if (n == "maxTax") {
					c.maxTax = std::clamp(v, 10, 5000);
					c.defaultTax = (std::min)(c.defaultTax, c.maxTax);
				} else if (n == "defaultTax") {
					c.defaultTax = std::clamp(v, 0, c.maxTax);
				} else if (n == "inKind") {
					c.inKind = v != 0;
				} else if (n == "uiScale") {
					c.uiScale = std::clamp(v, 70, 130);
				} else if (n == "fontScale") {
					c.fontScale = std::clamp(v, 60, 150);
				} else if (n == "scrollSpeed") {
					c.scrollSpeed = std::clamp(v, 50, 500);
				} else if (n == "favorsWith") {
					c.favorsWith = std::clamp(v, 0, 2);
				} else if (n == "sceneMod") {
					c.sceneMod = std::clamp(v, 0, 1);
				} else if (n == "manualScenes") {
					c.manualScenes = v != 0;
				} else if (n == "msg") {
					c.msgCollected = v != 0;
				} else if (n == "unbind") {
					c.key = 0;
				}
				Config::Save();
				if (n == "unbind") {
					Hub::KeyChanged();
				}
			} else if (k == "bind") {
				g_binding = true;  // (the page reads the next key itself and sends it: bindKey)
				g_needState = true;
			} else if (k == "bindKey" && g_binding) {
				const int code = Int(m, "code");
				g_binding = false;
				g_needState = true;
				if (code > 1 && Config::Keys().contains(code)) {
					Config::Edit().key = code;
					Config::Save();
					Hub::KeyChanged();
					Toast(Lang::F("msg.keyBound", Config::KeyName(code)));
				}
			} else if (k == "testThane" && TL_TESTING) {
				Houses::Test::Thane(Int(m, "v") != 0);
			} else if (k == "testCollect" && TL_TESTING) {
				Houses::CollectNow();
				Toast(Lang::T("msg.testCollected"), "gold");
			}
			g_needState = true;
		}

		void DoUi(const json& m)
		{
			if (m.contains("close")) {
				Close();
			}
			if (m.contains("house")) {
				const auto it = m.find("house");
				g_shownHouse = it->is_number() ? static_cast<RE::FormID>(it->get<std::int64_t>()) : 0;
				g_needState = true;
			}
			if (m.contains("ready")) {
				g_needLang = true;
				g_needState = true;
			}
		}

		void Listener(const char* a_arg, bool a_act)
		{
			json m = json::parse(a_arg ? a_arg : "{}", nullptr, false);
			if (m.is_discarded() || !m.is_object()) {
				return;
			}
			Houses::Queue([m = std::move(m), a_act] {
				if (a_act) {
					DoAct(m);
				} else {
					DoUi(m);
				}
			});
		}
		void OnAct(ML::ViewId, const char* a_arg, void*) { Listener(a_arg, true); }
		void OnUi(ML::ViewId, const char* a_arg, void*) { Listener(a_arg, false); }

		void Shown(bool a_on)
		{
			if (!g_api || !g_view) {
				return;
			}
			g_api->ShowView(g_view, a_on);
			Call("tlOpen", a_on ? "1" : "0");
		}

		void OnEvent(const ML::EventData* a_ev, void*)
		{
			if (!a_ev || (a_ev->view && a_ev->view != g_view)) {
				return;
			}
			switch (a_ev->type) {
			case ML::Event::ViewDomReady:
			case ML::Event::ViewReloaded:
				g_needLang = true;
				g_needState = true;
				break;
			case ML::Event::ViewLoadFailed:
				spdlog::error("Ledger page: couldn't load ({})", a_ev->detail ? a_ev->detail : "");
				g_dead = true;
				break;
			case ML::Event::RenderDead:
				spdlog::error("Ledger page: Magelight UI turned its overlay off");
				g_dead = true;
				g_open = false;
				g_wantOpen = false;
				break;
			case ML::Event::UIModeEntered:
				g_open = true;
				g_wantOpen = false;
				g_needState = true;
				Shown(true);
				break;
			case ML::Event::UIModeExited:
			case ML::Event::UIModeRefused:
				if (a_ev->type == ML::Event::UIModeRefused) {
					spdlog::info("Ledger page: Magelight didn't open it ({})", a_ev->detail ? a_ev->detail : "");
				}
				g_open = false;
				g_wantOpen = false;
				g_binding = false;
				Shown(false);
				break;
			case ML::Event::ConsoleMessage:
				if (a_ev->x >= 1) {
					spdlog::warn("Ledger page{} line {}: {}", a_ev->x >= 2 ? " error" : "", a_ev->y, a_ev->detail ? a_ev->detail : "");
				}
				break;
			default:
				break;
			}
		}

		void OnLog(int a_level, const char* a_msg, void*)
		{
			if (a_level >= 1) {
				spdlog::warn("Magelight: {}", a_msg ? a_msg : "");
			}
		}

		std::string PagePath()
		{
			wchar_t buf[MAX_PATH]{};
			GetModuleFileNameW(nullptr, buf, MAX_PATH);
			const auto p = std::filesystem::path(buf).parent_path() / L"Data" / L"Magelight" / L"Hearthlord" / L"views" / L"ledger" / L"index.html";
			std::error_code ec;
			if (!std::filesystem::exists(p, ec)) {
				return {};
			}
			const auto u = p.u8string();
			return std::string(reinterpret_cast<const char*>(u.data()), u.size());
		}

		// a while back the game thread's tick, while the page is open (or opening)
		void Loop()
		{
			static std::atomic<bool> queued{ false };
			for (;;) {
				std::this_thread::sleep_for(60ms);
				if ((!g_open && !g_wantOpen && !g_binding) || queued.exchange(true)) {
					continue;
				}
				SKSE::GetTaskInterface()->AddTask([] {
					queued = false;
					Tick();
				});
			}
		}
	}

	void Startup()
	{
		g_api = ML::RequestApi4();
		if (!g_api) {
			spdlog::info("Magelight UI isn't installed: the ledger is in SKSE Menu Framework");
			return;
		}
		const std::string page = PagePath();
		if (page.empty()) {
			spdlog::warn("Magelight UI {} is there, but Data\\Magelight\\Hearthlord\\views\\ledger\\index.html isn't", g_api->hostVersion);
			g_api = nullptr;
			return;
		}
		ML::ModDesc d{};
		d.size = sizeof(d);
		d.modId = "Hearthlord";
		d.displayName = "Hearthlord";
		d.modVersion = 0;
		d.minHostVersion = ML::PackVersion(1, 5, 0);
		d.callbackThread = ML::CallbackThread::GameThread;
		d.onEvent = &OnEvent;
		d.onLog = &OnLog;
		d.user = nullptr;
		d.sessionName = nullptr;
		if (const auto r = g_api->RegisterMod(&d, &g_mod); r != ML::Result::Ok) {
			spdlog::warn("Magelight UI {}: Hearthlord couldn't register (result {}; it needs 1.5.0 or newer)", g_api->hostVersion, static_cast<int>(r));
			g_api = nullptr;
			return;
		}
		ML::ViewDesc vd{};
		vd.size = sizeof(vd);
		vd.name = "ledger";
		vd.htmlPath = page.c_str();
		vd.anchor = ML::Anchor::TopLeft;
		vd.fullscreen = true;
		vd.clickThrough = false;
		vd.startVisible = false;
		vd.layer = ML::Layer::Panel;
		vd.uiScale = 0.0f;
		vd.onDomReady = nullptr;
		if (g_api->CreateViewEx(g_mod, &vd, &g_view) != ML::Result::Ok || !g_view) {
			spdlog::warn("Magelight UI: the ledger page wasn't made ({})", g_api->GetLastErrorMessage(g_mod));
			g_view = 0;
			return;
		}
		g_api->RegisterJSListenerEx(g_view, "act", &OnAct, nullptr);
		g_api->RegisterJSListenerEx(g_view, "ui", &OnUi, nullptr);
		if (Host(3111)) {
			g_api->SetViewPrepaint(g_view, true);
		}
		// The cursor the game shows (its Interface\cursormenu.swf: a cursor mod's, read on the spot), as in Hearthsworn's
		// ledger, instead of Magelight's arrow; without one, the page's own (img/cursor.png). The I-beam stays over text
		if (Host(3100) && g_api->QueryCapability("cursor") == 1) {
			GameCursor::Found gc;
			const bool        own = GameCursor::Read(gc);
			ML::CursorDesc    cd{};
			cd.size = sizeof(cd);
			cd.hotspotX = own ? gc.hotX : 1.0f;
			cd.hotspotY = own ? gc.hotY : 1.0f;
			cd.height = own ? gc.height : 58.0f;  // (vanilla: 42 px in a 640x480 movie, placed at 0.62)
			cd.pressShrink = true;
			for (const auto state : { ML::kCursorArrow, ML::kCursorPointer }) {
				cd.state = state;
				cd.imagePath = !own ? "img/cursor.png" : state == ML::kCursorPointer ? gc.pointer.c_str() : gc.arrow.c_str();
				if (const auto r = g_api->SetViewCursor(g_view, &cd); r != ML::Result::Ok) {
					spdlog::info("Tenants page: the game's cursor wasn't taken ({}): Magelight's arrow", g_api->GetLastErrorMessage(g_mod));
					break;
				}
			}
		}
		if (Host(2900)) {
			g_api->SetViewSounds(g_view, "UIJournalOpen", "UIJournalClose");
		}
		std::thread(Loop).detach();
		spdlog::info("Magelight UI {}: the ledger is its page", g_api->hostVersion);
	}

	bool Available() { return g_api && g_view && !g_dead; }
	bool IsOpen() { return g_open || g_wantOpen; }

	void Open(RE::FormID a_house, int a_hold, const std::string& a_note)
	{
		if (!Available() || IsOpen()) {
			return;
		}
		g_focusHouse = a_house;
		g_focusHold = a_hold;
		g_note = a_note;
		if (a_house) {
			g_shownHouse = a_house;
		}
		g_needState = true;
		std::uint32_t flags = ML::kUIModeFlagPause;
		if (Host(10100)) {
			flags |= ML::kUIModeFlagReclaim;
		}
		g_wantOpen = true;
		if (const auto r = g_api->RequestUIMode(g_view, flags); r != ML::Result::Ok) {
			g_wantOpen = false;
			spdlog::info("Ledger page: UI mode refused ({}: {})", static_cast<int>(r), g_api->GetLastErrorMessage(g_mod));
		}
	}

	void Close()
	{
		if (!g_api || !g_mod || !IsOpen()) {
			return;
		}
		if (!g_open && Host(10100) && g_api->CancelUIModeRequest(g_mod) == ML::Result::Ok) {
			g_wantOpen = false;
			return;
		}
		g_api->ReleaseUIMode(g_mod);
	}

	void Tick()
	{
		if (!g_api || !g_view) {
			return;
		}
		if (!g_open) {
			return;
		}
		Portraits::Tick();
		if (g_needLang.exchange(false)) {
			PushLang();
		}
		const auto now = std::chrono::steady_clock::now();
		const bool force = g_needState.exchange(false);
		if (!force && now - g_lastBuild < 1s) {
			return;
		}
		g_lastBuild = now;
		PushState(force);
		PushFocus();
		if (!g_note.empty()) {
			Toast(g_note, "warn");
			g_note.clear();
		}
	}
}
