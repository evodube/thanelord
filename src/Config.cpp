// Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
// Copyright (C) 2026 evodube. GPL-3.0 (LICENSE.txt).
#include "Config.h"
#include "Lang.h"

namespace Config
{
	namespace
	{
		Settings    g_s;
		std::mutex  g_mtx;
		const char* kPath = "Data\\SKSE\\Plugins\\Hearthlord.ini";

		int ReadInt(const char* a_sec, const char* a_key, int a_def) { return ::GetPrivateProfileIntA(a_sec, a_key, a_def, kPath); }
		std::string ReadStr(const char* a_sec, const char* a_key)
		{
			char buf[128]{};
			::GetPrivateProfileStringA(a_sec, a_key, "", buf, sizeof(buf), kPath);
			return buf;
		}
		void Write(const char* a_sec, const char* a_key, const std::string& a_val) { ::WritePrivateProfileStringA(a_sec, a_key, a_val.c_str(), kPath); }

		// DirectInput scan codes, as a keyboard has them
		const std::map<int, const char*>& KeyTable()
		{
			static const std::map<int, const char*> s_names = { { 0x01, "Esc" }, { 0x02, "1" }, { 0x03, "2" }, { 0x04, "3" }, { 0x05, "4" },
				{ 0x06, "5" }, { 0x07, "6" }, { 0x08, "7" }, { 0x09, "8" }, { 0x0A, "9" }, { 0x0B, "0" }, { 0x0C, "-" }, { 0x0D, "=" },
				{ 0x0E, "Backspace" }, { 0x0F, "Tab" }, { 0x10, "Q" }, { 0x11, "W" }, { 0x12, "E" }, { 0x13, "R" }, { 0x14, "T" }, { 0x15, "Y" },
				{ 0x16, "U" }, { 0x17, "I" }, { 0x18, "O" }, { 0x19, "P" }, { 0x1A, "[" }, { 0x1B, "]" }, { 0x1C, "Enter" }, { 0x1D, "Left Ctrl" },
				{ 0x1E, "A" }, { 0x1F, "S" }, { 0x20, "D" }, { 0x21, "F" }, { 0x22, "G" }, { 0x23, "H" }, { 0x24, "J" }, { 0x25, "K" }, { 0x26, "L" },
				{ 0x27, ";" }, { 0x28, "'" }, { 0x29, "`" }, { 0x2A, "Left Shift" }, { 0x2B, "\\" }, { 0x2C, "Z" }, { 0x2D, "X" }, { 0x2E, "C" },
				{ 0x2F, "V" }, { 0x30, "B" }, { 0x31, "N" }, { 0x32, "M" }, { 0x33, "," }, { 0x34, "." }, { 0x35, "/" }, { 0x36, "Right Shift" },
				{ 0x37, "Num *" }, { 0x38, "Left Alt" }, { 0x39, "Space" }, { 0x3A, "Caps Lock" }, { 0x3B, "F1" }, { 0x3C, "F2" }, { 0x3D, "F3" },
				{ 0x3E, "F4" }, { 0x3F, "F5" }, { 0x40, "F6" }, { 0x41, "F7" }, { 0x42, "F8" }, { 0x43, "F9" }, { 0x44, "F10" }, { 0x45, "Num Lock" },
				{ 0x46, "Scroll Lock" }, { 0x47, "Num 7" }, { 0x48, "Num 8" }, { 0x49, "Num 9" }, { 0x4A, "Num -" }, { 0x4B, "Num 4" }, { 0x4C, "Num 5" },
				{ 0x4D, "Num 6" }, { 0x4E, "Num +" }, { 0x4F, "Num 1" }, { 0x50, "Num 2" }, { 0x51, "Num 3" }, { 0x52, "Num 0" }, { 0x53, "Num ." },
				{ 0x57, "F11" }, { 0x58, "F12" }, { 0x9C, "Num Enter" }, { 0x9D, "Right Ctrl" }, { 0xB5, "Num /" }, { 0xB8, "Right Alt" },
				{ 0xC7, "Home" }, { 0xC8, "Up" }, { 0xC9, "Page Up" }, { 0xCB, "Left" }, { 0xCD, "Right" }, { 0xCF, "End" }, { 0xD0, "Down" },
				{ 0xD1, "Page Down" }, { 0xD2, "Insert" }, { 0xD3, "Delete" } };
			return s_names;
		}

