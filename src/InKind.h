// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
//
// Paying in kind: a grown-up tenant whose household is overdue can settle it with a scene instead of gold (OStim
// Standalone, the default; or SexLab, the fallback, through SexLabUtil.GetAPI().QuickStart with the hook
// "Hearthlord": HookAnimationStart_/HookAnimationEnd_Hearthlord), from
// the player's line "You can pay your taxes in other ways." in dialogue (OStim Standalone, optional: without it the line
// never shows). The scene goes through OStim's own Papyrus API, as Frustrated Wives' does (OActor.VerifyActors,
// OThreadBuilder.Create / NoPostDialogue / NoAutoMode / Start: with ManualScenes on, you pick the scenes yourself), and
// its end is heard as OStim's ostim_thread_end mod event for the player's thread (always thread 0).
#pragma once

namespace InKind
{
	void Install();      // kDataLoaded: is OStim there; the mod event sink
	bool Available();    // a scene framework is installed: OStim Standalone (OStim.esp) or SexLab (SexLab.esm)
	bool Has(int a_mod); // 0 OStim Standalone, 1 SexLab: installed
	bool Offers(RE::Actor* a);  // Settings' "with": women, men or both (not a child: IsMinor)
	int  Mod();          // the one the scenes go through: Config's SceneMod if installed, else the other (-1 none)
	bool IsMinor(RE::Actor* a_actor);  // a child by any measure (the actor's flag, its race's, its class): never a scene, never a payer
	bool Busy();         // a scene for a tenant is starting or under way

	// Why a_actor can't pay in kind with you right now ("" : they can). Game thread
	std::string Why(RE::Actor* a_actor);

	// Starts the scene (game thread). a_done runs on the game thread once the scene has ended, a_started when it begins,
	// a_failed if it never does (OStim said no, or never answered). false, with a_msg, when it can't be tried at all
	// (then none of them runs)
	bool Start(RE::Actor* a_actor, std::function<void()> a_done, std::string& a_msg, std::function<void()> a_started = {},
		std::function<void()> a_failed = {});
}
