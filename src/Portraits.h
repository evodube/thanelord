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
// Portraits of the tenants for the rolls, drawn by Phantasm (an optional SKSE plugin, Phantasm.dll) as Hearthshop draws
// its hired hands: each one standing, cut out on a transparent ground, saved once as a PNG in
// Data\Magelight\Hearthlord\people (named by their plugin and form id, kept between games), drawn when they're near
// (loaded) the first time the rolls show them. Without Phantasm the rolls draw silhouettes.
#pragma once

namespace Portraits
{
	void          Startup();                        // kDataLoaded: the portraits already made, and Phantasm
	void          Tick();                           // game thread: the next portrait asked for
	bool          Available();                      // Phantasm is installed
	std::string   Url(RE::FormID a_actor);          // "../../people/<file>", or "" (asked for: drawn when they're near)
	std::uint32_t Stamp();                          // counts up with each new portrait
}