		bool g_wasDown[256]{};
	}

	void Load()
	{
		std::lock_guard lk(g_mtx);
		const Settings  d;
		g_s.language = ReadStr("General", "Language");
		if (g_s.language == "auto") {
			g_s.language.clear();
		}
		g_s.key = std::clamp(ReadInt("General", "Key", d.key), 0, 0xFF);
		g_s.taxDay = std::clamp(ReadInt("Taxes", "TaxDay", d.taxDay), 0, 6);
		g_s.backPayWeeks = std::clamp(ReadInt("Taxes", "BackPayWeeks", d.backPayWeeks), 1, 52);
		g_s.maxTax = std::clamp(ReadInt("Taxes", "MaxTax", d.maxTax), 10, 5000);
		g_s.defaultTax = std::clamp(ReadInt("Taxes", "DefaultTax", d.defaultTax), 0, g_s.maxTax);
		g_s.inKind = ReadInt("Taxes", "InKind", d.inKind ? 1 : 0) != 0;
		g_s.manualScenes = ReadInt("Taxes", "ManualScenes", d.manualScenes ? 1 : 0) != 0;
		g_s.sceneMod = std::clamp(ReadInt("Taxes", "SceneMod", d.sceneMod), 0, 1);
		g_s.jarlShare = std::clamp(ReadInt("Taxes", "JarlShare", d.jarlShare), 0, 100);
		g_s.ownedJarlShare = std::clamp(ReadInt("Taxes", "OwnedJarlShare", d.ownedJarlShare), 0, 100);
		g_s.buyPrice = std::clamp(ReadInt("Taxes", "BuyPrice", d.buyPrice), 10, 1000);
		g_s.jailWeeks = std::clamp(ReadInt("Debts", "JailWeeks", d.jailWeeks), 0, 52);
		g_s.jailDays = std::clamp(ReadInt("Debts", "JailDays", d.jailDays), 1, 30);
		g_s.finePercent = std::clamp(ReadInt("Debts", "FinePercent", d.finePercent), 0, 500);
		g_s.collectorSqueeze = std::clamp(ReadInt("Debts", "CollectorSqueeze", d.collectorSqueeze), 0, 200);
		g_s.collectorCut = std::clamp(ReadInt("Debts", "CollectorCut", d.collectorCut), 0, 100);
		g_s.innBeds = std::clamp(ReadInt("Taxes", "InnBeds", d.innBeds), 0, 20);
		g_s.standing = ReadInt("Standing", "On", d.standing ? 1 : 0) != 0;
		g_s.uiScale = std::clamp(ReadInt("Interface", "UiScale", d.uiScale), 70, 130);
		g_s.fontScale = std::clamp(ReadInt("Interface", "FontScale", d.fontScale), 60, 150);
		g_s.msgCollected = ReadInt("Messages", "Collected", d.msgCollected ? 1 : 0) != 0;
		spdlog::info("Settings: key {}, taxes collected each {} (up to {} weeks of back pay), at most {} gold a week a house, {} until set",
			KeyName(g_s.key), kDays[g_s.taxDay], g_s.backPayWeeks, g_s.maxTax, g_s.defaultTax);
	}

