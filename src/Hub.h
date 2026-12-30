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
// The key, and Hearthhub (evodube's one key for all the menus: an optional SKSE plugin, Hearthhub.dll). With Hearthhub,
// Hearthlord's rolls are an entry in its launcher; while the player keeps it there, Hearthlord's own key (F6) is off.
// Picked from the launcher it does what the key does: at a house's door, that house; anywhere else, the rolls.
#pragma once

namespace Hub
{
	void Register();      // kPostLoad: into Hearthhub's launcher, if Hearthhub is there
	bool OwnKeyOn();      // Hearthlord's own key works (Hearthhub isn't managing it)
	void KeyChanged();    // the key was rebound: Hearthhub's settings show the new one
	void Pressed();       // game thread: the key (or the launcher): the house at the door, or the rolls
}
