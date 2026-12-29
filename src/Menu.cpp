// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
//
// SKSE Menu Framework: "Hearthlord" with two pages.
//   Holdings - the houses of the holds where you're Thane: their taxes, what they can pay and owe, who lives there,
//              kicking people out and letting them back in, moving them, buying houses, new tenants, jail, the
//              collector, standing (the same as Tenants, for when Magelight UI isn't there)
//   Settings - the key (Bind / Unbind), tax day, back pay, the most tax, the default tax, the message, the language
#include "Menu.h"
#include "BuildFlags.h"
#include "Config.h"
#include "Holds.h"
#include "Houses.h"
#include "Hub.h"
#include "InKind.h"
#include "Lang.h"
#include "WebUi.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include "SKSEMenuFramework.h"

namespace Menu
{
	namespace
	{
		namespace UI = ImGuiMCP;

		void Hint(const std::string& a_text)
		{
			UI::TextDisabled("%s", a_text.c_str());
			UI::Spacing();
		}
		const char* L(std::string_view a_key) { return Lang::T(a_key).c_str(); }
		std::string W(std::string_view a_key) { return fmt::format("{}##{}", Lang::T(a_key), a_key); }

		const UI::ImVec4 kGold{ 0.87f, 0.75f, 0.47f, 1.0f };
		const UI::ImVec4 kWarn{ 0.91f, 0.73f, 0.37f, 1.0f };
		const UI::ImVec4 kBad{ 0.89f, 0.44f, 0.36f, 1.0f };

		std::map<RE::FormID, int> g_edits;  // a tax being dragged, until the game's copy has it
		std::string               g_note;   // the last word back from the game (kicked out, let back in...)
		std::mutex                g_noteMx;
		std::map<RE::FormID, std::vector<Houses::Candidate>> g_tenants;  // who could move in, by house (asked for)

		const char* Band(int a_v, bool a_mood)
		{
			const int b = a_v >= 60 ? 5 : a_v >= 20 ? 4 : a_v > -20 ? 3 : a_v > -60 ? 2 : 1;
			return Lang::T((a_mood ? "mood." : "band.") + std::to_string(b)).c_str();
		}

		void Do(std::function<void(std::string&)> a_fn)
		{
			Houses::Queue([fn = std::move(a_fn)] {
				std::string msg;
				fn(msg);
				Houses::Refresh();
				if (!msg.empty()) {
					std::lock_guard lk(g_noteMx);
					g_note = std::move(msg);
				}
			});
		}

		std::string When(float a_days)
		{
			const int hours = static_cast<int>(std::ceil(a_days * 24.0f));
			if (hours <= 1) {
				return Lang::T("when.hour");
			}
			if (hours < 24) {
				return Lang::F("when.hours", hours);
			}
			const int days = static_cast<int>(std::round(a_days));
			return days == 1 ? Lang::T("when.tomorrow") : Lang::F("when.days", days);
		}

		std::string MeansWord(int a_means)
		{
			return Lang::T(a_means < 40 ? "means.poor" : a_means < 90 ? "means.modest" : a_means < 180 ? "means.comfortable" : "means.wealthy");
		}

