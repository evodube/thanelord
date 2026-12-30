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
// (Hearthshop's Pictures, its portraits only)
#include "Portraits.h"

#include <wincodec.h>

#include "phantasm/Phantasm_API.h"  // Phantasm's public API (MIT, src/phantasm/LICENSE-Phantasm.txt)

namespace Portraits
{
	namespace
	{
		namespace PA = PHANTASM_API;

		const PA::Interface1* g_ph = nullptr;
		PA::ClientId          g_client = 0;

		std::mutex                                   g_mtx;
		constexpr const char*                        kPeople = "people";
		std::unordered_map<std::string, std::string> g_portraits;  // key -> file
		std::atomic<std::uint32_t>                   g_stamp{ 1 };

		std::unordered_set<RE::FormID>                                        g_want;
		std::unordered_set<RE::FormID>                                        g_drawn;  // this game
		std::unordered_map<RE::FormID, std::chrono::steady_clock::time_point> g_retryAt;
		bool                                                                  g_shooting = false;
		std::chrono::steady_clock::time_point                                 g_shotSince{};

		std::filesystem::path Folder(const char* a_sub)
		{
			std::error_code ec;
			return std::filesystem::absolute(std::filesystem::path("Data\\Magelight\\Hearthlord") / a_sub, ec);
		}

		std::string Key(const RE::TESForm* a_form)
		{
			std::string   file = "FF";
			std::uint32_t id = a_form->GetFormID();
			if (const auto* f = a_form->GetFile(0); f && (a_form->GetFormID() >> 24) != 0xFF) {
				file = std::string(f->GetFilename());
				id = a_form->GetLocalFormID();
			}
			for (auto& c : file) {
				if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '.') {
					c = '_';
				}
			}
			return fmt::format("{}_{:06X}", file, id);
		}

