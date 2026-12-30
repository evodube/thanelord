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
// The mod's text (messages, the SKSE Menu Framework pages) in the player's language:
// Data\SKSE\Plugins\Hearthlord\Translations\<language>.txt, "key = value" lines in UTF-8 (# notes, \n a new line).
// The language is the one set in Hearthlord.ini (Language=), else the game's own (sLanguage). Any key a translation
// leaves out comes from english.txt, and from the key's own name if even that's missing.
#pragma once

namespace Lang
{
	void Load(const std::string& a_language);  // "" : the game's language

	const std::string& T(std::string_view a_key);

	// T(a_key) with {0} {1} ... filled in; a translation whose placeholders don't fit falls back to English
	std::string FormatWith(std::string_view a_key, fmt::format_args a_args);
	template <class... Args>
	std::string F(std::string_view a_key, const Args&... a_args)
	{
		return FormatWith(a_key, fmt::make_format_args(a_args...));
	}

	struct Language
	{
		std::string file;  // "german"
		std::string name;  // "Deutsch" (its language.name)
	};
	std::vector<Language> Available();  // the translation files there are
	std::string           Game();       // the game's language as a file name ("english", "german" ...)
	std::string           Current();    // the language loaded
}

namespace Lang
{
	std::string Day(int a_day);  // the game's own name for a day of the week (0 Sundas ... 6 Loredas)
}

namespace Lang
{
	std::string AllJson();  // every line (English, then the translation over it) as one JSON object, for the ledger page
}
