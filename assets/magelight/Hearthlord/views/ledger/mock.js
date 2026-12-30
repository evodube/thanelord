/*
 * Hearthlord - be the landlord of the holds where you're Thane, in Skyrim Special Edition.
 * Copyright (C) 2026 evodube
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License (LICENSE.txt)
 * for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
/* Hearthlord: sample rolls for looking at the page outside the game (a browser). In game the plugin's own state
   replaces it: this file does nothing when Magelight is there. */
(function () {
	if (window.__MAGELIGHT__) return;
	const R = (id, name, role, f, c, inc, o) => Object.assign({ id, name, role, f, c, ev: false, home: true, can: true, why: "", inc: c ? 0 : inc, overdue: false }, o || {});
	const H = (id, hold, kind, name, tax, set, res, o) => {
		const means = res.filter((r) => !r.ev).reduce((a, r) => a + r.inc, 0);
		return Object.assign({ id, hold, kind, name, tax, set, means, owned: false, price: Math.round(([2000, 3500, 3000][kind] + 25 * means) / 50) * 50, behind: 0, arrears: 0, paid: 0, lastPaid: -1, lastDue: 0, athome: res.filter((r) => !r.c && !r.ev).length, res }, o || {});
	};
	const houses = [
		H(0x165a6, 0, 0, "Carlotta Valentia's House", 25, true, [R(1, "Carlotta Valentia", "Merchant", true, false, 70), R(2, "Mila Valentia", "Child", true, true, 0)], { paid: 150, lastPaid: 25, lastDue: 25 }),
		H(0x165a7, 0, 0, "House of Clan Battle-Born", 120, true, [R(3, "Olfrid Battle-Born", "Citizen", false, false, 55), R(4, "Bergritte Battle-Born", "Citizen", true, false, 48), R(5, "Idolaf Battle-Born", "Citizen", false, false, 45, { home: false }), R(6, "Jon Battle-Born", "Bard", false, false, 38), R(7, "Alfhild Battle-Born", "Citizen", true, false, 36), R(8, "Lars Battle-Born", "Child", false, true, 0)], { paid: 720, lastPaid: 120, lastDue: 120 }),
		H(0x165a8, 0, 1, "Belethor's General Goods", 60, true, [R(9, "Belethor", "Merchant", false, false, 78, { overdue: true }), R(10, "Sigrid's cousin", "Citizen", true, false, 18, { ev: true, can: false, home: false, inc: 0, back: 120, inn: "The Bannered Mare" })], { arrears: 35, paid: 220, lastPaid: 60, lastDue: 60 }),
		H(0x165a9, 0, 0, "Uthgerd's House", 40, true, [R(11, "Uthgerd the Unbroken", "Warrior", true, false, 26, { can: false, why: "Following you", overdue: true })], { arrears: 70, paid: 52, lastPaid: 26, lastDue: 40, behind: 3, mood: -66 }),
		H(0x165aa, 0, 2, "Pelagia Farm", 0, false, [R(12, "Severio Pelagia", "Farmer", false, false, 17), R(13, "Hrongar's man", "Citizen", false, false, 16, { can: false, why: "Busy with The Golden Claw" })]),
		H(0x165ab, 0, 0, "Ysolda's House", 20, true, [R(14, "Ysolda", "Merchant", true, false, 64)], { paid: 100, owned: true, mood: 64, ahead: 1 }),
		H(0x165ad, 0, 1, "Arcadia's Cauldron", 0, false, [R(20, "Arcadia", "Merchant", true, false, 70), R(21, "Cassia", "Citizen", true, false, 20), R(22, "Elva Pure-Spring (D)", "Citizen", true, false, 20), R(23, "Penelope", "Citizen", true, false, 20), R(24, "Someone Else", "Citizen", false, false, 20)]),
		H(0x165ac, 0, 0, "Heimskr's House", 15, true, [R(15, "Heimskr", "Priest", false, false, 19, { jail: 1.6, can: false, why: "in jail" })], { paid: 60 }),
		H(0x170a1, 2, 0, "House of Clan Shatter-Shield", 80, true, [R(16, "Torbjorn Shatter-Shield", "Merchant", false, false, 96), R(17, "Tova Shatter-Shield", "Citizen", true, false, 52)]),
	];
	// (the areas the game gives: the main town, the outskirts, the other towns)
	const AREA = { "Pelagia Farm": ["Whiterun outskirts", 0, 2], "Uthgerd's House": ["Riverwood", 0x13163, 3] };
	houses.forEach((h) => { const shop = h.kind === 1 || h.kind === 3, town = h.hold === 0 ? "Whiterun" : "Windhelm";
		const a = AREA[h.name] || [town + (shop ? ": Shops" : ": Homes"), (shop ? 1 : 2) * 4294967296 + (h.hold === 0 ? 0x1700b : 0x138cd), shop ? 0 : 1];
		h.area = a[0]; h.areaKey = a[1]; h.areaOrder = a[2]; });
	const holds = [["Whiterun Hold", "Balgruuf the Greater", true], ["Haafingar", "Elisif the Fair", false], ["Eastmarch", "Ulfric Stormcloak", true], ["The Rift", "Laila Law-Giver", false], ["The Reach", "Igmund", false], ["Falkreath Hold", "Siddgeir", false], ["Hjaalmarch", "Idgrod Ravencrone", false], ["The Pale", "Skald the Elder", false], ["Winterhold", "Korir", false]]
		.map((h, i) => {
			const hs = houses.filter((x) => x.hold === i);
			return { i, key: "", title: h[0], jarl: h[1], thane: h[2], stand: i === 0 ? { jarl: 64, share: 65, shareOwned: 15, warned: false, revoked: false, towns: [{ name: "Whiterun", o: 32 }, { name: "Riverwood", o: -18 }] } : i === 2 ? { jarl: -84, share: 100, shareOwned: 100, warned: true, revoked: true, towns: [{ name: "Windhelm", o: -70 }] } : { jarl: 0, share: 75, shareOwned: 25, towns: [] }, n: hs.length, weekly: hs.reduce((a, x) => a + (x.athome > 0 ? x.tax : 0), 0), behind: hs.filter((x) => x.arrears > 0).length, out: hs.reduce((a, x) => a + x.res.filter((r) => r.ev).length, 0) };
		});
	const S = {
		ready: true, gold: 2215, now: 210.4, nextIn: 2.6, collected: 1302, homeless: 1, slotsFree: 63,
		cfg: { key: 64, keyName: "F6", taxDay: 6, days: ["Sundas", "Morndas", "Tirdas", "Middas", "Turdas", "Fredas", "Loredas"], backPay: 4, jarlShare: 75, ownedShare: 25, jailWeeks: 4, jailDays: 3, finePct: 50, innBeds: 4, standing: true, maxTax: 300, defaultTax: 0, msg: true, inKind: true, manualScenes: true, ostim: true, testing: true, uiScale: 90, fontScale: 80, testThane: false, binding: false },
		holds, houses,
		others: [{ id: 950, name: "Uthgerd the Unbroken", hold: 0, f: true, now: "Breezehome, Whiterun", was: "Moved into Uthgerd's House by you" }],
		account: [[1, "House of Clan Battle-Born", 0, 30, 0, false, 90], [1, "Heimskr's House", 0, 0, 60, false, 0, 2], [1, "Uthgerd's House", 0, 26, 0, false, 79, 1], [1, "Carlotta Valentia's House", 0, 25, 0], [1, "Belethor's General Goods", 0, 60, 0], [1, "Uthgerd's House", 0, 26, 14], [3, "Ysolda's House", 0, 0, 0, true], [8, "House of Clan Battle-Born", 0, 120, 0], [8, "Belethor's General Goods", 0, 39, 21], [8, "Uthgerd's House", 0, 26, 14]]
			.map(([ago, house, hold, paid, short, kind, jarl, note]) => ({ ago, house, hold, paid, short, kind: !!kind, jarl: jarl || 0, note: note || 0 })),
	};
	window.tlMockState = () => JSON.parse(JSON.stringify(S));
	window.tlMock = (ch, o) => console.log("[" + ch + "]", JSON.stringify(o));
	if (/house/.test(location.hash)) setTimeout(() => window.tlFocus({ house: 0x165a8 }), 50);
	if (/settings/.test(location.hash)) setTimeout(() => document.querySelector('[data-v="settings"]').click(), 50);
	if (/account/.test(location.hash)) setTimeout(() => document.querySelector('[data-v="account"]').click(), 50);
})();