		// ---- saving (a worker thread): a PNG with its alpha
		bool WritePng(const std::filesystem::path& a_path, const std::vector<std::uint8_t>& a_bgra, unsigned a_w, unsigned a_h)
		{
			const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
			bool          ok = false;
			{
				IWICImagingFactory*    fac = nullptr;
				IWICStream*            st = nullptr;
				IWICBitmapEncoder*     enc = nullptr;
				IWICBitmapFrameEncode* fr = nullptr;
				IPropertyBag2*         props = nullptr;
				do {
					if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fac)))) {
						break;
					}
					if (FAILED(fac->CreateStream(&st)) || FAILED(st->InitializeFromFilename(a_path.c_str(), GENERIC_WRITE))) {
						break;
					}
					if (FAILED(fac->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) || FAILED(enc->Initialize(st, WICBitmapEncoderNoCache))) {
						break;
					}
					if (FAILED(enc->CreateNewFrame(&fr, &props)) || FAILED(fr->Initialize(props)) || FAILED(fr->SetSize(a_w, a_h))) {
						break;
					}
					WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
					if (FAILED(fr->SetPixelFormat(&fmt)) ||
						FAILED(fr->WritePixels(a_h, a_w * 4, static_cast<UINT>(a_bgra.size()), const_cast<BYTE*>(a_bgra.data()))) || FAILED(fr->Commit()) ||
						FAILED(enc->Commit())) {
						break;
					}
					ok = true;
				} while (false);
				for (IUnknown* u : std::initializer_list<IUnknown*>{ props, fr, enc, st, fac }) {
					if (u) {
						u->Release();
					}
				}
			}
			if (SUCCEEDED(co)) {
				CoUninitialize();
			}
			return ok;
		}

		void Save(std::string a_key, std::vector<std::uint8_t> a_bgra, unsigned a_w, unsigned a_h)
		{
			std::thread([key = std::move(a_key), px = std::move(a_bgra), a_w, a_h]() {
				std::error_code ec;
				const auto      dir = Folder(kPeople);
				std::filesystem::create_directories(dir, ec);
				const auto secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
				const std::string name = fmt::format("{}.{}.png", key, secs);
				if (!WritePng(dir / name, px, a_w, a_h)) {
					spdlog::warn("Portraits: couldn't write people\\{}", name);
					return;
				}
				std::string old;
				{
					std::lock_guard lk(g_mtx);
					old = g_portraits[key];
					g_portraits[key] = name;
				}
				if (!old.empty() && old != name) {
					std::filesystem::remove(dir / old, ec);
				}
				++g_stamp;
			}).detach();
		}

		float SrgbToLinear(float a_c) { return a_c <= 0.04045f ? a_c / 12.92f : std::pow((a_c + 0.055f) / 1.055f, 2.4f); }
		float LinearToSrgb(float a_c) { return a_c <= 0.0031308f ? a_c * 12.92f : 1.055f * std::pow(a_c, 1.0f / 2.4f) - 0.055f; }

		// Phantasm's still: sRGB, premultiplied by alpha in linear light. Out: straight-alpha BGRA, cut to what's drawn
		bool CutOut(const PA::Still& a_s, std::vector<std::uint8_t>& a_out, unsigned& a_w, unsigned& a_h, bool a_person)
		{
			const unsigned w = a_s.width, h = a_s.height;
			unsigned       x0 = w, y0 = h, x1 = 0, y1 = 0;
			for (unsigned y = 0; y < h; ++y) {
				for (unsigned x = 0; x < w; ++x) {
					if (a_s.rgba[(static_cast<std::size_t>(y) * w + x) * 4 + 3] > 6) {
						x0 = (std::min)(x0, x), x1 = (std::max)(x1, x), y0 = (std::min)(y0, y), y1 = (std::max)(y1, y);
					}
				}
			}
			if (x1 < x0 || y1 < y0) {
				return false;
			}
			if (a_person) {
				// someone: the head in the middle, however their arms and skirts fall (the frame centres the picture, and
				// a hand out to one side had her standing off to the other). The head: the top tenth of them
				double         sum = 0.0, wsum = 0.0;
				const unsigned hy = y0 + (y1 - y0) / 10;
				for (unsigned y = y0; y <= hy; ++y) {
					for (unsigned x = x0; x <= x1; ++x) {
						const double al = a_s.rgba[(static_cast<std::size_t>(y) * w + x) * 4 + 3];
						sum += al * x, wsum += al;
					}
				}
				if (wsum > 0.0) {
					const int c = static_cast<int>(sum / wsum + 0.5);
					const int half = (std::max)(c - static_cast<int>(x0), static_cast<int>(x1) - c);
					x0 = static_cast<unsigned>((std::max)(0, c - half));
					x1 = static_cast<unsigned>((std::min)(static_cast<int>(w) - 1, c + half));
				}
			}
			const unsigned m = 6;
			x0 = x0 > m ? x0 - m : 0, y0 = y0 > m ? y0 - m : 0, x1 = (std::min)(w - 1, x1 + m), y1 = (std::min)(h - 1, y1 + m);
			a_w = x1 - x0 + 1, a_h = y1 - y0 + 1;
			a_out.assign(static_cast<std::size_t>(a_w) * a_h * 4, 0);
			static float dec[256];
			static bool  once = [] {
                for (int i = 0; i < 256; ++i) {
                    dec[i] = SrgbToLinear(i / 255.0f);
                }
                return true;
			}();
			(void)once;
			for (unsigned y = 0; y < a_h; ++y) {
				const std::uint8_t* in = a_s.rgba + ((static_cast<std::size_t>(y0 + y) * w) + x0) * 4;
				std::uint8_t*       out = a_out.data() + static_cast<std::size_t>(y) * a_w * 4;
				for (unsigned x = 0; x < a_w; ++x, in += 4, out += 4) {
					const std::uint8_t a = in[3];
					if (!a) {
						continue;
					}
					const float af = a / 255.0f;
					auto        un = [&](std::uint8_t c) {
                        return static_cast<std::uint8_t>(std::clamp(LinearToSrgb((std::min)(1.0f, dec[c] / af)) * 255.0f + 0.5f, 0.0f, 255.0f));
					};
					out[0] = un(in[2]), out[1] = un(in[1]), out[2] = un(in[0]), out[3] = a;
				}
			}
			return true;
		}

		struct Job
		{
			RE::FormID  id = 0;
			std::string key;
		};

		bool TryAgainLater(std::string_view a_r)
		{
			return a_r == "busy" || a_r == "timed-out" || a_r == "not-drawn" || a_r == "read-failed" || a_r == "gpu-unavailable" || a_r == "cancelled";
		}

		void OnStill(const PA::Still* a_s, void* a_user)
		{
			using namespace std::chrono;
			std::unique_ptr<Job> job(static_cast<Job*>(a_user));
			g_shooting = false;
			if (!a_s || !job) {
				return;
			}
			if (!a_s->ok) {
				const std::string_view r = a_s->reason ? a_s->reason : "";
				g_retryAt[job->id] = steady_clock::now() + (TryAgainLater(r) ? 30s : 600s);
				spdlog::info("Portraits: Phantasm drew no portrait of {:08X} ({})", job->id, r);
				return;
			}
			std::vector<std::uint8_t> px;
			unsigned                  w = 0, h = 0;
			if (!CutOut(*a_s, px, w, h, true)) {
				return;
			}
			const bool classic = a_s->size >= offsetof(PA::Still, classicPose) + sizeof(bool) && a_s->classicPose;
			if (classic) {
				g_retryAt[job->id] = steady_clock::now() + 180s;  // drawn in the bind pose: again once the game's bound them
			} else {
				g_drawn.insert(job->id);
			}
			Save(job->key, std::move(px), w, h);
		}

		void Shoot(Job* a_job, RE::FormID a_form)
		{
			std::uint32_t req = 0;
			// (the studio's light, and stood: Phantasm's Cutout draws them in their standing idle)
			const auto r = g_ph->RequestStillHinted(g_client, a_form, 640, 1280, PA::Framing::Cutout,
				"turn=14;pitch=4;lighting=studio;weapons=off;pose=standing;idle=stand", &OnStill, a_job, &req);
			if (r != PA::Result::Ok) {
				g_retryAt[a_form] = std::chrono::steady_clock::now() + std::chrono::seconds(60);
				delete a_job;
				return;
			}
			g_shooting = true;
			g_shotSince = std::chrono::steady_clock::now();
		}

		void OnEvent(const PA::Event*, void*) {}

		void Scan(const char* a_sub, std::unordered_map<std::string, std::string>& a_map)
		{
			std::error_code ec;
			const auto      dir = Folder(a_sub);
			std::unordered_map<std::string, std::pair<long long, std::string>> best;
			for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
				if (!e.is_regular_file(ec) || e.path().extension() != ".png") {
					continue;
				}
				const auto        u = e.path().filename().u8string();
				const std::string name(reinterpret_cast<const char*>(u.data()), u.size());
				std::string       key = name.substr(0, name.size() - 4);
				long long         secs = 0;
				if (const auto dot = key.rfind('.'); dot != std::string::npos) {  // <key>.<seconds>.png (a portrait)
					try {
						secs = std::stoll(key.substr(dot + 1));
						key = key.substr(0, dot);
					} catch (...) {
					}
				}
				auto& b = best[key];
				if (b.second.empty() || secs > b.first) {
					if (!b.second.empty()) {
						std::filesystem::remove(dir / b.second, ec);
					}
					b = { secs, name };
				} else {
					std::filesystem::remove(e.path(), ec);
				}
			}
			std::lock_guard lk(g_mtx);
			for (auto& [k, v] : best) {
				a_map[k] = v.second;
			}
		}
	}

	void Startup()
	{
		Scan(kPeople, g_portraits);
		auto*       mod = GetModuleHandleW(L"Phantasm.dll");
		auto*       get = mod ? reinterpret_cast<PA::RequestPluginAPIFn>(GetProcAddress(mod, "RequestPluginAPI")) : nullptr;
		const auto* api = get ? static_cast<const PA::Interface1*>(get(PA::kInterface1)) : nullptr;
		if (!api) {
			spdlog::info("Portraits: Phantasm isn't installed: silhouettes in Tenants ({} portraits kept from earlier)", g_portraits.size());
			return;
		}
		if (api->RegisterClient("hearthlord", &OnEvent, nullptr, &g_client) != PA::Result::Ok) {
			spdlog::warn("Portraits: Phantasm refused Hearthlord as a client: silhouettes");
			return;
		}
		g_ph = api;
		spdlog::info("Portraits: drawn by Phantasm {}.{}.{} ({} kept from earlier)", api->pluginVersion / 10000, api->pluginVersion / 100 % 100,
			api->pluginVersion % 100, g_portraits.size());
	}

	bool          Available() { return g_ph != nullptr; }
	std::uint32_t Stamp() { return g_stamp.load(); }

	std::string Url(RE::FormID a_actor)
	{
		auto* f = a_actor ? RE::TESForm::LookupByID(a_actor) : nullptr;
		if (!f) {
			return {};
		}
		if (g_ph) {
			g_want.insert(a_actor);
		}
		std::lock_guard lk(g_mtx);
		const auto      it = g_portraits.find(Key(f));
		return it == g_portraits.end() ? std::string() : std::string("../../") + kPeople + "/" + it->second;
	}

	void Tick()
	{
		using namespace std::chrono;
		if (!g_ph) {
			return;
		}
		const auto now = steady_clock::now();
		if (g_shooting && now - g_shotSince > 30s) {
			g_shooting = false;  // (its answer never came)
		}
		if (g_shooting) {
			return;
		}
		for (auto it = g_want.begin(); it != g_want.end();) {
			const RE::FormID id = *it;
			auto*            a = RE::TESForm::LookupByID<RE::Actor>(id);
			if (!a || a->IsDead() || g_drawn.count(id)) {
				it = g_want.erase(it);
				continue;
			}
			if (const auto r = g_retryAt.find(id); (r != g_retryAt.end() && now < r->second) || !a->Is3DLoaded()) {
				++it;  // (drawn when they're near)
				continue;
			}
			bool has = false;
			{
				std::lock_guard lk(g_mtx);
				has = g_portraits.count(Key(a)) != 0;
			}
			if (has) {
				g_drawn.insert(id);  // (one from an earlier game: kept)
				it = g_want.erase(it);
				continue;
			}
			Shoot(new Job{ id, Key(a) }, id);
			return;
		}
	}
}