		void HouseBody(const Houses::House& h, const Houses::View& a_v)
		{
			const int max = Config::Get().maxTax;
			int       tax = g_edits.contains(h.cell) ? g_edits[h.cell] : h.tax;
			if (g_edits.contains(h.cell) && g_edits[h.cell] == h.tax) {
				g_edits.erase(h.cell);
			}
			UI::SetNextItemWidth(260.0f);
			if (UI::SliderInt(W("menu.tax").c_str(), &tax, 0, max, Lang::T("menu.taxFormat").c_str())) {
				tax = (tax + 2) / 5 * 5;
				g_edits[h.cell] = tax;
				const auto cell = h.cell;
				Do([cell, tax](std::string&) { Houses::SetTax(cell, tax); });
			}
			UI::Text("%s", Lang::F("menu.means", h.means, MeansWord(h.means)).c_str());
			if (tax > h.means && h.athome > 0) {
				UI::SameLine();
				UI::TextColored(kWarn, "%s", L("menu.tooHigh"));
			}
			if (h.arrears > 0) {
				UI::TextColored(kBad, "%s", Lang::F("menu.owes", h.arrears).c_str());
				UI::SameLine();
				if (UI::SmallButton(L("menu.forgive"))) {
					const auto cell = h.cell;
					Do([cell](std::string& m) { Houses::Forgive(cell, m); });
				}
			}
			UI::TextDisabled("%s", Lang::F("menu.paidSoFar", h.paid).c_str());
			if (h.prepaid > 0) {
				UI::TextColored(kGold, "%s", L("menu.prepaid"));
			}
			if (h.ahead > 0) {
				UI::TextColored(kGold, "%s", L("menu.ahead"));
			}
			if (Config::Get().standing) {
				UI::Text("%s", Lang::F("menu.mood", Band(h.mood, true), h.mood).c_str());
			}
			const auto row = std::ranges::find_if(a_v.holds, [&](const auto& x) { return x.i == h.hold; });
			if (h.owned) {
				UI::TextColored(kGold, "%s", Lang::F("menu.owned", row != a_v.holds.end() ? row->stand.shareOwned : Config::Get().ownedJarlShare).c_str());
			} else {
				UI::TextDisabled("%s", Lang::F("menu.jarlKeeps", row != a_v.holds.end() ? row->stand.share : Config::Get().jarlShare).c_str());
				UI::SameLine();
				if (UI::SmallButton(Lang::F("menu.buy", h.price).c_str())) {
					const auto cell = h.cell;
					Do([cell](std::string& m) { Houses::Buy(cell, m); });
				}
			}

			if (UI::BeginTable("res", 4, UI::ImGuiTableFlags_RowBg | UI::ImGuiTableFlags_SizingStretchProp)) {
				UI::TableSetupColumn(L("col.name"));
				UI::TableSetupColumn(L("col.role"));
				UI::TableSetupColumn(L("col.pays"));
				UI::TableSetupColumn("");
				UI::TableHeadersRow();
				for (const auto& r : h.residents) {
					UI::PushID(static_cast<int>(r.id));
					UI::TableNextRow();
					UI::TableNextColumn();
					if (r.evicted) {
						UI::TextColored(kWarn, "%s", r.name.c_str());
					} else {
						UI::Text("%s", r.name.c_str());
					}
					UI::TableNextColumn();
					UI::TextDisabled("%s", r.evicted ? L("menu.onStreet") : r.role.c_str());
					UI::TableNextColumn();
					if (r.child || r.evicted) {
						UI::TextDisabled("-");
					} else {
						UI::Text("%s", Lang::F("gold", r.income).c_str());
					}
					UI::TableNextColumn();
					const auto cell = h.cell;
					const auto id = r.id;
					if (r.jailed) {
						UI::TextColored(kBad, "%s", Lang::F("menu.inJail", static_cast<int>(std::ceil(r.jailLeft))).c_str());
						UI::SameLine();
						if (UI::SmallButton(L("menu.letOut"))) {
							Do([id](std::string& m) { Houses::LetOut(id, m); });
						}
					} else if (r.evicted) {
						if (UI::SmallButton(L("menu.letBack"))) {
							Do([cell, id](std::string& m) { Houses::LetBack(cell, id, m); });
						}
						if (r.back > 0) {
							UI::SameLine();
							UI::TextDisabled("%s", Lang::F("menu.back", r.back).c_str());
						} else if (!r.child && Config::Get().inKind && InKind::Available()) {
							UI::SameLine();
							UI::TextDisabled("%s", Lang::T("menu.backFavors").c_str());
						}
						if (!r.inn.empty()) {
							UI::SameLine();
							UI::TextDisabled("%s", Lang::F("menu.atInn", r.inn).c_str());
						}
					} else if (r.canEvict) {
						if (UI::SmallButton(L("menu.evict"))) {
							Do([cell, id](std::string& m) { Houses::Evict(cell, id, m); });
						}
					} else {
						UI::TextDisabled("%s", r.why.c_str());
					}
					if (r.overdue) {
						UI::SameLine();
						UI::TextColored(kBad, "%s", L("menu.overdue"));
					}
					if (!r.jailed) {
						if (r.moved) {
							UI::SameLine();
							if (UI::SmallButton(L("menu.sendHome"))) {
								Do([id](std::string& m) { Houses::SendHome(id, m); });
							}
						}
						UI::SameLine();
						UI::SetNextItemWidth(150.0f);
						if (UI::BeginCombo("##move", L("menu.move"))) {
							for (const auto& o : a_v.houses) {
								if (o.hold == h.hold && o.cell != h.cell && UI::Selectable(o.name.c_str())) {
									const auto to = o.cell;
									Do([cell, id, to](std::string& m) { Houses::MoveTo(cell, id, to, m); });
								}
							}
							UI::EndCombo();
						}
					}
					UI::PopID();
				}
				UI::EndTable();
			}
			{
				const auto cell = h.cell;
				if (UI::SmallButton(L("menu.findTenant"))) {
					Houses::Queue([cell] {
						auto list = Houses::Tenants(cell);
						std::lock_guard lk(g_noteMx);
						g_tenants[cell] = std::move(list);
					});
				}
				std::vector<Houses::Candidate> list;
				{
					std::lock_guard lk(g_noteMx);
					if (const auto it = g_tenants.find(cell); it != g_tenants.end()) {
						list = it->second;
					}
				}
				if (g_tenants.contains(cell)) {
					UI::SameLine();
					UI::SetNextItemWidth(320.0f);
					if (list.empty()) {
						UI::TextDisabled("%s", L("menu.tenantNone"));
					} else if (UI::BeginCombo("##tenant", L("menu.tenantPick"))) {
						for (const auto& c : list) {
							const auto label = fmt::format("{}  ({}{})##{}", c.name, Lang::T("menu.tenant." + std::to_string(c.kind)), c.from.empty() ? "" : ": " + c.from, c.id);
							if (UI::Selectable(label.c_str())) {
								const auto id = c.id, from = c.fromCell;
								Do([cell, id, from](std::string& m) { Houses::MoveTo(from, id, cell, m); });
								std::lock_guard lk(g_noteMx);
								g_tenants.erase(cell);
							}
						}
						UI::EndCombo();
					}
				}
			}
			if (std::ranges::count_if(h.residents, [](const auto& r) { return r.canEvict; }) > 1) {
				if (UI::Button(L("menu.evictAll"))) {
					const auto cell = h.cell;
					Do([cell](std::string& m) { Houses::EvictAll(cell, m); });
				}
			}
		}