	void Save()
	{
		std::lock_guard lk(g_mtx);
		Write("General", "Language", g_s.language);
		Write("General", "Key", std::to_string(g_s.key));
		Write("Taxes", "TaxDay", std::to_string(g_s.taxDay));
		Write("Taxes", "BackPayWeeks", std::to_string(g_s.backPayWeeks));
		Write("Taxes", "MaxTax", std::to_string(g_s.maxTax));
		Write("Taxes", "DefaultTax", std::to_string(g_s.defaultTax));
		Write("Taxes", "InKind", g_s.inKind ? "1" : "0");
		Write("Taxes", "ManualScenes", g_s.manualScenes ? "1" : "0");
		Write("Taxes", "SceneMod", std::to_string(g_s.sceneMod));
		Write("Taxes", "JarlShare", std::to_string(g_s.jarlShare));
		Write("Taxes", "OwnedJarlShare", std::to_string(g_s.ownedJarlShare));
		Write("Taxes", "BuyPrice", std::to_string(g_s.buyPrice));
		Write("Debts", "JailWeeks", std::to_string(g_s.jailWeeks));
		Write("Debts", "JailDays", std::to_string(g_s.jailDays));
		Write("Debts", "FinePercent", std::to_string(g_s.finePercent));
		Write("Debts", "CollectorSqueeze", std::to_string(g_s.collectorSqueeze));
		Write("Debts", "CollectorCut", std::to_string(g_s.collectorCut));
		Write("Taxes", "InnBeds", std::to_string(g_s.innBeds));
		Write("Standing", "On", g_s.standing ? "1" : "0");
		Write("Interface", "UiScale", std::to_string(g_s.uiScale));
		Write("Interface", "FontScale", std::to_string(g_s.fontScale));
		Write("Messages", "Collected", g_s.msgCollected ? "1" : "0");
	}

	const Settings& Get() { return g_s; }
	Settings&       Edit() { return g_s; }

	const char* KeyName(int a_scan)
	{
		if (a_scan <= 0) {
			return Lang::T("key.unbound").c_str();
		}
		const auto& t = KeyTable();
		const auto  it = t.find(a_scan);
		return it != t.end() ? it->second : "?";
	}

	void ResetKeyPoll()
	{
		for (int vk = 0; vk < 256; ++vk) {
			g_wasDown[vk] = (::GetAsyncKeyState(vk) & 0x8000) != 0;
		}
	}

	int PollKeyPress()
	{
		int found = -1;
		for (int vk = 0x08; vk < 0xFF; ++vk) {
			if (vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON || vk == VK_XBUTTON1 || vk == VK_XBUTTON2 || vk == VK_SHIFT ||
				vk == VK_CONTROL || vk == VK_MENU) {
				continue;  // the mouse, and the either-side modifiers (their left / right keys are read instead)
			}
			const bool down = (::GetAsyncKeyState(vk) & 0x8000) != 0;
			const bool pressed = down && !g_wasDown[vk];
			g_wasDown[vk] = down;
			if (!pressed || found >= 0) {
				continue;
			}
			// the key's scan code, as DirectInput numbers it (extended keys have 0x80 added)
			const UINT sc = ::MapVirtualKeyA(static_cast<UINT>(vk), MAPVK_VK_TO_VSC_EX);
			if (!sc) {
				continue;
			}
			int code = static_cast<int>(sc & 0xFF);
			if ((sc & 0xFF00) == 0xE000) {
				code |= 0x80;
			}
			// the arrows, Insert, Delete, Home, End, Page Up and Down share scan codes with the number pad
			switch (vk) {
			case VK_UP: code = 0xC8; break;
			case VK_DOWN: code = 0xD0; break;
			case VK_LEFT: code = 0xCB; break;
			case VK_RIGHT: code = 0xCD; break;
			case VK_INSERT: code = 0xD2; break;
			case VK_DELETE: code = 0xD3; break;
			case VK_HOME: code = 0xC7; break;
			case VK_END: code = 0xCF; break;
			case VK_PRIOR: code = 0xC9; break;
			case VK_NEXT: code = 0xD1; break;
			case VK_DIVIDE: code = 0xB5; break;
			case VK_RCONTROL: code = 0x9D; break;
			case VK_RMENU: code = 0xB8; break;
			default: break;
			}
			found = code;
		}
		return found;
	}
}
