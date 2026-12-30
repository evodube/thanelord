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
#include "Lang.h"

namespace Lang
{
	namespace
	{
		using Table = std::unordered_map<std::string, std::string>;

		const std::filesystem::path kDir = L"Data\\SKSE\\Plugins\\Hearthlord\\Translations";

		std::mutex                                g_mtx;
		std::vector<std::unique_ptr<const Table>> g_keep;  // every table loaded stays alive: T() hands out references
		std::atomic<const Table*>                 g_text{ nullptr };
		std::atomic<const Table*>                 g_english{ nullptr };
		std::string                               g_current = "english";

		std::string Trim(std::string_view s)
		{
			const auto a = s.find_first_not_of(" \t");
			const auto b = s.find_last_not_of(" \t\r");
			return a == std::string_view::npos ? std::string{} : std::string(s.substr(a, b - a + 1));
		}

		Table Read(const std::string& a_language)
		{
			Table         t;
			std::ifstream in(kDir / (a_language + ".txt"), std::ios::binary);
			if (!in) {
				return t;
			}
			std::string line;
			bool        first = true;
			while (std::getline(in, line)) {
				if (first && line.starts_with("\xEF\xBB\xBF")) {
					line.erase(0, 3);  // (a UTF-8 BOM)
				}
				first = false;
				const auto s = Trim(line);
				const auto eq = s.find('=');
				if (s.empty() || s[0] == '#' || eq == std::string::npos) {
					continue;
				}
				auto value = Trim(std::string_view(s).substr(eq + 1));
				for (std::size_t p = 0; (p = value.find("\\n", p)) != std::string::npos;) {
					value.replace(p, 2, "\n");
					++p;
				}
				t[Trim(std::string_view(s).substr(0, eq))] = std::move(value);
			}
			return t;
		}

		std::string Lower(std::string s)
		{
			std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return s;
		}
	}

	std::string Game()
	{
		auto* ini = RE::INISettingCollection::GetSingleton();
		auto* s = ini ? ini->GetSetting("sLanguage:General") : nullptr;
		const auto* v = s ? s->GetString() : nullptr;
		auto        lang = Lower(v && *v ? v : "english");
		if (lang.starts_with("portug") || lang.starts_with("brazil") || lang == "ptbr" || lang == "pt-br") {
			return "portuguese_br";
		}
		return lang;
	}

	void Load(const std::string& a_language)
	{
		std::lock_guard lk(g_mtx);
		if (!g_english.load()) {
			auto eng = std::make_unique<const Table>(Read("english"));
			if (eng->empty()) {
				spdlog::warn("Translations\\english.txt not found: the menu and messages show their keys");
			}
			g_english = eng.get();
			g_keep.push_back(std::move(eng));
		}
		const auto want = a_language.empty() ? Game() : Lower(a_language);
		if (want == "english") {
			g_text = g_english.load();
			g_current = "english";
		} else {
			auto t = std::make_unique<const Table>(Read(want));
			if (t->empty()) {
				spdlog::info("No translation for '{}': English", want);
				g_text = g_english.load();
				g_current = "english";
			} else {
				g_text = t.get();
				g_keep.push_back(std::move(t));
				g_current = want;
			}
		}
		spdlog::info("Language: {}{}", g_current, a_language.empty() ? " (the game's)" : "");
	}

	const std::string& T(std::string_view a_key)
	{
		static const std::string empty;
		const std::string        key(a_key);
		for (const auto* t : { g_text.load(), g_english.load() }) {
			if (t) {
				if (auto it = t->find(key); it != t->end()) {
					return it->second;
				}
			}
		}
		// (not in English either: the key itself, kept so the reference stays valid)
		std::lock_guard lk(g_mtx);
		static std::unordered_map<std::string, std::string> missing;
		return missing.try_emplace(key, key).first->second;
	}

	std::string FormatWith(std::string_view a_key, fmt::format_args a_args)
	{
		try {
			return fmt::vformat(T(a_key), a_args);
		} catch (...) {
		}
		const std::string key(a_key);
		if (const auto* eng = g_english.load()) {
			if (auto it = eng->find(key); it != eng->end()) {
				try {
					return fmt::vformat(it->second, a_args);
				} catch (...) {
				}
			}
		}
		return key;
	}

	std::vector<Language> Available()
	{
		std::vector<Language> out;
		std::error_code       ec;
		for (const auto& e : std::filesystem::directory_iterator(kDir, ec)) {
			if (e.path().extension() != ".txt") {
				continue;
			}
			const auto file = Lower(e.path().stem().string());
			const auto t = Read(file);
			const auto it = t.find("language.name");
			out.push_back({ file, it != t.end() ? it->second : file });
		}
		std::ranges::sort(out, {}, &Language::file);
		return out;
	}

	std::string Current()
	{
		std::lock_guard lk(g_mtx);
		return g_current;
	}
}

namespace Lang
{
	std::string Day(int a_day)
	{
		constexpr std::array<const char*, 7> kGmst{ "sDaySunday", "sDayMonday", "sDayTuesday", "sDayWednesday", "sDayThursday", "sDayFriday", "sDaySaturday" };
		constexpr std::array<const char*, 7> kEnglish{ "Sundas", "Morndas", "Tirdas", "Middas", "Turdas", "Fredas", "Loredas" };
		a_day = std::clamp(a_day, 0, 6);
		auto*       gs = RE::GameSettingCollection::GetSingleton();
		auto*       set = gs ? gs->GetSetting(kGmst[a_day]) : nullptr;
		const auto* v = set ? set->GetString() : nullptr;
		return v && *v ? v : kEnglish[a_day];
	}
}

namespace Lang
{
	std::string AllJson()
	{
		nlohmann::json j = nlohmann::json::object();
		for (const auto* t : { g_english.load(), g_text.load() }) {
			if (t) {
				for (const auto& [k, v] : *t) {
					j[k] = v;
				}
			}
		}
		return j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
	}
}