		void __stdcall HoldingsPage()
		{
			const auto v = Houses::Cached();
			if (!v.ready) {
				Hint(Lang::T("menu.load"));
				return;
			}
			if (WebUi::Available()) {
				if (UI::Button(L("menu.openLedger"))) {
					Houses::Queue([] { WebUi::Open(); });
				}
				Hint(Lang::F("menu.openLedger.hint", Config::KeyName(Config::Get().key)));
			}
			{
				std::lock_guard lk(g_noteMx);
				if (!g_note.empty()) {
					UI::TextColored(kGold, "%s", g_note.c_str());
				}
			}
			if (v.uninstalled) {
				UI::TextColored(kGold, "%s", L("menu.uninstalled"));
				if (UI::Button(L("set.resume"))) {
					Do([](std::string& m) { Houses::Resume(m); });
				}
				return;
			}
			const auto day = Lang::Day(Config::Get().taxDay);
			UI::Text("%s", Lang::F("menu.taxDay", day, When(v.daysToTaxDay)).c_str());
			UI::Text("%s", Lang::F("menu.collected", v.collected).c_str());
			if (std::ranges::none_of(v.holds, [](const auto& h) { return h.thane; })) {
				Hint(Lang::T("menu.noThane"));
			}
			for (const auto& hold : v.holds) {
				if (!hold.thane) {
					continue;
				}
				int n = 0, weekly = 0, behind = 0;
				for (const auto& h : v.houses) {
					if (h.hold == hold.i) {
						++n;
						weekly += h.athome > 0 ? h.tax : 0;
						behind += h.arrears > 0 ? 1 : 0;
					}
				}
				UI::PushID(hold.i);
				if (UI::CollapsingHeader(fmt::format("{}  -  {}###hold", hold.title, Lang::F("menu.holdLine", n, weekly, behind)).c_str())) {
					if (Config::Get().standing) {
						const auto& st = hold.stand;
						UI::Text("%s", Lang::F("menu.standing", hold.jarl, Band(st.jarl, false), st.jarl, st.share, st.shareOwned).c_str());
						if (st.revoked) {
							UI::TextColored(kBad, "%s", L("menu.revoked"));
						} else if (st.warned) {
							UI::TextColored(kWarn, "%s", L("menu.warned"));
						}
						for (const auto& [town, o] : st.towns) {
							UI::TextDisabled("%s", Lang::F("menu.town", town, Band(o, false), o).c_str());
						}
					}
					if (hold.carl.state > 0 && hold.carl.state != 3) {
						bool on = hold.carl.on;
						if (UI::Checkbox(Lang::F("menu.collector", hold.carl.name).c_str(), &on)) {
							const int i = hold.i;
							Do([i, on](std::string& m) { Houses::SetCollector(i, on, m); });
						}
						if (hold.carl.state == 2 && hold.carl.on) {
							UI::SameLine();
							UI::TextColored(kWarn, "%s", L("menu.collectorAway"));
						}
					}
					static std::array<int, Holds::kCount> all{};
					UI::SetNextItemWidth(200.0f);
					UI::SliderInt(W("menu.taxEvery").c_str(), &all[hold.i], 0, Config::Get().maxTax, Lang::T("menu.taxFormat").c_str());
					UI::SameLine();
					if (UI::SmallButton(L("menu.apply"))) {
						const int i = hold.i, gold = all[hold.i];
						Do([i, gold](std::string&) { Houses::SetTaxAll(i, gold); });
					}
					for (const auto& h : v.houses) {
						if (h.hold != hold.i) {
							continue;
						}
						UI::PushID(static_cast<int>(h.cell));
						const auto label = fmt::format("{}  ({}{})###house", h.name, Lang::F("menu.houseLine", h.tax, h.athome),
							h.arrears > 0 ? Lang::F("menu.houseOwes", h.arrears) : std::string{});
						if (UI::TreeNode(label.c_str())) {
							HouseBody(h, v);
							UI::TreePop();
						}
						UI::PopID();
					}
				}
				UI::PopID();
			}
			if (!v.account.empty()) {
				UI::SeparatorText(L("menu.account"));
				for (std::size_t i = 0; i < v.account.size() && i < 12; ++i) {
					const auto& l = v.account[i];
					UI::Text("%s", Lang::F("menu.accountLine", l.house, l.paid).c_str());
					if (l.shortBy > 0) {
						UI::SameLine();
						UI::TextColored(kBad, "%s", Lang::F("menu.short", l.shortBy).c_str());
					}
				}
			}
		}

