// Thane Lord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
#include "InKind.h"
#include "Config.h"
#include "Houses.h"
#include "Lang.h"

namespace InKind
{
	namespace
	{
		constexpr float kReach = 1500.0f;  // how near a tenant has to be (game units: about 21 m)

		bool                  g_ostim = false;
		std::atomic<int>      g_state{ 0 };  // 0 nothing, 1 starting, 2 under way
		std::function<void()> g_done;        // (game thread)
		std::function<void()> g_started;     // (game thread) the scene began
		std::function<void()> g_failed;      // (game thread) it never did
		RE::FormID            g_with = 0;
		std::chrono::steady_clock::time_point g_askedAt{};

		// a Papyrus call's result, handed to a_fn (on the VM's thread)
		class Result final : public RE::BSScript::IStackCallbackFunctor
		{
		public:
			explicit Result(std::function<void(RE::BSScript::Variable)> a_fn) : _fn(std::move(a_fn)) {}
			void operator()(RE::BSScript::Variable a_result) override { _fn(a_result); }
			bool CanSave() const override { return false; }
			void SetObject(const RE::BSTSmartPointer<RE::BSScript::Object>&) override {}

		private:
			std::function<void(RE::BSScript::Variable)> _fn;
		};

		template <class... Args>
		bool Call(const char* a_script, const char* a_fn, std::function<void(RE::BSScript::Variable)> a_then, Args... a_args)
		{
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm) {
				return false;
			}
			auto*                                                    args = RE::MakeFunctionArguments(std::move(a_args)...);
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> cb(new Result(std::move(a_then)));
			const bool ok = vm->DispatchStaticCall(a_script, a_fn, args, cb);
			if (!ok) {
				spdlog::warn("In kind: {}.{} couldn't be called (OStim's scripts not there?)", a_script, a_fn);
			}
			return ok;
		}


		int Int(const RE::BSScript::Variable& v) { return v.IsInt() ? v.GetSInt() : -1; }
		bool Bool(const RE::BSScript::Variable& v) { return v.IsBool() && v.GetBool(); }

		void Fail(const char* a_why)
		{
			spdlog::info("In kind: no scene ({})", a_why);
			Houses::Queue([] {
				auto failed = std::move(g_failed);
				g_state = 0;
				g_done = nullptr;
				g_started = nullptr;
				g_failed = nullptr;
				g_with = 0;
				if (failed) {
					failed();
				}
			});
		}

