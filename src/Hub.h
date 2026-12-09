// Thane Lord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
//
// The key, and Hearthhub (evodube's one key for all the menus: an optional SKSE plugin, Hearthhub.dll). With Hearthhub,
// Thane Lord's rolls are an entry in its launcher; while the player keeps it there, Thane Lord's own key (F6) is off.
// Picked from the launcher it does what the key does: at a house's door, that house; anywhere else, the rolls.
#pragma once

namespace Hub
{
	void Register();      // kPostLoad: into Hearthhub's launcher, if Hearthhub is there
	bool OwnKeyOn();      // Thane Lord's own key works (Hearthhub isn't managing it)
	void KeyChanged();    // the key was rebound: Hearthhub's settings show the new one
	void Pressed();       // game thread: the key (or the launcher): the house at the door, or the rolls
}