		void __stdcall SettingsPage()
		{
			auto& v = Config::Edit();
			bool  c = false;

			UI::SeparatorText(L("set.key"));
			UI::Text("%s:", L("set.key.label"));
			UI::SameLine();
			// (picked from the list: the keyboard isn't read for it)
			UI::SetNextItemWidth(180.0f);
			if (UI::BeginCombo("##hearthlordKey", Config::KeyName(v.key))) {
				for (const auto& [code, name] : Config::Keys()) {
					if (code == 0x01) {
						continue;  // (Esc: the game's)
					}
					if (UI::Selectable(name, code == v.key)) {
						v.key = code;
						c = true;
						Hub::KeyChanged();
					}
				}
				UI::EndCombo();
			}
			UI::SameLine();
			if (UI::Button(L("set.unbind")) && v.key > 0) {
				v.key = 0;
				c = true;
				Hub::KeyChanged();
			}
			Hint(Lang::T("set.key.hint"));
			if (!Hub::OwnKeyOn()) {
				Hint(Lang::T("set.key.hub"));
			}

			UI::SeparatorText(L("set.taxes"));
			std::array<std::string, 7> days;
			std::array<const char*, 7> items{};
			for (int i = 0; i < 7; ++i) {
				days[i] = Lang::Day(i);
				items[i] = days[i].c_str();
			}
			c |= UI::Combo(W("set.taxDay").c_str(), &v.taxDay, items.data(), 7);
			Hint(Lang::T("set.taxDay.hint"));
			c |= UI::SliderInt(W("set.backPay").c_str(), &v.backPayWeeks, 1, 52);
			Hint(Lang::T("set.backPay.hint"));
			c |= UI::SliderInt(W("set.jarlShare").c_str(), &v.jarlShare, 0, 100, "%d%%");
			Hint(Lang::T("set.jarlShare.hint"));
			c |= UI::SliderInt(W("set.ownedShare").c_str(), &v.ownedJarlShare, 0, 100, "%d%%");
			Hint(Lang::T("set.ownedShare.hint"));
			c |= UI::SliderInt(W("set.jailWeeks").c_str(), &v.jailWeeks, 0, 12);
			Hint(Lang::T("set.jailWeeks.hint"));
			c |= UI::SliderInt(W("set.jailDays").c_str(), &v.jailDays, 1, 30);
			c |= UI::SliderInt(W("set.finePct").c_str(), &v.finePercent, 0, 300, "%d%%");
			c |= UI::SliderInt(W("set.innBeds").c_str(), &v.innBeds, 0, 20);
			Hint(Lang::T("set.innBeds.hint"));
			c |= UI::SliderInt(W("set.squeeze").c_str(), &v.collectorSqueeze, 0, 200, "%d%%");
			c |= UI::SliderInt(W("set.carlCut").c_str(), &v.collectorCut, 0, 100, "%d%%");
			Hint(Lang::T("set.collector.hint"));
			c |= UI::Checkbox(W("set.standing").c_str(), &v.standing);
			Hint(Lang::T("set.standing.hint"));
			if (UI::SliderInt(W("set.maxTax").c_str(), &v.maxTax, 10, 2000)) {
				v.defaultTax = (std::min)(v.defaultTax, v.maxTax);
				c = true;
			}
			Hint(Lang::T("set.maxTax.hint"));
			c |= UI::SliderInt(W("set.defaultTax").c_str(), &v.defaultTax, 0, v.maxTax);
			Hint(Lang::T("set.defaultTax.hint"));
			if (InKind::Available()) {
				c |= UI::Checkbox(W("set.inKind").c_str(), &v.inKind);
				Hint(Lang::T("set.inKind.hint"));
				if (v.inKind) {
					UI::Text("%s", L("set.favorsWith"));
					UI::SameLine();
					c |= UI::RadioButton(W("set.favorsWith.both").c_str(), &v.favorsWith, 0);
					UI::SameLine();
					c |= UI::RadioButton(W("set.favorsWith.women").c_str(), &v.favorsWith, 1);
					UI::SameLine();
					c |= UI::RadioButton(W("set.favorsWith.men").c_str(), &v.favorsWith, 2);
				}
				if (v.inKind && InKind::Has(0) && InKind::Has(1)) {
					c |= UI::RadioButton(W("set.scene.ostim").c_str(), &v.sceneMod, 0);
					UI::SameLine();
					c |= UI::RadioButton(W("set.scene.sexlab").c_str(), &v.sceneMod, 1);
					Hint(Lang::T("set.sceneMod.hint"));
				}
				if (v.inKind && InKind::Mod() == 0) {
					c |= UI::Checkbox(W("set.manualScenes").c_str(), &v.manualScenes);
					Hint(Lang::T("set.manualScenes.hint"));
				}
			}

			UI::SeparatorText(L("set.interface"));
			c |= UI::SliderInt(W("set.uiScale").c_str(), &v.uiScale, 70, 130, "%d%%");
			c |= UI::SliderInt(W("set.fontScale").c_str(), &v.fontScale, 60, 150, "%d%%");
			c |= UI::SliderInt(W("set.scrollSpeed").c_str(), &v.scrollSpeed, 50, 500, "%d%%");
			Hint(Lang::T("set.interface.hint"));

			UI::SeparatorText(L("set.messages"));
			c |= UI::Checkbox(fmt::format("\"{}\"##msg", Lang::F("msg.collected.behind", Lang::T("hold.Whiterun.name"), 140, 2)).c_str(), &v.msgCollected);

			UI::SeparatorText(L("set.language"));
			static const auto langs = Lang::Available();
			std::vector<std::string> names{ Lang::F("set.language.game", Lang::Game()) };
			int                      sel = 0;
			for (std::size_t i = 0; i < langs.size(); ++i) {
				names.push_back(langs[i].name);
				if (!v.language.empty() && langs[i].file == v.language) {
					sel = static_cast<int>(i) + 1;
				}
			}
			std::vector<const char*> ptrs;
			for (const auto& n : names) {
				ptrs.push_back(n.c_str());
			}
			if (UI::Combo("##language", &sel, ptrs.data(), static_cast<int>(ptrs.size()))) {
				v.language = sel == 0 ? std::string{} : langs[sel - 1].file;
				Lang::Load(v.language);
				c = true;
			}

#if TL_TESTING
			UI::SeparatorText("Testing");
			Hint("Only in builds made for testing. Thane of every hold sets the game's own Thane flag for each hold's ruling Jarl "
				 "(no housecarl, weapon or quest); Take back undoes it. Tax day now collects a week's taxes straight away.");
			if (UI::Button("Make me Thane of every hold")) {
				Do([](std::string&) { Houses::Test::Thane(true); });
			}
			UI::SameLine();
			if (UI::Button("Take back the test titles")) {
				Do([](std::string&) { Houses::Test::Thane(false); });
			}
			UI::SameLine();
			if (UI::Button("Tax day now")) {
				Do([](std::string&) { Houses::CollectNow(); });
			}
#endif

			if (c) {
				Config::Save();
			}
			UI::Spacing();
			Hint(Lang::T("set.saved"));

			UI::SeparatorText(L("set.uninstall"));
			Hint(Lang::T("set.uninstall.hint"));
			static bool sure = false;
			UI::Checkbox(L("set.uninstall.sure"), &sure);
			if (sure) {
				UI::SameLine();
				if (UI::Button(L("set.uninstall"))) {
					sure = false;
					Do([](std::string& m) { Houses::PrepareUninstall(m); });
				}
			}
			{
				std::lock_guard lk(g_noteMx);
				if (!g_note.empty()) {
					UI::TextColored(kGold, "%s", g_note.c_str());
				}
			}
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			spdlog::info("SKSE Menu Framework not installed: settings are in Hearthlord.ini");
			return;
		}
		SKSEMenuFramework::SetSection(L("menu.section"));
		SKSEMenuFramework::AddSectionItem(L("menu.holdings"), HoldingsPage);
		SKSEMenuFramework::AddSectionItem(L("menu.settings"), SettingsPage);
		spdlog::info("Pages added to SKSE Menu Framework");
	}
}