		// OStim's mod events: ostim_thread_start / ostim_thread_end, numArg the thread (the player's is 0)
		class Sink final : public RE::BSTEventSink<SKSE::ModCallbackEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const SKSE::ModCallbackEvent* a_e, RE::BSTEventSource<SKSE::ModCallbackEvent>*) override
			{
				if (!a_e || g_state == 0 || a_e->numArg != 0.0f) {
					return RE::BSEventNotifyControl::kContinue;
				}
				const std::string_view name = a_e->eventName.c_str();
				if (name == "ostim_thread_start" && g_state == 1) {
					g_state = 2;
					spdlog::info("In kind: the scene started");
					Houses::Queue([] {
						auto started = std::move(g_started);
						g_started = nullptr;
						g_failed = nullptr;
						if (started) {
							started();
						}
					});
				} else if (name == "ostim_thread_end" && g_state == 2) {
					spdlog::info("In kind: the scene ended");
					Houses::Queue([] {
						auto done = std::move(g_done);
						g_done = nullptr;
						g_state = 0;
						g_with = 0;
						if (done) {
							done();
						}
					});
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void Install()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		g_ostim = dh && dh->LookupModByName("OStim.esp");
		if (!g_ostim) {
			spdlog::info("OStim Standalone isn't installed: no paying in kind");
			return;
		}
		static Sink sink;
		if (auto* src = SKSE::GetModCallbackEventSource()) {
			src->AddEventSink(&sink);
		}
		spdlog::info("OStim Standalone is there: tenants can pay in kind");
	}

	bool Available() { return g_ostim; }

	// a child, by every measure the game has: the actor's own, its race's child flag, its base's race, and a class
	// called Child (a child race some mod didn't flag)
	bool IsMinor(RE::Actor* a)
	{
		if (!a || a->IsChild()) {
			return true;
		}
		auto* race = a->GetRace();
		if (race && race->data.flags.any(RE::RACE_DATA::Flag::kChild)) {
			return true;
		}
		auto* base = a->GetActorBase();
		auto* baseRace = base ? base->GetRace() : nullptr;
		if (baseRace && baseRace->data.flags.any(RE::RACE_DATA::Flag::kChild)) {
			return true;
		}
		const char* cls = base && base->npcClass ? base->npcClass->GetFullName() : nullptr;
		const char* edid = base && base->npcClass ? base->npcClass->GetFormEditorID() : nullptr;
		return (cls && _stricmp(cls, "Child") == 0) || (edid && _stricmp(edid, "Child") == 0) ||
		       (race && race->GetFormEditorID() && std::string_view(race->GetFormEditorID()).find("Child") != std::string_view::npos);
	}

	bool Busy()
	{
		// (a start OStim never answered: given up after a minute)
		if (g_state == 1 && std::chrono::steady_clock::now() - g_askedAt > 60s) {
			g_state = 0;
			g_done = nullptr;
			g_started = nullptr;
			if (auto failed = std::move(g_failed)) {
				g_failed = nullptr;
				Houses::Queue(std::move(failed));
			}
		}
		return g_state != 0;
	}

	std::string Why(RE::Actor* a)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!g_ostim || !a || !player) {
			return Lang::T("kind.noOstim");
		}
		if (IsMinor(a)) {
			return Lang::T("why.child");
		}
		if (a->IsDead(false) || a->IsHostileToActor(player)) {
			return Lang::T("kind.unwilling");
		}
		auto*      here = player->GetParentCell();
		auto*      there = a->GetParentCell();
		const bool indoors = (here && here->IsInteriorCell()) || (there && there->IsInteriorCell());
		if (!a->Is3DLoaded() || (indoors && here != there) || a->GetPosition().GetDistance(player->GetPosition()) > kReach) {
			return Lang::T("kind.notHere");
		}
		if (a->IsInCombat() || player->IsInCombat()) {
			return Lang::T("kind.combat");
		}
		if (Busy()) {
			return Lang::T("kind.busy");
		}
		return {};
	}

	bool Start(RE::Actor* a, std::function<void()> a_done, std::string& a_msg, std::function<void()> a_started, std::function<void()> a_failed)
	{
		// never with a child: refused here, before anything reaches OStim, whatever called it
		if (IsMinor(a)) {
			spdlog::warn("In kind: refused, {} is a child", a ? a->GetDisplayFullName() : "(none)");
			return false;
		}
		if (auto why = Why(a); !why.empty()) {
			a_msg = Lang::F("kind.cant", a ? a->GetDisplayFullName() : "", why);
			return false;
		}
		auto* player = RE::PlayerCharacter::GetSingleton();
		g_state = 1;
		g_done = std::move(a_done);
		g_started = std::move(a_started);
		g_failed = std::move(a_failed);
		g_with = a->GetFormID();
		g_askedAt = std::chrono::steady_clock::now();
		std::vector<RE::Actor*> actors{ player, a };
		spdlog::info("In kind: a scene with {} ({:08X})", a->GetDisplayFullName(), a->GetFormID());
		// OActor.VerifyActors, then OThreadBuilder.Create, NoPostDialogue, NoAutoMode (scenes picked by hand), Start, each
		// after the last has answered. A step OStim doesn't have (an older OStim) is skipped
		const bool manual = Config::Get().manualScenes;
		const bool ok = Call("OActor", "VerifyActors", [actors, manual](RE::BSScript::Variable v) {
			if (!Bool(v)) {
				Fail("OActor.VerifyActors said no");
				return;
			}
			Call("OThreadBuilder", "Create", [manual](RE::BSScript::Variable b) {
				const int builder = Int(b);
				if (builder < 0) {
					Fail("OThreadBuilder.Create said no");
					return;
				}
				auto start = [builder] {
					if (!Call("OThreadBuilder", "Start", [](RE::BSScript::Variable t) {
							if (Int(t) < 0) {
								Fail("OThreadBuilder.Start said no");
							}
						}, builder)) {
						Fail("OThreadBuilder.Start not there");
					}
				};
				auto noAuto = [builder, manual, start] {
					if (!manual || !Call("OThreadBuilder", "NoAutoMode", [start](RE::BSScript::Variable) { start(); }, builder)) {
						start();
					}
				};
				if (!Call("OThreadBuilder", "NoPostDialogue", [noAuto](RE::BSScript::Variable) { noAuto(); }, builder)) {
					noAuto();
				}
			}, actors);
		}, actors);
		if (!ok) {
			g_state = 0;
			g_done = nullptr;
			g_started = nullptr;
			g_failed = nullptr;
			a_msg = Lang::T("kind.noOstim");
		}
		return ok;
	}
}
