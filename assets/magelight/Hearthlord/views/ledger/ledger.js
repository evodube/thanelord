/* Hearthlord - Tenants (Magelight UI page). GPL-3.0, see LICENSE.txt.
   Hearthlord.dll calls window.tlState(json) with the holds, their houses and who lives in them (src/WebUi.cpp),
   window.tlLang(json) with the player's language's lines, window.tlOpen('1'/'0') as the rolls open and close,
   window.tlFocus(json) with the house (or hold) to open at, and window.tlToast(json) for a word from the game. The page
   answers with magelight.send('act', {k, ...}) for what the game does, and magelight.send('ui', {...}) for itself.

   Its English is the EN table below (keys ui.*). A translation file (Translations\<language>.txt) can carry ui.* lines
   too: they come in with tlLang and are used over these. */
(function () {
	"use strict";

	// ------------------------------------------------------------ host
	const ML = window.magelight || null;
	const IN_GAME = !!window.__MAGELIGHT__;
	const MOCK_TENANTS = [{ id: 901, name: "Sigrid's cousin", kind: 0, from: "Belethor's General Goods", fromCell: 0x165a8 }, { id: 902, name: "Brenuin", kind: 1, from: "Whiterun" }, { id: 903, name: "Lucia", c: true, f: true, kind: 1, from: "Whiterun" }, { id: 905, name: "Mikael", kind: 2, from: "The Bannered Mare" }, { id: 907, name: "Runa Fair-Shield", c: true, f: true, kind: 4, from: "Honorhall Orphanage", fromCell: 0 }, { id: 908, name: "Sofie", c: true, f: true, kind: 4, from: "Windhelm" }, { id: 906, name: "Serana", f: true, kind: 3, from: "Whiterun" }];
	const EN = {
		"ui.brand": "Hearthlord", "ui.brand.sub": "Landlord of your holds",
		"ui.purse": "gold on you",
		"ui.yourHolds": "Your holds", "ui.otherHolds": "Not yet yours",
		"ui.houses": "{count} houses", "ui.houses1": "1 house", "ui.perWeek": "a week", "ui.andMore": "+{count} more", "ui.goldWeek": "gold a week", "ui.aWeek": "{gold} a week",
		"ui.account": "Account", "ui.settings": "Settings",
		"ui.keys.close": "close", "ui.keys.back": "back",
		"ui.taxDay": "Tax day", "ui.taxDay.in": "{day}, {when}",
		"ui.when.hour": "within the hour", "ui.when.hours": "in {hours} hours", "ui.when.tomorrow": "tomorrow", "ui.when.days": "in {days} days",
		"ui.jarl": "Jarl {name}", "ui.thaneHere": "You are Thane here", "ui.notThane": "Become Thane of this hold to see its tenants",
		"ui.leaf.houses": "Houses", "ui.leaf.standing": "Standing", "ui.leaf.people": "Homeless", "ui.leaf.others": "Other homes", "ui.others.s": "People of {hold} you've handed over to another mod's home (a follower framework's set home, a spouse mod). Hearthlord stays out of it: no household counts them, and Hearthlord's evenings and nights don't pull them anywhere. Take them back any time.", "ui.others.none": "No one in {hold} is handed over. Hand over someone you've moved or kicked out from their card, once another mod gives them a home.", "ui.others.now": "Now in {place}", "ui.others.nowhere": "Where they are now is unknown", "ui.others.take": "Take back", "ui.handOver": "Hand over", "ui.handOver.s": "Another mod gives them a home: Hearthlord stays out of it", "ui.people.s": "Those of {hold} with no house of their own: kicked out, living on the streets or at the inn, and its orphans. Give them a house and they pay its taxes.", "ui.people.none": "Everyone in {hold} has a roof.", "ui.people.give": "Give a house", "ui.people.title": "A house for {name}", "ui.people.pick": "They'll live in the house you pick from now on, and pay its taxes.", "ui.people.empty": "Empty", "ui.leaf.account": "Account",
		"ui.tile.weekly": "Taxes a week", "ui.tile.weekly.s": "from the houses with people at home",
		"ui.tile.houses": "Households", "ui.tile.houses.s": "{taxed} taxed",
		"ui.tile.behind": "Behind", "ui.tile.behind.s": "owe {gold} gold in all",
		"ui.tile.out": "Kicked out", "ui.tile.out.s": "living on the streets",
		"ui.every": "Tax every house", "ui.every.s": "The same weekly tax on every house in {hold}. You can still change each one after.",
		"ui.every.go": "Set every house",
		"ui.kind.0": "House", "ui.kind.1": "Shop", "ui.kind.2": "Farm", "ui.kind.3": "Inn",
		"ui.chip.untaxed": "Untaxed", "ui.chip.paying": "Paying", "ui.chip.cantPay": "Can't pay it all",
		"ui.chip.empty": "No one at home", "ui.chip.out": "{count} kicked out", "ui.chip.default": "Default tax",
		"ui.lives": "{count} living there", "ui.livesOne": "1 living there",
		"ui.back": "Back to {hold}",
		"ui.tax": "Weekly tax", "ui.tax.unit": "gold a week", "ui.tax.default": "The default tax: set one to make it this house's own.",
		"ui.means": "What they can pay", "ui.means.s": "{gold} gold a week, all told: {word}",
		"ui.means.poor": "poor", "ui.means.modest": "modest", "ui.means.comfortable": "comfortable", "ui.means.wealthy": "wealthy",
		"ui.verdict.free": "Untaxed: they pay you nothing.", "ui.verdict.ok": "They can pay that, with {gold} to spare.",
		"ui.verdict.over": "More than they have: {gold} short each week, written down as owed.",
		"ui.verdict.nobody": "No grown-up lives there now: nothing is collected.",
		"ui.owed": "Owed", "ui.owed.none": "Nothing owed", "ui.owed.s": "Paid off from whatever they have left over in later weeks.",
		"ui.forgive": "Forgive the debt", "ui.forgive.hold": "Hold to forgive",
		"ui.paid": "Paid you so far", "ui.last": "Last tax day: {paid} of {due}",
		"ui.residents": "Who lives here", "ui.inc": "{gold} a week", "ui.atHome": "At home", "ui.away": "Out and about", "ui.onStreet": "On the streets",
		"ui.evict": "Kick out", "ui.evict.hold": "Hold to kick them out", "ui.letBack": "Let back in",
		"ui.evictAll": "Kick out the household", "ui.evictAll.hold": "Hold to kick them all out",
		"ui.evict.s": "Kicked out, they live on the streets of their town, homeless, until you let them back in.",
		"ui.slots": "{count} more can be kicked out",
		"ui.account.title": "The account", "ui.account.aside": "every tax day's take",
		"ui.account.empty": "No tax day yet. Set a tax on a house and its first payment comes on the next tax day.",
		"ui.today": "Today", "ui.yesterday": "Yesterday", "ui.daysAgo": "{days} days ago",
		"ui.collected": "Collected in all", "ui.short": "short {gold}", "ui.own": "Ownership", "ui.own.yours": "Yours", "ui.own.yours.s": "You own this house: the Jarl keeps {jarl}% of its taxes; you get {you}%.", "ui.own.jarl": "The Jarl's", "ui.own.jarl.s": "Until you buy it, the Jarl keeps {jarl}% of its taxes; you get {you}%. Bought, you get {owned}%.", "ui.own.buy": "Buy for {gold} gold", "ui.own.buy.hold": "Hold to buy", "ui.own.poor": "You have {gold} gold.", "ui.chip.owned": "Yours", "ui.youGet": "you get {gold}", "ui.jail": "In jail", "ui.jail.left": "{n} days left", "ui.jail.today": "out today", "ui.letOut": "Let out", "ui.behind": "{n} of {max} tax days behind: then jail (or a fine)", "ui.behind.next": "{n} tax days behind: jail on the next tax day if it isn't paid", "ui.acct.fine": "Fine", "ui.acct.jailed": "Jailed", "ui.acct.jarl": "Jarl {gold}", "ui.set.jarlShare": "The Jarl's share", "ui.set.jarlShare.s": "Of a house's taxes, the Jarl keeps this much until you buy the house.", "ui.set.ownedShare": "The Jarl's share, owned", "ui.set.ownedShare.s": "Of the taxes of a house you've bought, the Jarl keeps only this much.", "ui.set.jailWeeks": "Jail after", "ui.set.jailWeeks.s": "Tax days behind before the grown-ups go to the hold's jail, the debt served. On a quest or following you: a fine instead.", "ui.set.off": "Never", "ui.set.jailDays": "Days in jail", "ui.set.jailDays.s": "Then home again, the debt served.", "ui.set.days": "{count} days", "ui.set.finePct": "Fine", "ui.set.finePct.s": "For those who can't be jailed: what they owe, and this much of it on top.", "ui.carl": "Debt collector", "ui.carl.none": "{hold} has no housecarl to collect for you.", "ui.carl.dead": "{name}, your housecarl here, is dead.", "ui.carl.s": "On tax days {name} goes round the households still in debt from an earlier tax day: each gives up {pct}% of a week's means more toward that debt. A debt run up that day stays owed till the next. {name} keeps {cut}% of it.", "ui.carl.following": "{name} is following you: no rounds while that lasts.", "ui.carl.on": "Collecting", "ui.carl.off": "Not collecting", "ui.carl.assign": "Send on rounds", "ui.carl.dismiss": "Call off", "ui.tenant.find": "Find a tenant", "ui.tenant.title": "A tenant for {house}", "ui.tenant.s": "They'll live here from now on and pay its taxes: their days as before, their evenings and nights here, a bed of their own.", "ui.tenant.out": "Kicked out", "ui.tenant.homeless": "No house of their own", "ui.tenant.inn": "Living at the inn", "ui.tenant.follower": "Followers here", "ui.tenant.orphan": "Orphans", "ui.orphan": "Orphan", "ui.tenant.none": "No one in {hold} needs a house.", "ui.tenant.reading": "Asking around...", "ui.tenant.fromHouse": "Once of {house}", "ui.childRole": "Child", "ui.set.innBeds": "Nights at the inn", "ui.set.innBeds.s": "Those kicked out spend their evenings and nights at their town's inn, this many an inn at most; the rest stay on the street.", "ui.set.innBeds.v": "{count} an inn", "ui.atInn": "Nights at {inn}", "ui.find": "Find a house or a name", "ui.filter.all": "All", "ui.filter.owed": "Overdue", "ui.filter.owned": "Yours", "ui.filter.empty": "Empty", "ui.filter.out": "Kicked out", "ui.filter.jail": "In jail", "ui.filter.untaxed": "Untaxed", "ui.filter.none": "No house matches.", "ui.area.all": "All areas", "ui.area.houses": "{count} houses", "ui.area.house": "1 house", "ui.area.owed": "{gold} owed", "ui.area.out": "{count} kicked out", "ui.stand": "Standing", "ui.stand.jarl": "The Jarl", "ui.stand.towns": "The townsfolk", "ui.band.5": "Honoured", "ui.band.4": "Favoured", "ui.band.3": "Neutral", "ui.band.2": "Disliked", "ui.band.1": "Despised", "ui.stand.share": "The Jarl keeps {share}% of the taxes ({owned}% of houses you own).", "ui.stand.better": "He favours you: he keeps less than usual.", "ui.stand.worse": "He keeps more than usual.", "ui.stand.gift": "He sends gold every four tax days.", "ui.stand.warned": "His steward has warned you. Below -80 he takes back your right to tax the hold.", "ui.stand.revoked": "Your right to tax {hold} is taken back: its taxes go to the Jarl, and you can't kick anyone out, buy houses or raise taxes here until his opinion is -40 or better again. Forgiving debts and letting people back in mends it.", "ui.stand.s": "Fair taxes, forgiving debts and letting people back in raise it; kicking people out (children above all), jail and heavy taxes lower it. The towns' opinion reaches the Jarl every tax day.", "ui.mood": "The household", "ui.mood.5": "Content", "ui.mood.4": "Pleased", "ui.mood.3": "Steady", "ui.mood.2": "Grumbling", "ui.mood.1": "Resentful", "ui.mood.s": "Content households now and then pay a week ahead or send a gift. A tax they can easily pay, forgiving debts and letting people back in please them; kicking people out, jail and a tax they can't pay don't.", "ui.chip.ahead": "Paid ahead", "ui.acct.ahead": "Ahead", "ui.acct.gift": "Gift", "ui.set.standing": "Rewards and consequences", "ui.set.standing.s": "How you treat a hold's people moves the Jarl's standing, the towns' opinion and each household's mood.", "ui.help": "Help", "ui.help.title": "How Hearthlord works", "ui.help.sub": "Everything Tenants does, in short", "ui.uninstall": "Remove Hearthlord", "ui.uninstall.s": "Before removing Hearthlord from a save: everyone goes home (from jail, the streets and other houses), whoever follows you lets go, and beds, doors and house names are given back. Hearthlord then stays idle so you can save, quit and remove it.", "ui.uninstall.go": "Prepare to uninstall", "ui.uninstall.hold": "Hold to put everything back", "ui.uninstalled": "Hearthlord is ready to be removed: everything is put back and it's idle. Save, quit, and remove it from your load order.", "ui.resume": "Keep Hearthlord", "ui.move": "Move", "ui.move.title": "Move {name}", "ui.move.s": "They'll live in the house you pick from now on, and pay its taxes.", "ui.move.cancel": "Cancel", "ui.move.none": "No other house in this hold.", "ui.from": "From {house}", "ui.sendHome": "Send home", "ui.rename": "Rename", "ui.rename.save": "Save", "ui.rename.reset": "Its own name", "ui.rename.was": "Once {name}", "ui.acct.byHouse": "By house", "ui.acct.days": "over {count} tax days", "ui.acct.favTimes": "{count}× in sexual favors",
		"ui.set.key": "The key", "ui.set.key.s": "Press it anywhere: Tenants open as you left them.",
		"ui.set.hub": "In Hearthhub's launcher: this key is off, open Tenants from Hearthhub.",
		"ui.set.uiScale": "Size", "ui.set.uiScale.s": "How big everything in Tenants is drawn (it still fills the screen).",
		"ui.set.fontScale": "Text size", "ui.set.fontScale.s": "Every word and figure in Tenants.", "ui.set.scrollSpeed": "Scroll speed", "ui.set.scrollSpeed.s": "How far the mouse wheel scrolls Tenants with each turn.",
		"ui.set.bind": "Bind", "ui.set.unbind": "Unbind", "ui.set.press": "Press a key (Esc: never mind)", "ui.set.unbound": "Unbound",
		"ui.set.taxDay": "Tax day", "ui.set.taxDay.s": "Taxes are collected from 8 in the morning.",
		"ui.set.backPay": "Back pay", "ui.set.backPay.s": "Tax days slept or travelled through are collected at once, up to this many.",
		"ui.set.weeks": "{count} weeks",
		"ui.set.maxTax": "Most tax a house", "ui.set.maxTax.s": "How far the tax slider goes.",
		"ui.set.defaultTax": "Default tax", "ui.set.defaultTax.s": "What a house pays until you set its own tax (0: nothing).",
		"ui.set.msg": "Tax day message", "ui.set.msg.s": "\"Taxes from Whiterun: 140 gold (2 households behind).\"",
		"ui.set.gold": "{gold} gold", "ui.gold": "gold",
		"ui.test": "Testing", "ui.test.s": "Only in builds made for testing.",
		"ui.test.thane": "Make me Thane of every hold", "ui.test.untake": "Take back the test titles", "ui.test.collect": "Tax day now",
		"ui.loading": "Reading the tenants...", "ui.noThane": "You aren't Thane of any hold yet. Once a Jarl names you Thane, the houses of that hold are yours to tax.",
		"ui.keyBound": "Key: {key}",
		"ui.noEsp": "Hearthlord.esp isn't enabled in your load order: taxes work, but kicking out and the dialogue lines are off. Tick it in your mod manager's plugin list.",
		"ui.home": "Home again for {gold} gold, or sexual favors: talk to them", "ui.home.gold": "Home again for {gold} gold: talk to them", "ui.home.favors": "Home again for sexual favors: talk to them", "ui.home.rolls": "Let them back in from here",
		"ui.overdue": "Overdue", "ui.overdue.s": "Talk to them in person: \"You can pay your taxes in other ways.\"",
		"ui.chip.inKind": "Paid in favors", "ui.prepaid": "The next tax day is already paid in sexual favors.", "ui.acct.inKind": "sexual favors",
		"ui.set.inKind": "Sexual favors", "ui.set.inKind.s": "Overdue tenants can be told in person \"You can pay your taxes in other ways.\": they follow you to a spot, and an OStim scene there settles what they owe.",
		"ui.set.favors": "With", "ui.set.favors.s": "Who offers sexual favors: women, men or both.", "ui.set.favors.0": "Both", "ui.set.favors.1": "Women", "ui.set.favors.2": "Men", "ui.set.scene": "Scenes with", "ui.set.scene.s": "Which framework the scenes go through. OStim is the default; SexLab when OStim isn't installed, or if you pick it.", "ui.set.manual": "Pick the scenes yourself", "ui.set.manual.s": "OStim's auto mode off for these scenes: you choose each one.",
	};
	let LANG = {};
	const t = (k) => LANG[k] || EN[k] || k;
	const tf = (k, o) => t(k).replace(/\{(\w+)\}/g, (m, x) => (o && o[x] !== undefined ? o[x] : m));
	function send(ch, obj) {
		const txt = JSON.stringify(obj || {});
		if (ML) ML.send(ch, txt); else if (window.tlMock) window.tlMock(ch, obj);
	}
	const act = (k, o) => send("act", Object.assign({ k }, o || {}));
	const sound = (n) => { if (ML && ML.sound) ML.sound(n); };
	function escCapture(on) { if (ML) ML.send("__escapecapture", on ? "1" : "0"); }

	// ------------------------------------------------------------ state
	let S = null;
	const U = { where: null, house: null, leaf: "houses", open: !IN_GAME, pressing: false };
	U.closed = {}; U.areas = {};  // (a hold's areas folded shut, and the area chosen on each hold's page)
	try { const k = localStorage.getItem("hearthlord.ui"); if (k) { const o = JSON.parse(k); U.where = o.where; U.leaf = o.leaf || "houses"; U.closed = o.closed || {}; U.areas = o.areas || {}; } } catch (e) {}
	function remember() { try { localStorage.setItem("hearthlord.ui", JSON.stringify({ where: U.where, leaf: U.leaf, closed: U.closed, areas: U.areas })); } catch (e) {} }

	// ------------------------------------------------------------ helpers
	const esc = (s) => String(s == null ? "" : s).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
	const $ = (id) => document.getElementById(id);
	const num = (n) => Math.round(n || 0).toLocaleString("en-US");
	const hold = (i) => S && S.holds.find((h) => h.i === i);
	const houseOf = (id) => S && S.houses.find((h) => h.id === id);
	const housesIn = (i) => S ? S.houses.filter((h) => h.hold === i) : [];
	const meansWord = (m) => t(m < 40 ? "ui.means.poor" : m < 90 ? "ui.means.modest" : m < 180 ? "ui.means.comfortable" : "ui.means.wealthy");
	function when(days) {
		const h = Math.ceil(days * 24);
		if (h <= 1) return t("ui.when.hour");
		if (h < 24) return tf("ui.when.hours", { hours: h });
		const d = Math.round(days);
		return d === 1 ? t("ui.when.tomorrow") : tf("ui.when.days", { days: d });
	}
	const ago = (d) => d <= 0 ? t("ui.today") : d === 1 ? t("ui.yesterday") : tf("ui.daysAgo", { days: d });

	// ------------------------------------------------------------ drawings
	const ICON = {
		house: '<path d="M3 11l9-7 9 7M5 9.5V20h14V9.5M10 20v-5h4v5"/>',
		shop: '<path d="M4 10l1.5-5h13L20 10M4 10v10h16V10M4 10h16M9 20v-5h6v5"/>',
		farm: '<path d="M3 20h18M5 20v-8l5-4 5 4v8M15 12h5v8M7 20v-4h6v4M17 9l2-2"/>',
		coin: '<circle cx="12" cy="12" r="8"/><path d="M12 7v10M9 9.5h4.5a1.5 1.5 0 0 1 0 3h-3a1.5 1.5 0 0 0 0 3H15"/>',
		people: '<circle cx="9" cy="8" r="3"/><path d="M3 20c.6-3.4 3-5.5 6-5.5s5.4 2.1 6 5.5M16 5a3 3 0 0 1 0 6M18 14.5c1.6.6 2.8 2.6 3 5.5"/>',
		warn: '<path d="M12 3l10 18H2zM12 10v5M12 18h.01"/>', check: '<path d="M4 12l5 5L20 6"/>',
		book: '<path d="M4 4h7a3 3 0 0 1 3 3v13a2 2 0 0 0-2-2H4zM20 4h-6M20 4v14h-6"/>',
		settings: '<circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1"/>',
		lock: '<rect x="5" y="11" width="14" height="9" rx="2"/><path d="M8 11V8a4 4 0 0 1 8 0v3"/>',
		street: '<path d="M4 21l4-18M20 21L16 3M12 5v2M12 11v2M12 17v2"/>',
		back: '<path d="M15 5l-7 7 7 7"/>', door: '<path d="M6 21V4h12v17M3 21h18M14 13h.01"/>',
		inn: '<path d="M4 20V9l8-5 8 5v11M4 20h16M9 20v-5h6v5M8 11h8M15 6.5V4h2v3.8"/>',
		crown: '<path d="M4 18h16M5 18l-1-9 5 4 3-7 3 7 5-4-1 9"/>',
	};
	const ico = (n) => '<svg viewBox="0 0 24 24">' + (ICON[n] || "") + "</svg>";
	const KIND = ["house", "shop", "farm", "inn"];
	// a key, as the page names it (KeyboardEvent.code) -> as the game does (its DirectInput scan code)
	const DIK = (() => {
		const m = { Backquote: 0x29, Minus: 0x0c, Equal: 0x0d, Backspace: 0x0e, Tab: 0x0f, BracketLeft: 0x1a, BracketRight: 0x1b, Enter: 0x1c, ControlLeft: 0x1d,
			Semicolon: 0x27, Quote: 0x28, ShiftLeft: 0x2a, Backslash: 0x2b, Comma: 0x33, Period: 0x34, Slash: 0x35, ShiftRight: 0x36, NumpadMultiply: 0x37,
			AltLeft: 0x38, Space: 0x39, CapsLock: 0x3a, NumLock: 0x45, ScrollLock: 0x46, NumpadSubtract: 0x4a, NumpadAdd: 0x4e, NumpadDecimal: 0x53,
			F11: 0x57, F12: 0x58, NumpadEnter: 0x9c, ControlRight: 0x9d, NumpadDivide: 0xb5, AltRight: 0xb8, Home: 0xc7, ArrowUp: 0xc8, PageUp: 0xc9,
			ArrowLeft: 0xcb, ArrowRight: 0xcd, End: 0xcf, ArrowDown: 0xd0, PageDown: 0xd1, Insert: 0xd2, Delete: 0xd3 };
		"1234567890".split("").forEach((d, i) => { m["Digit" + d] = 0x02 + i; });
		[["QWERTYUIOP", 0x10], ["ASDFGHJKL", 0x1e], ["ZXCVBNM", 0x2c]].forEach(([row, at]) => row.split("").forEach((k, i) => { m["Key" + k] = at + i; }));
		for (let f = 1; f <= 10; ++f) m["F" + f] = 0x3a + f;
		[[7, 0x47], [8, 0x48], [9, 0x49], [4, 0x4b], [5, 0x4c], [6, 0x4d], [1, 0x4f], [2, 0x50], [3, 0x51], [0, 0x52]].forEach(([n, c]) => { m["Numpad" + n] = c; });
		return m;
	})();
	// how someone kicked out gets home: double what was owed (nothing owed: no price), or sexual favors with OStim
	function homeText(r) {
		const favors = S.cfg.ostim && S.cfg.inKind;
		if (r.back > 0) return tf(favors ? "ui.home" : "ui.home.gold", { gold: num(r.back) });
		return t(favors ? "ui.home.favors" : "ui.home.rolls");
	}
	const CREST = '<svg viewBox="0 0 40 40"><path d="M20 3l14 5v10c0 9-6 15-14 19C12 33 6 27 6 18V8z" fill="#3a2715" stroke="#d3ab55" stroke-width="1.4"/><path d="M12 20h16M14 20l-1-6 4 3 3-5 3 5 4-3-1 6" fill="none" stroke="#f4d991" stroke-width="1.4" stroke-linejoin="round"/><path d="M13 25h14" stroke="#8c6a2b" stroke-width="1.2"/></svg>';
	const SEAL = '<svg viewBox="0 0 34 34"><circle cx="17" cy="17" r="14" fill="#7a1f16" stroke="#3e0e09"/><circle cx="17" cy="17" r="9.5" fill="none" stroke="#c4554a" stroke-width="1"/><path d="M11 20h12M12 20l-1-5 3.5 2.5L17 12l2.5 5.5L23 15l-1 5" fill="none" stroke="#f2b0a6" stroke-width="1.2" stroke-linejoin="round"/></svg>';
	const PURSE = '<svg viewBox="0 0 46 40"><path d="M10 14q-6 8-6 14 0 10 19 10t19-10q0-6-6-14z" fill="#5a3b22" stroke="#d3ab55" stroke-width="1.3"/><path d="M14 14q9-6 18 0" fill="none" stroke="#d3ab55" stroke-width="1.6"/><path d="M15 10q8 4 16 0l-2-6q-6 3-12 0z" fill="#6b4728" stroke="#d3ab55" stroke-width="1.2"/><circle cx="34" cy="30" r="7" fill="#e9c46e" stroke="#7a5a22"/></svg>';
	const SIL = {
		m: '<svg class="sil" viewBox="0 0 200 220" preserveAspectRatio="xMidYMax meet"><path d="M100 30c-24 0-40 19-40 44 0 17 8 32 20 40l-2 14c-34 6-58 24-66 52-3 10-4 26-4 40h184c0-14-1-30-4-40-8-28-32-46-66-52l-2-14c12-8 20-23 20-40 0-25-16-44-40-44z"/><path class="rim" d="M60 74c0-25 16-44 40-44s40 19 40 44"/></svg>',
		f: '<svg class="sil" viewBox="0 0 200 220" preserveAspectRatio="xMidYMax meet"><path d="M100 26c-28 0-46 22-46 50 0 22 4 42-6 60 10 4 22 2 30-2l-1 6c-32 7-54 24-62 50-3 10-3 22-3 30h176c0-8 0-20-3-30-8-26-30-43-62-50l-1-6c8 4 20 6 30 2-10-18-6-38-6-60 0-28-18-50-46-50z"/><path class="rim" d="M54 76c0-28 18-50 46-50s46 22 46 50"/></svg>',
		c: '<svg class="sil" viewBox="0 0 200 220" preserveAspectRatio="xMidYMax meet" style="height:64%"><path d="M100 50c-20 0-33 15-33 35 0 13 6 25 16 31l-1 10c-26 5-44 20-50 42-2 8-3 20-3 32h142c0-12-1-24-3-32-6-22-24-37-50-42l-1-10c10-6 16-18 16-31 0-20-13-35-33-35z"/></svg>',
	};

	// ------------------------------------------------------------ the spine: purse, the holds, the back pages
	function renderSpine() {
		const mine = S.holds.filter((h) => h.thane), others = S.holds.filter((h) => !h.thane);
		const tag = (h) => '<button class="tag' + (U.where === h.i ? " on" : "") + (h.thane ? "" : " locked") + '" data-act="where" data-v="' + h.i + '" data-hover>' +
			'<span class="ic">' + ico(h.thane ? "crown" : "lock") + '</span><span class="tx"><div class="n">' + esc(h.title) + '</div><div class="k">' +
			esc(h.thane ? (h.n === 1 ? t("ui.houses1") : tf("ui.houses", { count: h.n })) + " · " + tf("ui.aWeek", { gold: num(h.weekly) }) : tf("ui.jarl", { name: h.jarl })) + "</div></span>" +
			(h.behind > 0 ? '<span class="behind">' + h.behind + "</span>" : "") + "</button>";
		let x = '<div class="brand">' + CREST + '<div><div class="w">' + esc(t("ui.brand")) + '</div><div class="s">' + esc(t("ui.brand.sub")) + "</div></div></div>";
		x += '<div class="purse">' + PURSE + '<div><b class="num">' + num(S.gold) + "</b><span>" + esc(t("ui.purse")) + "</span></div></div>";
		x += '<div class="tags">';
		if (mine.length) x += '<div class="tagsec"><span>' + esc(t("ui.yourHolds")) + "</span></div>" + mine.map(tag).join("");
		if (others.length) x += '<div class="tagsec"><span>' + esc(t("ui.otherHolds")) + "</span></div>" + others.map(tag).join("");
		x += "</div>";
		x += '<div class="backs"><button class="tab2' + (U.where === "account" ? " on" : "") + '" data-act="where" data-v="account">' + ico("book") + esc(t("ui.account")) + "</button>" +
			'<button class="tab2' + (U.where === "settings" ? " on" : "") + '" data-act="where" data-v="settings">' + ico("settings") + esc(t("ui.settings")) + "</button>" +
			'<button class="tab2' + (U.where === "help" ? " on" : "") + '" data-act="where" data-v="help">' + ico("book") + esc(t("ui.help")) + "</button></div>";
		x += '<div class="keys"><span><kbd>Esc</kbd>' + esc(t("ui.keys.close")) + "</span>" + (U.house ? "<span><kbd>Backspace</kbd>" + esc(t("ui.keys.back")) + "</span>" : "") + "</div>";
		$("spine").innerHTML = x;
	}

	// ------------------------------------------------------------ the head
	function seal() {
		return '<div class="seal">' + SEAL + '<div><div class="w">' + esc(S.cfg.days[S.cfg.taxDay]) + '</div><div class="s">' + esc(t("ui.taxDay") + ", " + when(S.nextIn)) + "</div></div></div>";
	}
	function renderHead() {
		let title = "", sub = "";
		const h = U.house ? houseOf(U.house) : null;
		if (h) {
			const hl = hold(h.hold);
			title = '<button class="crumb" data-act="back">' + ico("back") + esc(tf("ui.back", { hold: hl ? hl.title : "" })) + "</button>" + (U.renaming
				? '<div class="rename"><input id="renameIn" maxlength="60" value="' + esc(h.name) + '" spellcheck="false"><button class="btn sm gold" data-act="renameSave">' + esc(t("ui.rename.save")) + "</button>" +
					(h.renamed ? '<button class="btn sm" data-act="renameReset">' + esc(t("ui.rename.reset")) + "</button>" : "") + '<button class="btn sm ghost" data-act="renameCancel">' + esc(t("ui.move.cancel")) + "</button></div>"
				: '<div class="h1row"><h1>' + esc(h.name) + '</h1><button class="btn sm ghost pen" data-act="rename" title="' + esc(t("ui.rename")) + '">' + esc(t("ui.rename")) + "</button></div>");
			sub = [t("ui.kind." + h.kind), hl ? hl.title : "", h.athome === 1 ? t("ui.livesOne") : tf("ui.lives", { count: h.athome })].concat(h.renamed && h.orig ? [tf("ui.rename.was", { name: h.orig })] : []).map(esc).join('<span class="dot"></span>');
		} else if (typeof U.where === "number") {
			const hl = hold(U.where);
			title = "<h1>" + esc(hl ? hl.title : "") + "</h1>";
			sub = hl ? esc(tf("ui.jarl", { name: hl.jarl })) + '<span class="dot"></span>' + (hl.thane ? '<span class="now">' + esc(t("ui.thaneHere")) + "</span>" : '<span class="shut">' + esc(t("ui.notThane")) + "</span>") : "";
		} else if (U.where === "account") {
			title = "<h1>" + esc(t("ui.account.title")) + "</h1>";
			sub = esc(t("ui.collected") + ": " + tf("ui.set.gold", { gold: num(S.collected) }));
		} else if (U.where === "help") {
			title = "<h1>" + esc(t("ui.help.title")) + "</h1>";
			sub = esc(t("ui.help.sub"));
		} else {
			title = "<h1>" + esc(t("ui.settings")) + "</h1>";
		}
		$("head").innerHTML = '<div class="tt">' + title + '<div class="sub">' + sub + "</div></div>" + seal();  // (Settings: on the spine)
	}

	function renderLeaves() {
		const L = typeof U.where === "number" && !U.house ? [["houses", "ui.leaf.houses", "house"], ["people", "ui.leaf.people", "street"], ["others", "ui.leaf.others", "door"]].concat(S.cfg.standing ? [["standing", "ui.leaf.standing", "crown"]] : [], [["account", "ui.leaf.account", "book"]]) : [];
		$("leaves").innerHTML = L.map((l) => '<button class="leaf' + (U.leaf === l[0] ? " on" : "") + '" data-act="leaf" data-v="' + l[0] + '">' + ico(l[2]) + esc(t(l[1])) + "</button>").join("");
		$("leaves").style.display = L.length ? "" : "none";
	}

	// ------------------------------------------------------------ pages
	function chipsFor(h) {
		const c = [];
		const out = h.res.filter((r) => r.ev).length;
		if (h.athome === 0) c.push(["dim", t("ui.chip.empty")]);
		else if (h.tax <= 0) { /* (untaxed: said at the card's foot) */ }
		else if (h.tax > h.means) c.push(["warn", t("ui.chip.cantPay")]);
		else c.push(["good", t("ui.chip.paying")]);
		if (h.arrears > 0) c.push(["bad", t("ui.overdue")]);
		if (out) c.push(["warn", tf("ui.chip.out", { count: out })]);
		if (!h.set && h.tax > 0) c.push(["dim", t("ui.chip.default")]);
		if (h.prepaid > 0) c.push(["good", t("ui.chip.inKind")]);
		if (h.owned) c.unshift(["owned", t("ui.chip.owned")]);
		if (h.ahead > 0) c.push(["good", t("ui.chip.ahead")]);
		if (S.cfg.standing && (h.mood || 0) >= 60) c.push(["good", t("ui.mood.5")]);
		if (S.cfg.standing && (h.mood || 0) <= -60) c.push(["bad", t("ui.mood.1")]);
		if (h.res.some((r) => r.jail != null && r.jail >= 0)) c.push(["bad", t("ui.jail")]);
		return '<div class="chips">' + c.map((x) => '<span class="chip ' + x[0] + '">' + esc(x[1]) + "</span>").join("") + "</div>";
	}

	// a hold's Homeless tab: its kicked out, homeless, those at the inn, and the orphans; each can be given a house
	function askPeople(i) {
		if (U.people && U.people.hold === i && U.people.asked && Date.now() - U.people.asked < 1500) return;
		U.people = { hold: i, list: U.people && U.people.hold === i ? U.people.list : null, asked: Date.now() };
		act("people", { hold: i });
		if (!IN_GAME) setTimeout(() => window.tlPeople(JSON.stringify({ hold: i, list: MOCK_TENANTS.filter((c) => c.kind !== 3) })), 250);
	}
	function pagePeople(i) {
		const hl = hold(i);
		if (!U.people || U.people.hold !== i) askPeople(i);
		const list = U.people && U.people.hold === i ? U.people.list : null;
		let x = '<div><div class="sheet"><h2>' + esc(t("ui.leaf.people")) + '</h2><div class="note" style="margin:-4px 0 10px">' + esc(tf("ui.people.s", { hold: hl.title })) + "</div>";
		if (!list) x += '<div class="note">' + esc(t("ui.tenant.reading")) + "</div>";
		else if (!list.length) x += '<div class="empty-note">' + esc(tf("ui.people.none", { hold: hl.title })) + "</div>";
		else [0, 1, 2, 4].forEach((kind) => {
			const part = list.filter((c) => c.kind === kind);
			if (!part.length) return;
			x += '<div class="mvhold">' + esc(t(["ui.tenant.out", "ui.tenant.homeless", "ui.tenant.inn", "", "ui.tenant.orphan"][kind])) + ' <span class="n">' + part.length + "</span></div>";
			x += '<div class="plist">' + part.map((c, k) => '<div class="prow item" style="--i:' + k + '"><span class="hic">' + ico("people") + '</span><span class="grow pcol"><span class="t">' + esc(c.name) + '</span><span class="k">' +
				esc((c.c ? t("ui.childRole") + " · " : "") + (kind === 0 ? tf("ui.tenant.fromHouse", { house: c.from }) : c.from)) + '</span></span><button class="btn sm" data-act="giveHouse" data-v="' + c.id + '">' + esc(t("ui.people.give")) + "</button></div>").join("") + "</div>";
		});
		return x + "</div></div>";
	}

	// a hold's Other homes tab: those another mod (or your marriage) gives a home; Hearthlord steps aside for them
	function pageOthers(i) {
		const hl = hold(i), list = (S.others || []).filter((o) => o.hold === i);
		let x = '<div><div class="sheet"><h2>' + esc(t("ui.leaf.others")) + '</h2><div class="note" style="margin:-4px 0 10px">' + esc(tf("ui.others.s", { hold: hl.title })) + "</div>";
		if (!list.length) x += '<div class="empty-note">' + esc(tf("ui.others.none", { hold: hl.title })) + "</div>";
		else x += '<div class="plist">' + list.map((o, k) => '<div class="prow item" style="--i:' + k + '"><span class="hic">' + ico("people") + '</span><span class="grow pcol"><span class="t">' + esc(o.name) + '</span><span class="k">' +
			esc(o.now ? tf("ui.others.now", { place: o.now }) : t("ui.others.nowhere")) + "</span>" + (o.was ? '<span class="k">' + esc(o.was) + "</span>" : "") + '</span><button class="btn sm" data-act="takeBack" data-v="' + o.id + '">' +
			esc(t("ui.others.take")) + "</button></div>").join("") + "</div>";
		return x + "</div></div>";
	}

	// a hold's Standing tab: the Jarl and each town
	function pageStanding(i) {
		const hl = hold(i);
		const st = hl && hl.stand;
		if (!st) return "";
		return '<div>' +
		'<div class="sheet stand"><h2>' + esc(t("ui.stand")) + "</h2>" + '<div class="note" style="margin:-4px 0 8px">' + esc(t("ui.stand.s")) + "</div>" +
			(st.revoked ? '<div class="alert" style="margin-bottom:12px">' + esc(tf("ui.stand.revoked", { hold: hl.title })) + "</div>" : "") +
			'<div class="standrow"><div class="who"><span class="t">' + esc(hl.jarl || t("ui.stand.jarl")) + '</span><span class="b">' + esc(t("ui.band." + band(st.jarl))) + "</span></div>" + meter(st.jarl) +
			'<div class="eff">' + esc(tf("ui.stand.share", { share: st.share, owned: st.shareOwned }) + (st.share < S.cfg.jarlShare ? " " + t("ui.stand.better") : st.share > S.cfg.jarlShare ? " " + t("ui.stand.worse") : "") +
				(st.jarl >= 60 ? " " + t("ui.stand.gift") : "") + (st.warned && !st.revoked ? " " + t("ui.stand.warned") : "")) + "</div></div>" +
			(st.towns || []).map((tw) => '<div class="standrow"><div class="who"><span class="t">' + esc(tw.name) + '</span><span class="b">' + esc(t("ui.band." + band(tw.o))) + "</span></div>" + meter(tw.o) + "</div>").join("") + "</div>" + "</div>";
	}

	function pageHold(i) {
		const hl = hold(i);
		if (!hl || !hl.thane) return '<div class="empty-note">' + esc(t("ui.notThane")) + "</div>";
		const hs = housesIn(i);
		if (U.leaf === "account") return pageAccount(i);
		if (U.leaf === "standing" && S.cfg.standing) return pageStanding(i);
		if (U.leaf === "people") return pagePeople(i);
		if (U.leaf === "others") return pageOthers(i);
		const owed = hs.reduce((a, h) => a + h.arrears, 0);
		let x = '<div><div class="tiles">' +
			'<div class="tile till"><div class="l">' + ico("coin") + esc(t("ui.tile.weekly")) + '</div><div class="v num">' + num(hl.weekly) + '</div><div class="s">' + esc(t("ui.tile.weekly.s")) + "</div></div>" +
			'<div class="tile"><div class="l">' + ico("house") + esc(t("ui.tile.houses")) + '</div><div class="v num">' + hs.length + '</div><div class="s">' + esc(tf("ui.tile.houses.s", { taxed: hs.filter((h) => h.tax > 0).length })) + "</div></div>" +
			'<div class="tile"><div class="l">' + ico("warn") + esc(t("ui.tile.behind")) + '</div><div class="v num">' + hl.behind + '</div><div class="s">' + esc(tf("ui.tile.behind.s", { gold: num(owed) })) + "</div></div>" +
			'<div class="tile"><div class="l">' + ico("street") + esc(t("ui.tile.out")) + '</div><div class="v num">' + hl.out + '</div><div class="s">' + esc(t("ui.tile.out.s")) + "</div></div></div>";
		const all = U.every != null ? U.every : S.cfg.defaultTax;
		x += '<div class="sheet" style="margin-bottom:20px"><div class="row"><div class="grow"><h2 style="margin:0">' + esc(t("ui.every")) + '</h2><div class="note">' + esc(tf("ui.every.s", { hold: hl.title })) + "</div></div>" +
			'<div class="stepper"><button data-act="every" data-v="-5">−</button><b class="num">' + all + '</b><button data-act="every" data-v="5">+</button></div>' +
			'<button class="btn" data-act="everyGo" data-ml-sound="itmgolddownsd">' + esc(t("ui.every.go")) + "</button></div></div>";
		const carl = hl.carl || { state: 0 };
		x += '<div class="sheet carl" style="margin-bottom:20px"><div class="row"><div class="grow"><h2 style="margin:0">' + esc(t("ui.carl")) + (carl.state ? '<span class="aside">' + esc(carl.name) + "</span>" : "") + "</h2>";
		if (!carl.state) x += '<div class="note">' + esc(tf("ui.carl.none", { hold: hl.title })) + "</div></div></div></div>";
		else if (carl.state === 3) x += '<div class="note">' + esc(tf("ui.carl.dead", { name: carl.name })) + "</div></div></div></div>";
		else {
			x += '<div class="note">' + esc(tf("ui.carl.s", { name: carl.name, pct: S.cfg.squeeze, cut: S.cfg.carlCut })) + "</div>" +
				(carl.state === 2 && carl.on ? '<div class="verdict bad" style="text-align:left;margin-top:6px">' + esc(tf("ui.carl.following", { name: carl.name })) + "</div>" : "") + "</div>" +
				'<span class="chip ' + (carl.on ? (carl.state === 1 ? "good" : "warn") : "dim") + '">' + esc(t(carl.on ? "ui.carl.on" : "ui.carl.off")) + "</span>" +
				'<button class="btn' + (carl.on ? "" : " gold") + '" data-act="carl" data-v="' + (carl.on ? 0 : 1) + '">' + esc(t(carl.on ? "ui.carl.dismiss" : "ui.carl.assign")) + "</button></div></div>";
		}
		// search and filters
		const F = U.filter || "all", q = (U.query || "").trim().toLowerCase();
		const test = {
			all: () => true, owed: (h) => h.arrears > 0, owned: (h) => h.owned, empty: (h) => h.athome === 0, out: (h) => h.res.some((r) => r.ev),
			jail: (h) => h.res.some((r) => r.jail != null && r.jail >= 0), untaxed: (h) => h.tax <= 0,
		};
		const shown = hs.filter((h) => test[F](h) && (!q || h.name.toLowerCase().includes(q) || h.res.some((r) => r.name.toLowerCase().includes(q))));
		x += '<div class="findbar"><input id="findIn" type="text" spellcheck="false" placeholder="' + esc(t("ui.find")) + '" value="' + esc(U.query || "") + '"><div class="seg">' +
			Object.keys(test).map((k) => '<button class="' + (k === F ? "on" : "") + '" data-act="filter" data-v="' + k + '">' + esc(t("ui.filter." + k)) +
				(k === "all" ? "" : ' <span class="n">' + hs.filter(test[k]).length + "</span>") + "</button>").join("") + "</div></div>";
		// the hold's areas: its main town, the outskirts, its other towns (and districts, where the game has them)
		const areas = [];
		hs.forEach((h) => { const k = String(h.areaKey || 0); if (!areas.some((a) => a.k === k)) areas.push({ k, name: h.area || "", order: h.areaOrder == null ? 3 : h.areaOrder }); });
		areas.sort((a, b) => a.order - b.order || a.name.localeCompare(b.name));
		let pick = U.areas[i] || "all";
		if (pick !== "all" && !areas.some((a) => a.k === pick)) pick = "all";
		if (areas.length > 1) x += '<div class="areabar">' + [{ k: "all", name: t("ui.area.all") }].concat(areas).map((a) =>
			'<button class="area-chip' + (a.k === pick ? " on" : "") + '" data-act="area" data-v="' + a.k + '">' + esc(a.name) +
			' <span class="n">' + (a.k === "all" ? shown.length : shown.filter((h) => String(h.areaKey || 0) === a.k).length) + "</span></button>").join("") + "</div>";
		const inPick = shown.filter((h) => pick === "all" || String(h.areaKey || 0) === pick);
		if (!inPick.length) x += '<div class="empty-note">' + esc(t("ui.filter.none")) + "</div>";
		let k = 0;
		areas.forEach((a) => {
			const list = inPick.filter((h) => String(h.areaKey || 0) === a.k);
			if (!list.length) return;
			const shut = areas.length > 1 && !!U.closed[i + "|" + a.k];
			if (areas.length > 1) {
				const owedA = list.reduce((s, h) => s + h.arrears, 0), outA = list.reduce((s, h) => s + h.res.filter((r) => r.ev).length, 0);
				x += '<button class="areahead' + (shut ? " shut" : "") + '" data-act="areaFold" data-v="' + a.k + '"><span class="caret"></span><span class="t">' + esc(a.name) + '</span><span class="s">' +
					esc(list.length === 1 ? t("ui.area.house") : tf("ui.area.houses", { count: list.length })) +
					(owedA > 0 ? ' · <span class="bad">' + esc(tf("ui.area.owed", { gold: num(owedA) })) + "</span>" : "") +
					(outA > 0 ? " · " + esc(tf("ui.area.out", { count: outA })) : "") + "</span></button>";
			}
			if (shut) return;
			x += '<div class="houses">' + list.map((h) => cardOf(h, k++)).join("") + "</div>";
		});
		return x + "</div>";
	}

	function cardOf(h, k) {
		{
			// (at most three names, then how many more: a big household's names ran off the card)
			const home = h.res.filter((r) => !r.ev).map((r) => r.name);
			const names = home.length > 3 ? home.slice(0, 3).join(", ") + " " + tf("ui.andMore", { count: home.length - 3 }) : home.join(", ");
			const w = h.means > 0 ? Math.min(100, (h.tax / Math.max(h.means, 1)) * 100) : (h.tax > 0 ? 100 : 0);
			// (the tax at the foot of the card, beside the chips: a number with "a week" stacked beside the name wrapped
			// and crowded it in game)
			const tax = h.tax > 0 ? '<span class="tx"><b>' + num(h.tax) + "</b> " + esc(t("ui.goldWeek")) + "</span>" : '<span class="tx none">' + esc(t("ui.chip.untaxed")) + "</span>";
			return '<button class="house item" style="--i:' + k + '" data-act="house" data-v="' + h.id + '" data-hover><div class="top"><span class="hic">' + ico(KIND[h.kind] || "house") +
				'</span><div class="ttl"><div class="nm">' + esc(h.name) + '</div><div class="k">' + esc(t("ui.kind." + h.kind)) + " · " + esc(h.athome === 1 ? t("ui.livesOne") : tf("ui.lives", { count: h.athome })) +
				'</div></div></div><div class="who">' + esc(names) + '</div><div class="load"><i class="' + (h.tax > h.means ? "over" : "") + '" style="width:' + w + '%"></i></div><div class="foot">' + chipsFor(h) + tax + "</div></button>";
		}
	}

	const shareOf = (h) => { const hl = hold(h.hold), st = hl && hl.stand; return st ? (h.owned ? st.shareOwned : st.share) : h.owned ? S.cfg.ownedShare : S.cfg.jarlShare; };
	const youGet = (h, tax) => Math.round((tax * (100 - shareOf(h))) / 100);
	const band = (v) => (v >= 60 ? 5 : v >= 20 ? 4 : v > -20 ? 3 : v > -60 ? 2 : 1);
	function meter(v) {
		const pct = (v + 100) / 2;
		return '<div class="meter"><i class="mid"></i><b style="left:' + Math.min(Math.max(v, 0), 100) / 2 + 50 + "%;width:0\"></b><span class=\"fill " + (v >= 0 ? "pos" : "neg") + '" style="' +
			(v >= 0 ? "left:50%;width:" + v / 2 + "%" : "left:" + pct + "%;width:" + -v / 2 + "%") + '"></span></div>';
	}
	function pageHouse(h) {
		const max = S.cfg.maxTax, tax = U.drag != null ? U.drag : h.tax;
		const spare = h.means - tax;
		const verdict = h.athome === 0 ? ["dim", t("ui.verdict.nobody")] : tax <= 0 ? ["dim", t("ui.verdict.free")] : spare >= 0 ? ["good", tf("ui.verdict.ok", { gold: num(spare) })] : ["bad", tf("ui.verdict.over", { gold: num(-spare) })];
		const scale = Math.max(max, h.means, 10);
		let x = '<div><div class="house-grid"><div class="col">';
		x += '<div class="sheet"><h2>' + esc(t("ui.tax")) + (h.set ? "" : '<span class="aside">' + esc(t("ui.chip.default")) + "</span>") + "</h2>" +
			'<div class="taxbig"><b class="num" id="taxv">' + num(tax) + "</b><span>" + esc(t("ui.tax.unit")) + (tax <= 0 ? "" : ' · <span id="taxyou">' + esc(tf("ui.youGet", { gold: num(youGet(h, tax)) })) + "</span>") + "</span></div>" +
			'<div class="taxrow"><div class="stepper"><button data-act="step" data-v="-5">−</button></div><input class="range" id="taxr" type="range" min="0" max="' + max + '" step="5" value="' + tax + '" style="--p:' + (tax / max) * 100 + '%"><div class="stepper"><button data-act="step" data-v="5">+</button></div></div>' +
			'<div class="meansbar"><div class="m" style="width:' + Math.min(100, (h.means / scale) * 100) + '%"></div><div class="t' + (tax > h.means ? " over" : "") + '" id="taxt" style="left:' + Math.min(100, (tax / scale) * 100) + '%"></div></div>' +
			'<div class="legend"><span>' + esc(t("ui.means")) + ": " + esc(tf("ui.means.s", { gold: num(h.means), word: meansWord(h.means) })) + "</span></div>" +
			'<div class="verdict ' + verdict[0] + '" id="verdict" style="text-align:left;margin-top:12px">' + esc(verdict[1]) + "</div>" +
			(h.set ? "" : '<div class="note mt">' + esc(t("ui.tax.default")) + "</div>") +
			(h.prepaid > 0 ? '<div class="verdict good" style="text-align:left;margin-top:8px">' + esc(t("ui.prepaid")) + "</div>" : "") + "</div>";
		const jarl = shareOf(h);
		if (S.cfg.standing) x += '<div class="sheet"><h2>' + esc(t("ui.mood")) + '<span class="aside">' + esc(t("ui.mood." + band(h.mood || 0))) + "</span></h2>" + meter(h.mood || 0) + '<div class="note mt">' + esc(t("ui.mood.s")) + "</div></div>";
		x += '<div class="sheet"><h2>' + esc(t("ui.own")) + '<span class="aside">' + esc(h.owned ? t("ui.own.yours") : t("ui.own.jarl")) + "</span></h2>" + (h.owned
			? '<div class="verdict good" style="text-align:left">' + esc(tf("ui.own.yours.s", { jarl: shareOf(h), you: 100 - shareOf(h) })) + "</div>"
			: '<div class="note">' + esc(tf("ui.own.jarl.s", { jarl, you: 100 - jarl, owned: 100 - shareOf(Object.assign({}, h, { owned: true })) })) + '</div><div class="row mt"><button class="btn gold hold" data-hold="buy" title="' + esc(t("ui.own.buy.hold")) + '"' + (S.gold < h.price ? " disabled" : "") + '><i class="fill"></i><span>' + esc(tf("ui.own.buy", { gold: num(h.price) })) + "</span></button>" +
				(S.gold < h.price ? '<span class="note" style="margin-left:12px">' + esc(tf("ui.own.poor", { gold: num(S.gold) })) + "</span>" : "") + "</div>") + "</div>";
		x += '<div class="sheet"><h2>' + esc(t("ui.owed")) + "</h2>" + (h.arrears > 0
			? '<div class="row"><div class="owed num grow">' + num(h.arrears) + '</div><button class="btn hold" data-hold="forgive" title="' + esc(t("ui.forgive.hold")) + '"><i class="fill"></i><span>' + esc(t("ui.forgive")) + "</span></button></div>"
			: '<div class="owed none">' + esc(t("ui.owed.none")) + "</div>") +
			(h.behind > 0 && h.arrears > 0 && S.cfg.jailWeeks > 0 ? '<div class="verdict bad" style="text-align:left;margin-top:10px">' + esc(h.behind >= S.cfg.jailWeeks - 1 ? tf("ui.behind.next", { n: h.behind }) : tf("ui.behind", { n: h.behind, max: S.cfg.jailWeeks })) + "</div>" : "") +
			'<div class="note mt">' + esc(t("ui.owed.s")) + "</div></div>";
		x += '<div class="sheet"><h2>' + esc(t("ui.paid")) + '<span class="aside">' + (h.lastPaid >= 0 ? esc(tf("ui.last", { paid: num(h.lastPaid), due: num(h.lastDue) })) : "") + '</span></h2><div class="taxbig"><b class="num" style="font-size:44px">' + num(h.paid) + "</b><span>" + esc(t("ui.gold")) + "</span></div></div>";
		x += "</div><div class=\"col\"><div class=\"sheet\"><h2>" + esc(t("ui.residents")) + '<span class="aside">' + esc(tf("ui.slots", { count: S.slotsFree })) + "</span></h2>" +
			'<div class="row" style="margin:-4px 0 14px"><span class="grow"></span><button class="btn sm" data-act="findTenant">' + esc(t("ui.tenant.find")) + '</button></div><div class="people">';
		x += h.res.map((r, k) => {
			const jailed = r.jail != null && r.jail >= 0;
			const st = jailed ? ["bad", t("ui.jail")] : r.ev ? ["warn", t("ui.onStreet")] : r.home ? ["good", t("ui.atHome")] : ["dim", t("ui.away")];
			let btn;
			if (jailed) btn = '<button class="btn sm" data-act="letOut" data-v="' + r.id + '">' + esc(t("ui.letOut")) + '</button><div class="why" style="min-height:0;margin-top:6px;justify-content:center">' +
				esc(r.jail < 1 ? t("ui.jail.today") : tf("ui.jail.left", { n: Math.ceil(r.jail) })) + "</div>";
			else if (r.ev) btn = '<button class="btn sm" data-act="letBack" data-v="' + r.id + '" data-ml-sound="itmkeyupsd">' + ico("door") + esc(t("ui.letBack")) + "</button>" + (r.c || (r.back <= 0 && !(S.cfg.ostim && S.cfg.inKind)) ? "" :
				'<div class="why" style="min-height:0;margin-top:6px;justify-content:center;text-align:center">' + esc(homeText(r)) + "</div>");
			else if (r.can) btn = '<button class="btn sm danger hold" data-hold="evict" data-v="' + r.id + '" title="' + esc(t("ui.evict.hold")) + '"><i class="fill"></i><span>' + esc(t("ui.evict")) + "</span></button>";
			else btn = '<div class="why">' + esc(r.why.charAt(0).toUpperCase() + r.why.slice(1)) + "</div>";
			if (jailed) { /* (no moving from jail) */ }
			else if (!r.ev) btn += '<div class="mvrow">' + (r.mv ? '<button class="btn sm" data-act="sendHome" data-v="' + r.id + '">' + esc(t("ui.sendHome")) + "</button>" : "") +
				'<button class="btn sm ghost" data-act="move" data-v="' + r.id + '">' + esc(t("ui.move")) + "</button></div>";
			else btn += '<div class="mvrow"><button class="btn sm ghost" data-act="move" data-v="' + r.id + '">' + esc(t("ui.move")) + "</button></div>";
			// (someone Hearthlord steers, moved or kicked out: hand them over to another mod's home)
			if (!jailed && (r.mv || r.ev)) btn += '<div class="mvrow"><button class="btn sm ghost" data-act="handOver" data-v="' + r.id + '" title="' + esc(t("ui.handOver.s")) + '">' + esc(t("ui.handOver")) + "</button></div>";
			if (r.ev && r.inn) btn = '<div class="from" style="margin:0 0 6px">' + esc(tf("ui.atInn", { inn: r.inn })) + "</div>" + btn;
			if (r.overdue) btn += '<div class="overdue" title="' + esc(S.cfg.ostim && S.cfg.inKind ? t("ui.overdue.s") : "") + '">' + esc(t("ui.overdue")) + "</div>";
			return '<div class="person item' + (r.ev || jailed ? " out" : "") + '" style="--i:' + k + '"><span class="chip st ' + st[0] + '">' + esc(st[1]) + '</span><div class="ph">' + (r.pic ? '<img src="' + esc(r.pic) + '" alt="">' : SIL[r.c ? "c" : r.f ? "f" : "m"]) +
				'</div><div class="bd"><div class="nm">' + esc(r.name) + '</div><div class="wg">' + esc(r.role) + (r.c || r.ev ? "" : " · " + esc(tf("ui.inc", { gold: num(r.inc) }))) + "</div>" + (r.mv && r.from ? '<div class="from">' + esc(tf("ui.from", { house: r.from })) + "</div>" : "") + btn + "</div></div>";
		}).join("");
		x += '</div><div class="note mt">' + esc(t("ui.evict.s")) + "</div>";
		if (h.res.filter((r) => r.can).length > 1) {
			x += '<div class="row mt"><span class="grow"></span><button class="btn danger hold" data-hold="evictAll" title="' + esc(t("ui.evictAll.hold")) + '"><i class="fill"></i><span>' + esc(t("ui.evictAll")) + "</span></button></div>";
		}
		x += "</div></div></div></div>";
		return x;
	}

	// The account: every tax day's take on the left; on the right, the total and each house's share
	function payCell(l) {
		if (l.kind) return '<span class="chip favors">' + esc(t("ui.acct.inKind")) + "</span>";
		if (l.note === 4) return '<span class="chip good">' + esc(t("ui.acct.ahead")) + '</span><b class="num">' + num(l.paid) + "</b>";
		if (l.note === 5) return '<span class="chip good">' + esc(t("ui.acct.gift")) + '</span><b class="num">' + num(l.paid) + "</b>";
		if (l.note === 2) return '<span class="chip bad">' + esc(t("ui.acct.jailed")) + '</span><span class="chip dim">' + esc(tf("ui.short", { gold: num(l.short) })) + "</span>";
		return (l.jarl > 0 ? '<span class="jarl">' + esc(tf("ui.acct.jarl", { gold: num(l.jarl) })) + "</span>" : "") + (l.note === 1 ? '<span class="chip warn">' + esc(t("ui.acct.fine")) + "</span>" : "") +
			'<b class="num">' + num(l.paid) + "</b>" + (l.short > 0 ? '<span class="chip bad">' + esc(tf("ui.short", { gold: num(l.short) })) + "</span>" : "");
	}
	function pageAccount(holdIx) {
		const lines = S.account.filter((l) => holdIx == null || l.hold === holdIx);
		const total = holdIx == null ? S.collected : lines.reduce((a, l) => a + l.paid, 0);
		const per = {};
		lines.forEach((l) => { const p = per[l.house] || (per[l.house] = { house: l.house, paid: 0, fav: 0 }); p.paid += l.paid; p.fav += l.kind ? 1 : 0; });
		const rank = Object.values(per).sort((a, b) => b.paid - a.paid), top = Math.max(1, ...rank.map((r) => r.paid));
		let x = '<div><div class="acctc"><div class="sheet"><h2>' + esc(t("ui.account.title")) + '<span class="aside">' + esc(t("ui.account.aside")) + "</span></h2>";
		if (!lines.length) x += '<div class="empty-note">' + esc(t("ui.account.empty")) + "</div>";
		x += '<div class="rows">' + lines.map((l, k) => '<div class="r rowin" style="--i:' + k + '"><span class="w">' + esc(ago(l.ago)) + '</span><span class="t">' + esc(l.house) + '</span><span class="g">' + payCell(l) + "</span></div>").join("");
		x += '</div></div><div class="sheet side"><h2>' + esc(t("ui.collected")) + '</h2><div class="big num">' + num(total) + '</div><div class="note">' + esc(tf("ui.acct.days", { count: new Set(lines.map((l) => l.ago)).size })) + "</div>";
		if (rank.length) x += '<h2 class="mt">' + esc(t("ui.acct.byHouse")) + "</h2>" + rank.map((r, k) => '<div class="share rowin" style="--i:' + k + '"><div class="sh"><span class="t">' + esc(r.house) + '</span><b class="num">' + num(r.paid) + '</b></div><div class="load"><i style="width:' + Math.round((100 * r.paid) / top) + '%"></i></div>' +
			(r.fav ? '<div class="note">' + esc(tf("ui.acct.favTimes", { count: r.fav })) + "</div>" : "") + "</div>").join("");
		return x + "</div></div></div>";
	}

	function pageSettings() {
		const c = S.cfg;
		const step = (n, v, label) => '<div class="stepper"><button data-act="cfgStep" data-n="' + n + '" data-v="-1">−</button><b class="num" style="min-width:110px;font-size:20px">' + esc(label) + '</b><button data-act="cfgStep" data-n="' + n + '" data-v="1">+</button></div>';
		const row = (title, s, ctl) => '<div class="setting"><div class="main"><div class="t">' + esc(title) + '</div><div class="s">' + esc(s) + '</div></div><div class="ctl" style="width:auto">' + ctl + "</div></div>";
		let x = '<div><div class="setcols"><div class="sheet">';
		x += row(t("ui.set.key"), c.hub ? t("ui.set.hub") : t("ui.set.key.s"), c.binding ? '<span class="keycap wait">' + esc(t("ui.set.press")) + "</span>"
			: '<span class="keycap' + (c.key > 0 ? "" : " none") + '">' + esc(c.key > 0 ? c.keyName : t("ui.set.unbound")) + '</span><button class="btn sm" data-act="bind">' + esc(t("ui.set.bind")) + '</button><button class="btn sm ghost" data-act="unbind">' + esc(t("ui.set.unbind")) + "</button>");
		x += row(t("ui.set.taxDay"), t("ui.set.taxDay.s"), '<div class="seg">' + c.days.map((d, i) => '<button class="' + (i === c.taxDay ? "on" : "") + '" data-act="taxDay" data-v="' + i + '">' + esc(d.slice(0, 3)) + "</button>").join("") + "</div>");
		x += row(t("ui.set.backPay"), t("ui.set.backPay.s"), step("backPay", c.backPay, tf("ui.set.weeks", { count: c.backPay })));
		x += row(t("ui.set.jarlShare"), t("ui.set.jarlShare.s"), step("jarlShare", c.jarlShare, c.jarlShare + "%"));
		x += row(t("ui.set.ownedShare"), t("ui.set.ownedShare.s"), step("ownedShare", c.ownedShare, c.ownedShare + "%"));
		x += row(t("ui.set.innBeds"), t("ui.set.innBeds.s"), step("innBeds", c.innBeds, c.innBeds > 0 ? tf("ui.set.innBeds.v", { count: c.innBeds }) : t("ui.set.off")));
		x += row(t("ui.set.jailWeeks"), t("ui.set.jailWeeks.s"), step("jailWeeks", c.jailWeeks, c.jailWeeks > 0 ? tf("ui.set.weeks", { count: c.jailWeeks }) : t("ui.set.off")));
		if (c.jailWeeks > 0) {
			x += row(t("ui.set.jailDays"), t("ui.set.jailDays.s"), step("jailDays", c.jailDays, tf("ui.set.days", { count: c.jailDays })));
			x += row(t("ui.set.finePct"), t("ui.set.finePct.s"), step("finePct", c.finePct, c.finePct + "%"));
		}
		x += row(t("ui.set.msg"), t("ui.set.msg.s"), '<button class="switch' + (c.msg ? " on" : "") + '" data-act="msg"></button>');
		x += row(t("ui.set.standing"), t("ui.set.standing.s"), '<button class="switch' + (c.standing ? " on" : "") + '" data-act="standingCfg"></button>');
		if (c.ostim) x += row(t("ui.set.inKind"), t("ui.set.inKind.s"), '<button class="switch' + (c.inKind ? " on" : "") + '" data-act="inKindCfg"></button>');
		if (c.ostim && c.inKind) x += row(t("ui.set.favors"), t("ui.set.favors.s"), '<div class="seg">' + [0, 1, 2].map((i) =>
			'<button class="' + ((c.favorsWith || 0) === i ? "on" : "") + '" data-act="favorsCfg" data-v="' + i + '">' + esc(t("ui.set.favors." + i)) + "</button>").join("") + "</div>");
		if (c.ostim && c.inKind && c.scenes && c.scenes[0] && c.scenes[1]) x += row(t("ui.set.scene"), t("ui.set.scene.s"), '<div class="seg">' + ["OStim", "SexLab"].map((n, i) =>
			'<button class="' + (c.sceneMod === i ? "on" : "") + '" data-act="sceneCfg" data-v="' + i + '">' + n + "</button>").join("") + "</div>");
		if (c.ostim && c.inKind && c.sceneMod === 0) x += row(t("ui.set.manual"), t("ui.set.manual.s"), '<button class="switch' + (c.manualScenes ? " on" : "") + '" data-act="manualCfg"></button>');
		x += '</div><div class="sheet">';
		x += row(t("ui.set.maxTax"), t("ui.set.maxTax.s"), step("maxTax", c.maxTax, tf("ui.set.gold", { gold: num(c.maxTax) })));
		x += row(t("ui.set.defaultTax"), t("ui.set.defaultTax.s"), step("defaultTax", c.defaultTax, tf("ui.set.gold", { gold: num(c.defaultTax) })));
		x += row(t("ui.set.uiScale"), t("ui.set.uiScale.s"), step("uiScale", c.uiScale, c.uiScale + "%"));
		x += row(t("ui.set.fontScale"), t("ui.set.fontScale.s"), step("fontScale", c.fontScale, c.fontScale + "%"));
		x += row(t("ui.set.scrollSpeed"), t("ui.set.scrollSpeed.s"), step("scrollSpeed", c.scrollSpeed || 200, (c.scrollSpeed || 200) + "%"));
		x += "</div></div>";
		if (c.testing) {
			x += '<div class="sheet testing mt"><h2>' + esc(t("ui.test")) + '<span class="aside">' + esc(t("ui.test.s")) + '</span></h2><div class="row">' +
				'<button class="btn" data-act="testThane" data-v="1">' + esc(t("ui.test.thane")) + "</button>" +
				(c.testThane ? '<button class="btn ghost" data-act="testThane" data-v="0">' + esc(t("ui.test.untake")) + "</button>" : "") +
				'<button class="btn gold" data-act="testCollect">' + esc(t("ui.test.collect")) + "</button></div></div>";
		}
		x += '<div class="sheet"><h2>' + esc(t("ui.uninstall")) + '</h2><div class="note">' + esc(t("ui.uninstall.s")) + '</div><div class="row mt"><button class="btn danger hold" data-hold="uninstall" title="' + esc(t("ui.uninstall.hold")) + '"><i class="fill"></i><span>' + esc(t("ui.uninstall.go")) + "</span></button></div></div>";
		return x + "</div>";
	}

	// Help: each part of Hearthlord in a few lines (with this game's own numbers)
	function pageHelp() {
		const c = S.cfg, day = (c.days && c.days[c.taxDay]) || "";
		const favors = c.ostim;
		const H = [
			["Taxes", "Every home, shop, farm and inn in a hold where you're Thane can be taxed (an inn's keeper and staff pay, and the Jarl protects them: they can't be kicked out or moved; its lodgers are only staying, and are among the homeless): set a house's weekly tax on its page, or every house of a hold at once on the hold's page. On tax day (" + (day || "once a week") + ") each household pays what it can of the tax and what it owes; what it can't pay is written down as owed. What a household can pay comes from who lives there and what they do. Children and those kicked out earn nothing for it."],
			["The Jarl's share and buying houses", "Until you buy a house, the Jarl keeps " + c.jarlShare + "% of its taxes and you get the rest. Buy it on its page (its price shows there) and he keeps only " + c.ownedShare + "%. The account shows what he took."],
			["Debts, jail and fines", c.jailWeeks > 0 ? "A household " + c.jailWeeks + " tax days behind in a row has its grown-ups taken to the hold's jail for " + c.jailDays + " days; then they go home with the debt served. Children stay home and are never jailed or fined. If one of the grown-ups is on a quest or following you, nobody is taken: the household pays its debt and a fine (" + c.finePct + "% of it) instead. Let out on a jailed tenant's card brings them home early." : "Jail for debts is off in Settings."],
			["The debt collector", "On a hold's page, send its housecarl on rounds: on tax day every household behind gives up " + c.squeeze + "% of a week's means more toward its debt, and the housecarl keeps " + c.carlCut + "% of it. Not while the housecarl is following you. Winterhold has no housecarl."],
			["Kicking out, going home, the inn", "Kick out anyone from their card: they live on the streets of their town, and up to " + c.innBeds + " a town spend their evenings and nights at its inn. Let them back in from their card any time." + (favors ? " A grown-up kicked out whose household owed something can be talked to: they pay double to go home." : "")],
			["Moving house and new tenants", "Move someone into another house of the same hold from their card; Send home puts them back. Find a tenant on a house's page lists who could move in: those kicked out, townsfolk with no house of their own, those lodging at the inns, and followers in town who aren't following you. A hold's Homeless tab lists its kicked out, homeless and those at the inn, and its orphans (children you could adopt): give any of them a house from there. Moved tenants keep their days as before and spend their evenings and nights at the new house, in a bed of their own. Once another mod (a follower framework's set home, a spouse mod) gives someone you moved or kicked out a home, Hand over on their card: Hearthlord stays out of it, and they're on their hold's Other homes tab, with where they are now, till you take them back."],
		];
		if (favors) H.push(["Sexual favors (OStim)", "An overdue grown-up can be told \"You can pay your taxes in other ways.\"; someone kicked out, \"You can earn your way back home in other ways.\"; someone in jail for debts, \"I can get you out of here. For a price.\" They follow you to a spot of your choosing, and \"I think this spot is good enough.\" starts the scene there. Never offered to children. Switch it off in Settings."]);
		if (c.standing) H.push(["Rewards and consequences", "How you treat a hold's people moves each household's mood, each town's opinion and the Jarl's standing (shown on the hold's and the house's pages). Pleased households sometimes pay a week ahead; content ones send gifts. A Jarl who favours you keeps less of the taxes and sends gold; one who doesn't keeps more, warns you, and at worst takes back your right to tax his hold until you mend things."]);
		H.push(["Names, search and more", "Rename a house by its name on its page (the game uses the new name too). On a hold's page, search for a house or anyone living there, and filter by overdue, yours, empty, kicked out, in jail or untaxed. Before removing Hearthlord from a save, use Prepare to uninstall in Settings."]);
		return '<div class="helpgrid">' + H.map((h, k) => '<div class="sheet rowin" style="--i:' + k + '"><h2>' + esc(h[0]) + '</h2><div class="note">' + esc(h[1]) + "</div></div>").join("") + "</div>";
	}

	function render(keep) {
		if (!S) return;
		if (!S.ready) { $("page").innerHTML = '<div class="empty-note">' + esc(t("ui.loading")) + "</div>"; return; }
		if (U.house && !houseOf(U.house)) U.house = null;
		if (U.where == null || (typeof U.where === "number" && !hold(U.where))) {
			const mine = S.holds.find((h) => h.thane);
			U.where = mine ? mine.i : "settings";
		}
		renderSpine();
		renderHead();
		renderLeaves();
		const pg = $("page"), top = pg.scrollTop;
		let body;
		if (U.house !== U.toldHouse && IN_GAME) { U.toldHouse = U.house; send("ui", { house: U.house || 0 }); }
		if (U.house) body = pageHouse(houseOf(U.house));
		else if (typeof U.where === "number") body = !S.holds.some((h) => h.thane) ? '<div class="empty-note">' + esc(t("ui.noThane")) + "</div>" : pageHold(U.where);
		else if (U.where === "account") body = pageAccount(null);
		else if (U.where === "help") body = pageHelp();
		else body = pageSettings();
		if (S.uninstalled) body = '<div class="alert" style="margin-bottom:18px"><span>' + esc(t("ui.uninstalled")) + '</span></div><div class="row" style="margin-bottom:20px"><button class="btn gold" data-act="resume">' + esc(t("ui.resume")) + "</button></div>" + (U.where === "help" ? body : "");
		if (S.esp === false) body = '<div class="alert" style="margin-bottom:18px"><svg viewBox="0 0 24 24">' + ICON.warn + "</svg><span>" + esc(t("ui.noEsp")) + "</span></div>" + body;
		pg.innerHTML = body;
		const view = U.where + "|" + (U.house || 0) + "|" + U.leaf, headView = U.where + "|" + (U.house || 0);
		if (!keep && view === U.lastView) keep = "keep";  // (the same page asked for again: it stays as it is)
		const headChanged = headView !== U.lastHead;
		U.lastView = view; U.lastHead = headView;
		if (keep) { pg.classList.remove("enter"); pg.scrollTop = top; }  // (drawn again in place: nothing slides in again)
		else {
			turn(pg);
			pg.scrollTop = 0; pg.classList.remove("enter"); void pg.offsetWidth; pg.classList.add("enter");
			if (headChanged) { const hd = $("head"); hd.classList.remove("swap"); void hd.offsetWidth; hd.classList.add("swap"); }
			if (!REDUCED) countUp(pg);
		}
		glide();
		renderModal();
	}

	// ------------------------------------------------------------ motion (after Hearthsworn's page turns)
	// A new page comes in from where it lies: into a house from the right, back out of one from the left, a hold further
	// down the spine from below, one further up from above. Its cards rise a beat apart, bars fill, figures count up;
	// the spine's red marker and the tabs' red line glide to what's chosen. Opacity and small moves, about 400 ms.
	const REDUCED = window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;
	let lastPlace = null;
	function place() {
		if (U.house) return { lvl: 1, i: 0 };
		if (typeof U.where === "number") {
			const order = S.holds.filter((h) => h.thane).concat(S.holds.filter((h) => !h.thane)).map((h) => h.i);
			return { lvl: 0, i: order.indexOf(U.where) * 5 + ({ houses: 0, people: 1, others: 2, standing: 3, account: 4 }[U.leaf] || 0) };
		}
		return { lvl: 0, i: U.where === "account" ? 100 : U.where === "settings" ? 101 : 102 };
	}
	function turn(pg) {
		const now = place(), was = lastPlace;
		let dx = 0, dy = 12;
		if (was && was.lvl !== now.lvl) { dx = now.lvl > was.lvl ? 30 : -30; dy = 0; }
		else if (was && was.i !== now.i) dy = now.i > was.i ? 16 : -16;
		pg.style.setProperty("--dx", dx + "px");
		pg.style.setProperty("--dy", dy + "px");
		lastPlace = now;
	}
	// figures on tiles and the big tax count up from nothing
	function countUp(root) {
		root.querySelectorAll(".tile .v, .taxbig b, .owed.num").forEach((el) => {
			const txt = el.textContent, to = parseInt(txt.replace(/[^0-9]/g, ""), 10);
			if (!(to > 0) || !/^[\d,.\s]+$/.test(txt)) return;
			const t0 = performance.now(), dur = 520 + Math.min(380, to);
			const step = (now) => {
				if (!el.isConnected) return;
				const k = Math.min(1, (now - t0) / dur), e = 1 - Math.pow(1 - k, 4);
				el.textContent = k < 1 ? num(Math.round(to * e)) : txt;
				if (k < 1) requestAnimationFrame(step);
			};
			el.textContent = "0";
			requestAnimationFrame(step);
		});
	}
	// a marker that glides from the last chosen thing to this one (box: the element's place in a_host)
	const marks = {};
	function mark(key, host, on, cls, box) {
		if (!host) return;
		host.classList.toggle("ind", !!on);
		if (!on) { marks[key] = null; return; }
		const m = document.createElement("i");
		m.className = cls;
		const b = box(on);
		Object.assign(m.style, { left: b.x + "px", top: b.y + "px", width: b.w + "px", height: b.h + "px" });
		host.appendChild(m);
		const was = marks[key];
		if (was && !REDUCED && m.animate && (was.x !== b.x || was.y !== b.y || was.w !== b.w)) {
			m.animate([{ transform: "translate(" + (was.x - b.x) + "px," + (was.y - b.y) + "px)", width: was.w + "px" }, { transform: "none", width: b.w + "px" }],
				{ duration: 340, easing: "cubic-bezier(0.16, 1, 0.3, 1)" });
		}
		marks[key] = b;
	}
	function glide() {
		const tags = document.querySelector("#spine .tags");
		mark("spine", tags, tags && tags.querySelector(".tag.on"), "spinemark", (el) => ({ x: 6, y: el.offsetTop + el.offsetHeight / 2 - 5, w: 10, h: 10 }));
		const backs = document.querySelector("#spine .backs");
		mark("backs", backs, backs && backs.querySelector(".tab2.on"), "linemark", (el) => ({ x: el.offsetLeft, y: el.offsetTop + el.offsetHeight - 2, w: el.offsetWidth, h: 2 }));
		const leaves = $("leaves");
		mark("leaves", leaves, leaves && leaves.querySelector(".leaf.on"), "linemark", (el) => ({ x: el.offsetLeft, y: el.offsetTop + el.offsetHeight - 2, w: el.offsetWidth, h: 2 }));
	}

	function goTo(where, house) {
		if (where !== U.where) U.query = "";
		if (U.renaming) { U.renaming = false; escCapture(false); }
		U.moving = null;
		U.tenants = null;
		U.where = where;
		U.house = house || null;
		if (!house && typeof where === "number" && !["account", "standing", "people", "others"].includes(U.leaf)) U.leaf = "houses";
		U.giving = null;
		U.drag = null;
		remember();
		sound("uijournaltabssd");
		render();
	}

	// ------------------------------------------------------------ toasts
	function toast(msg, kind) {
		if (!msg) return;
		const el = document.createElement("div");
		el.className = "toast" + (kind === "gold" ? " gold" : "");
		el.innerHTML = '<svg viewBox="0 0 24 24" style="stroke:' + (kind === "warn" ? "var(--warn)" : kind === "gold" ? "var(--brass)" : "var(--good)") + ';fill:none;stroke-width:2">' + (kind === "warn" ? ICON.warn : kind === "gold" ? ICON.coin : ICON.check) + "</svg><span>" + esc(msg) + "</span>";
		$("toasts").appendChild(el);
		setTimeout(() => el.remove(), 3400);
	}

	// ------------------------------------------------------------ input
	// the tax shown where it is (number, slider, marker on the means bar, verdict): the page isn't drawn again for it
	function paintTax(h, v) {
		const scale = Math.max(S.cfg.maxTax, h.means, 10);
		const r = $("taxr");
		if (r) { r.value = v; r.style.setProperty("--p", (v / +r.max) * 100 + "%"); }
		if ($("taxv")) $("taxv").textContent = num(v);
		if ($("taxyou")) $("taxyou").textContent = tf("ui.youGet", { gold: num(youGet(h, v)) });
		const tt = $("taxt"); if (tt) { tt.style.left = Math.min(100, (v / scale) * 100) + "%"; tt.classList.toggle("over", v > h.means); }
		const spare = h.means - v, vd = $("verdict");
		if (vd) {
			vd.className = "verdict " + (h.athome === 0 || v <= 0 ? "dim" : spare >= 0 ? "good" : "bad");
			vd.textContent = h.athome === 0 ? t("ui.verdict.nobody") : v <= 0 ? t("ui.verdict.free") : spare >= 0 ? tf("ui.verdict.ok", { gold: num(spare) }) : tf("ui.verdict.over", { gold: num(-spare) });
		}
	}
	function setTax(v) {
		const h = houseOf(U.house);
		if (!h) return;
		v = Math.max(0, Math.min(S.cfg.maxTax, Math.round(v / 5) * 5));
		h.tax = v; h.set = true; U.drag = null;
		U.quietUntil = Date.now() + 1500;  // (the game's copy coming back with this tax isn't drawn over it)
		paintTax(h, v);
		act("tax", { house: h.id, v });
	}
	function cfg(n, v) { act("cfg", { n, v }); }
	const H = {
		close: () => send("ui", { close: 1 }),
		where: (el) => { const v = el.dataset.v; goTo(isNaN(+v) ? v : +v); },
		leaf: (el) => { if (U.leaf === el.dataset.v) return; U.leaf = el.dataset.v; if (U.leaf === "people" && typeof U.where === "number") { U.people = null; askPeople(U.where); } remember(); sound("uijournaltabssd"); render(); },
		house: (el) => goTo(U.where, +el.dataset.v),
		back: () => goTo(U.where),
		step: (el) => { const h = houseOf(U.house); if (h) { setTax(h.tax + +el.dataset.v); sound("uimenufocus"); } },
		every: (el) => {
			U.every = Math.max(0, Math.min(S.cfg.maxTax, (U.every != null ? U.every : S.cfg.defaultTax) + +el.dataset.v));
			const b = el.parentElement.querySelector("b"); if (b) b.textContent = U.every;  // (just the number: the page isn't drawn again)
			sound("uimenufocus");
		},
		everyGo: () => {
			const v = U.every != null ? U.every : S.cfg.defaultTax;
			act("taxAll", { hold: U.where, v });
			housesIn(U.where).forEach((h) => { h.tax = v; h.set = true; });
			toast(tf("ui.aWeek", { gold: num(v) }), "gold"); render("keep");
		},
		filter: (el) => { U.filter = el.dataset.v; sound("uimenufocus"); render("keep"); },
		takeBack: (el) => { act("takeBack", { id: +el.dataset.v }); S.others = (S.others || []).filter((x) => x.id !== +el.dataset.v); sound("uimenuok"); render("keep"); },
		handOver: (el) => { act("handOver", { id: +el.dataset.v }); sound("uimenuok"); },
		area: (el) => { U.areas[U.where] = el.dataset.v; remember(); sound("uimenufocus"); render("keep"); },
		areaFold: (el) => { const key = U.where + "|" + el.dataset.v; if (U.closed[key]) delete U.closed[key]; else U.closed[key] = 1; remember(); sound("uimenufocus"); render("keep"); },
		carl: (el) => { const hl = hold(U.where); if (!hl) return; const on = +el.dataset.v === 1; act("collector", { hold: hl.i, on: on ? 1 : 0 }); if (hl.carl) hl.carl.on = on; sound("uimenuok"); render("keep"); },
		giveHouse: (el) => { const p = U.people, c = p && p.list ? p.list.find((x) => x.id === +el.dataset.v) : null; if (!c) return; U.giving = { hold: p.hold, c }; sound("uimenuok"); renderModal(); },
		giveTo: (el) => {
			const g = U.giving; U.giving = null; renderModal();
			if (!g) return;
			const h = houseOf(+el.dataset.v);
			act("moveIn", { house: +el.dataset.v, id: g.c.id, from: g.c.fromCell || 0 });
			if (U.people && U.people.list) U.people.list = U.people.list.filter((x) => x.id !== g.c.id);
			if (!IN_GAME && h) h.res.push({ id: g.c.id, name: g.c.name, role: g.c.c ? "Child" : "Citizen", f: g.c.f, c: g.c.c, ev: false, home: false, can: true, why: "", inc: g.c.c ? 0 : 15, mv: true, from: "" });
			sound("itmkeyupsd"); render("keep");
		},
		giveCancel: () => { U.giving = null; renderModal(); },
		findTenant: () => { const h = houseOf(U.house); if (!h) return; U.tenants = { house: h.id, list: null }; act("tenants", { house: h.id }); sound("uimenuok"); renderModal(); if (!IN_GAME) setTimeout(() => window.tlTenants(JSON.stringify({ house: h.id, list: MOCK_TENANTS })), 300); },
		tenantPick: (el) => {
			const h = houseOf(U.house), tt = U.tenants, c = tt && tt.list ? tt.list.find((x) => x.id === +el.dataset.v) : null;
			U.tenants = null; renderModal();
			if (!h || !c) return;
			act("moveIn", { house: h.id, id: c.id, from: c.fromCell || 0 });
			if (!IN_GAME) { h.res.push({ id: c.id, name: c.name, role: c.c ? "Child" : "Citizen", f: c.f, c: c.c, ev: false, home: false, can: true, why: "", inc: c.c ? 0 : 15, mv: true, from: c.kind === 0 ? c.from : "" }); }
			sound("itmkeyupsd"); render("keep");
		},
		tenantCancel: () => { U.tenants = null; renderModal(); },
		move: (el) => { U.moving = +el.dataset.v; sound("uimenuok"); renderModal(); },
		moveTo: (el) => {
			const h = houseOf(U.house), to = houseOf(+el.dataset.v), id = U.moving;
			U.moving = null; renderModal();
			if (!h || !to) return;
			act("move", { house: h.id, id, to: to.id });
			if (!IN_GAME) { const i = h.res.findIndex((x) => x.id === id); if (i >= 0) { const r = h.res.splice(i, 1)[0]; r.mv = true; r.ev = false; r.from = h.name; to.res.push(r); } }
			sound("itmnoteclose"); render("keep");
		},
		moveCancel: () => { U.moving = null; renderModal(); },
		sendHome: (el) => { act("home", { id: +el.dataset.v }); sound("itmnoteclose"); },
		rename: () => { U.renaming = true; escCapture(true); render("keep"); const i = $("renameIn"); if (i) { i.focus(); i.select(); } },
		renameSave: () => commitRename(),
		renameReset: () => commitRename(""),
		renameCancel: () => { U.renaming = false; escCapture(!!U.moving); render("keep"); },
		letOut: (el) => { act("letOut", { id: +el.dataset.v }); sound("itmkeyupsd"); },
		letBack: (el) => { act("letBack", { house: U.house, id: +el.dataset.v }); const h = houseOf(U.house); const r = h && h.res.find((x) => x.id === +el.dataset.v); if (r) { r.ev = false; r.can = true; } render("keep"); },
		bind: () => { act("bind"); S.cfg.binding = true; escCapture(true); render("keep"); },
		unbind: () => { cfg("unbind", 1); S.cfg.key = 0; render("keep"); },
		taxDay: (el) => { const v = +el.dataset.v; cfg("taxDay", v); S.cfg.taxDay = v; sound("uimenufocus"); render("keep"); },
		cfgStep: (el) => {
			const n = el.dataset.n, d = +el.dataset.v, c = S.cfg;
			const map = { backPay: ["backPay", 1, 1, 52], maxTax: ["maxTax", 50, 50, 2000], defaultTax: ["defaultTax", 5, 0, c.maxTax], uiScale: ["uiScale", 5, 70, 130], fontScale: ["fontScale", 5, 60, 150], scrollSpeed: ["scrollSpeed", 25, 50, 500], jarlShare: ["jarlShare", 5, 0, 100], ownedShare: ["ownedShare", 5, 0, 100], jailWeeks: ["jailWeeks", 1, 0, 12], innBeds: ["innBeds", 1, 0, 20], jailDays: ["jailDays", 1, 1, 30], finePct: ["finePct", 10, 0, 300] };
			const m = map[n]; if (!m) return;
			c[m[0]] = Math.max(m[2], Math.min(m[3], c[m[0]] + d * m[1]));
			if (n === "maxTax") c.defaultTax = Math.min(c.defaultTax, c.maxTax);
			cfg(n, c[m[0]]); sound("uimenufocus");
			if (n === "uiScale" || n === "fontScale") fit();
			render("keep");
		},
		msg: () => { S.cfg.msg = !S.cfg.msg; cfg("msg", S.cfg.msg ? 1 : 0); render("keep"); },
		resume: () => { act("resume", {}); if (!IN_GAME) { S.uninstalled = false; render(); } },
		standingCfg: () => { S.cfg.standing = !S.cfg.standing; cfg("standing", S.cfg.standing ? 1 : 0); render("keep"); },
		inKindCfg: () => { S.cfg.inKind = !S.cfg.inKind; cfg("inKind", S.cfg.inKind ? 1 : 0); render("keep"); },
		favorsCfg: (el) => { S.cfg.favorsWith = +el.dataset.v; cfg("favorsWith", S.cfg.favorsWith); render("keep"); },
		sceneCfg: (el) => { S.cfg.sceneMod = +el.dataset.v; cfg("sceneMod", S.cfg.sceneMod); render("keep"); },
		manualCfg: () => { S.cfg.manualScenes = !S.cfg.manualScenes; cfg("manualScenes", S.cfg.manualScenes ? 1 : 0); render("keep"); },
		testThane: (el) => { act("testThane", { v: +el.dataset.v }); },
		testCollect: () => act("testCollect"),
	};
	function commitRename(v) {
		const h = houseOf(U.house), i = $("renameIn");
		const name = v != null ? v : i ? i.value.trim() : "";
		U.renaming = false; escCapture(!!U.moving);
		if (h) {
			act("rename", { house: h.id, name });
			if (!IN_GAME) { if (!h.orig) h.orig = h.name; h.renamed = !!name && name !== h.orig; h.name = name || h.orig; }
			sound("itmnotepageturn");
		}
		render("keep");
	}
	// Moving someone: the other houses of the same hold to pick from
	function renderModal() {
		const m = $("modal");
		if (!m) return;
		if (U.giving) {
			const g = U.giving, opts = housesIn(g.hold).slice().sort((a, b) => (a.athome ? 1 : 0) - (b.athome ? 1 : 0) || a.name.localeCompare(b.name));
			let x = '<div class="dlg move"><h3>' + esc(tf("ui.people.title", { name: g.c.name })) + "</h3><p>" + esc(t("ui.people.pick")) + '</p><div class="mvlist">';
			x += opts.map((o) => '<button class="mvopt" data-act="giveTo" data-v="' + o.id + '"><span class="hic">' + ico(KIND[o.kind] || "house") + '</span><span class="t">' + esc(o.name) + '</span><span class="k">' +
				esc(t("ui.kind." + o.kind) + " · " + (o.athome === 0 ? t("ui.people.empty") : o.athome === 1 ? t("ui.livesOne") : tf("ui.lives", { count: o.athome }))) + "</span></button>").join("");
			if (!opts.length) x += '<div class="note">' + esc(t("ui.move.none")) + "</div>";
			x += '</div><div class="acts"><button class="btn" data-act="giveCancel">' + esc(t("ui.move.cancel")) + "</button></div></div>";
			m.innerHTML = x; m.className = "on"; escCapture(true);
			return;
		}
		const h = houseOf(U.house), r = h && U.moving ? h.res.find((x) => x.id === U.moving) : null;
		if (h && U.tenants && U.tenants.house === h.id) {
			const list = U.tenants.list, hl = hold(h.hold);
			let x = '<div class="dlg move"><h3>' + esc(tf("ui.tenant.title", { house: h.name })) + "</h3><p>" + esc(t("ui.tenant.s")) + '</p><div class="mvlist">';
			if (!list) x += '<div class="note" style="text-align:center">' + esc(t("ui.tenant.reading")) + "</div>";
			else if (!list.length) x += '<div class="note" style="text-align:center">' + esc(tf("ui.tenant.none", { hold: hl ? hl.title : "" })) + "</div>";
			else [4, 0, 1, 2, 3].forEach((kind) => {
				const part = list.filter((c) => c.kind === kind);
				if (!part.length) return;
				x += '<div class="mvhold">' + esc(t(["ui.tenant.out", "ui.tenant.homeless", "ui.tenant.inn", "ui.tenant.follower", "ui.tenant.orphan"][kind])) + "</div>";
				x += part.map((c) => '<button class="mvopt" data-act="tenantPick" data-v="' + c.id + '"><span class="hic">' + ico("people") + '</span><span class="t">' + esc(c.name) + '</span><span class="k">' +
					esc((c.c ? t("ui.childRole") + " · " : "") + (kind === 0 ? tf("ui.tenant.fromHouse", { house: c.from }) : c.from)) + "</span></button>").join("");
			});
			x += '</div><div class="acts"><button class="btn" data-act="tenantCancel">' + esc(t("ui.move.cancel")) + "</button></div></div>";
			m.innerHTML = x; m.className = "on"; escCapture(true);
			return;
		}
		if (!r) { m.className = ""; m.innerHTML = ""; escCapture(!!U.renaming); return; }
		// (only within their own hold, orphans too)
		const others = S.houses.filter((x) => x.id !== h.id && x.hold === h.hold)
			.sort((a, b) => (a.hold === h.hold ? 0 : 1) - (b.hold === h.hold ? 0 : 1) || a.hold - b.hold || a.name.localeCompare(b.name));
		let x = '<div class="dlg move"><h3>' + esc(tf("ui.move.title", { name: r.name })) + "</h3><p>" + esc(t("ui.move.s")) + '</p><div class="mvlist">';
		let last = null;
		others.forEach((o) => {
			if (o.hold !== last) { last = o.hold; const hl = hold(o.hold); x += '<div class="mvhold">' + esc(hl ? hl.title : "") + "</div>"; }
			x += '<button class="mvopt" data-act="moveTo" data-v="' + o.id + '"><span class="hic">' + ico(KIND[o.kind] || "house") + '</span><span class="t">' + esc(o.name) + '</span><span class="k">' + esc(t("ui.kind." + o.kind) + " · " + (o.athome === 1 ? t("ui.livesOne") : tf("ui.lives", { count: o.athome }))) + "</span></button>";
		});
		if (!others.length) x += '<div class="note">' + esc(t("ui.move.none")) + "</div>";
		x += '</div><div class="acts"><button class="btn" data-act="moveCancel">' + esc(t("ui.move.cancel")) + "</button></div></div>";
		m.innerHTML = x;
		m.className = "on";
		escCapture(true);
	}
	const HOLD = {
		forgive: () => { const h = houseOf(U.house); if (!h) return; act("forgive", { house: h.id }); h.arrears = 0; },
		evict: (el) => { const h = houseOf(U.house); if (!h) return; act("evict", { house: h.id, id: +el.dataset.v }); },
		evictAll: () => { const h = houseOf(U.house); if (h) act("evictAll", { house: h.id }); },
		uninstall: () => { act("uninstall", {}); if (!IN_GAME) { S.uninstalled = true; render(); } },
		buy: () => { const h = houseOf(U.house); if (!h) return; act("buy", { house: h.id }); if (!IN_GAME) { S.gold -= h.price; h.owned = true; render("keep"); } },
	};
	const HOLD_SOUND = { forgive: "itmgoldupsd", evict: "itmnoteclose", evictAll: "itmbookclosesd", buy: "itmgoldupsd" };

	let hoverKey = null;
	document.addEventListener("mouseover", (e) => {
		const el = e.target.closest && e.target.closest("[data-hover]");
		const key = el ? (el.dataset.act || "") + ":" + (el.dataset.v || "") : null;
		if (key && key !== hoverKey) sound("focus");
		hoverKey = key;
	});
	document.addEventListener("click", (e) => {
		const el = e.target.closest("[data-act]");
		if (!el) return;
		const f = H[el.dataset.act];
		if (f) { e.preventDefault(); f(el, e); }
	});
	document.addEventListener("mousedown", () => { U.pressing = true; U.pressAt = Date.now(); }, true);
	window.addEventListener("mouseup", () => {
		U.pressing = false;
		if (U.drawAfter) { U.drawAfter = false; setTimeout(() => { if (!U.pressing && S) render("keep"); }, 0); }
	}, true);
	let holdT = null, holdEl = null;
	document.addEventListener("mousedown", (e) => {
		const el = e.target.closest("[data-hold]");
		if (!el) return;
		holdEl = el; el.classList.add("holding"); sound("uimenufocus");
		holdT = setTimeout(() => { el.classList.remove("holding"); sound(HOLD_SOUND[el.dataset.hold] || "ok"); HOLD[el.dataset.hold](el); holdEl = null; render("keep"); }, 1100);
	});
	document.addEventListener("mouseup", () => { if (holdEl) { holdEl.classList.remove("holding"); clearTimeout(holdT); holdEl = null; } });

	// the tax slider: shown as it moves, sent when let go
	document.addEventListener("input", (e) => {
		const el = e.target;
		if (el.id !== "taxr") return;
		const h = houseOf(U.house); if (!h) return;
		U.drag = +el.value;
		paintTax(h, U.drag);
	});
	document.addEventListener("change", (e) => { if (e.target.id === "taxr") { setTax(+e.target.value); sound("itmgolddownsd"); } });

	document.addEventListener("input", (e) => {
		if (e.target && e.target.id === "findIn") {
			const pos = e.target.selectionStart;
			U.query = e.target.value;
			render("keep");
			const i = $("findIn");
			if (i) { i.focus(); try { i.setSelectionRange(pos, pos); } catch (er) { /* (fine) */ } }
		}
	});
	document.addEventListener("keydown", (e) => {
		if (S && S.cfg.binding) {  // (binding: the key pressed, as the game numbers it; Esc stops)
			e.preventDefault();
			const code = e.code === "Escape" ? 1 : (DIK[e.code] || 0);
			if (code) { act("bindKey", { code }); S.cfg.binding = false; escCapture(false); render("keep"); }
			return;
		}
		if (e.target && e.target.id === "findIn") {
			if (e.key === "Escape") { if (U.query) { U.query = ""; render("keep"); } e.target.blur(); e.preventDefault(); }
			return;  // (typing: no shortcuts)
		}
		if (e.target && e.target.id === "renameIn") {
			if (e.key === "Enter") { commitRename(); e.preventDefault(); }
			else if (e.key === "Escape") { U.renaming = false; escCapture(!!U.moving); render("keep"); e.preventDefault(); }
			return;  // (typing: no shortcuts)
		}
		if (e.key === "Escape" && (U.moving || U.tenants || U.giving)) { U.moving = null; U.tenants = null; U.giving = null; renderModal(); e.preventDefault(); return; }
		if (e.target.type === "range" && /^Arrow/.test(e.key)) return;
		if (e.key === "Backspace" && U.house) { goTo(U.where); e.preventDefault(); return; }
		if (IN_GAME && !e.repeat && S && S.cfg.key && DIK[e.code] === S.cfg.key && (U.keyArmed || Date.now() - (U.openedAt || 0) > 600)) send("ui", { close: 1 });
	});
	window.addEventListener("keyup", (e) => { if (S && S.cfg.key && DIK[e.code] === S.cfg.key) U.keyArmed = true; });

	// ------------------------------------------------------------ scale to the window
	// the Size setting: the rolls drawn bigger or smaller, laid out on a stage that much smaller or bigger, so they still
	// fill their part of the screen; Text size: every font (the CSS sizes are calc(N * var(--fs)))
	// the mouse wheel, faster (or slower) by Settings' Scroll speed: the nearest box that scrolls takes it
	document.addEventListener("wheel", (e) => {
		const k = (S && S.cfg && +S.cfg.scrollSpeed ? +S.cfg.scrollSpeed : 200) / 100;
		if (k === 1 || e.ctrlKey || (e.target && e.target.type === "range")) return;
		let el = e.target;
		for (; el && el !== document.body; el = el.parentElement) {
			const st = getComputedStyle(el);
			if (/(auto|scroll)/.test(st.overflowY) && el.scrollHeight > el.clientHeight + 1) break;
		}
		if (!el || el === document.body) el = document.scrollingElement;
		if (!el) return;
		const line = e.deltaMode === 1 ? 40 : e.deltaMode === 2 ? el.clientHeight : 1;
		e.preventDefault();
		el.scrollTop += e.deltaY * line * k;
	}, { passive: false });
	const uiSize = () => Math.min(1.3, Math.max(0.7, S && S.cfg ? (+S.cfg.uiScale || 90) / 100 : 0.9));
	const fontSize = () => Math.min(1.5, Math.max(0.6, S && S.cfg ? (+S.cfg.fontScale || 80) / 100 : 0.8));
	let fitted = "";
	function fit() {
		const u = uiSize(), k = Math.min(window.innerWidth / 1920, window.innerHeight / 1080) * u, st = $("stage");
		fitted = u + "/" + fontSize();
		document.documentElement.style.setProperty("--fs", fontSize());
		st.style.setProperty("--k", k);
		st.style.width = 1920 / u + "px";
		st.style.height = 1080 / u + "px";
		st.style.left = Math.max(0, (window.innerWidth - (1920 / u) * k) / 2) + "px";
		st.style.top = Math.max(0, (window.innerHeight - (1080 / u) * k) / 2) + "px";
		const cv = $("motes"); cv.width = window.innerWidth; cv.height = window.innerHeight;
	}
	window.addEventListener("resize", fit);

	// ------------------------------------------------------------ dust in the lamplight
	const MOTES = [];
	for (let i = 0; i < 34; i++) MOTES.push({ x: Math.random(), y: Math.random(), vx: (Math.random() - 0.5) * 0.00008, vy: -0.00002 - Math.random() * 0.00005, r: 0.5 + Math.random() * 1.4, ph: Math.random() * 6.3, a: 0.15 + Math.random() * 0.35 });
	let motT = 0;
	function motes(ts) {
		requestAnimationFrame(motes);
		if (!U.open || document.hidden) return;
		const cv = $("motes"), x = cv.getContext("2d"), W = cv.width, Hh = cv.height, dt = Math.min(50, ts - (motT || ts));
		motT = ts;
		x.clearRect(0, 0, W, Hh);
		for (const p of MOTES) {
			p.x += p.vx * dt; p.y += p.vy * dt; p.ph += dt * 0.001;
			if (p.y < -0.02) { p.y = 1.02; p.x = Math.random(); }
			if (p.x < -0.02) p.x = 1.02; if (p.x > 1.02) p.x = -0.02;
			const light = Math.max(0, 1 - Math.hypot(p.x - 0.7, p.y - 0.05) * 1.1);
			x.fillStyle = "rgba(255,214,150," + (p.a * (0.35 + light) * (0.7 + 0.3 * Math.sin(p.ph))).toFixed(3) + ")";
			x.beginPath(); x.arc(p.x * W, p.y * Hh, p.r, 0, 6.3); x.fill();
		}
	}

	// ------------------------------------------------------------ from the plugin
	window.tlState = function (json) {
		let n;
		try { n = typeof json === "string" ? JSON.parse(json) : json; } catch (e) { console.error("tlState: " + e); return; }
		const first = !S;
		const wasBinding = S && S.cfg.binding;
		S = n;
		if (fitted !== uiSize() + "/" + fontSize()) fit();
		if (wasBinding && !S.cfg.binding) { escCapture(false); toast(tf("ui.keyBound", { key: S.cfg.key > 0 ? S.cfg.keyName : t("ui.set.unbound") })); }
		if (U.drag != null || (!first && U.pressing && Date.now() - U.pressAt < 2000)) { U.drawAfter = true; return; }
		if (!first && U.house && Date.now() < (U.quietUntil || 0)) { renderSpine(); return; }  // (a tax just set: shown already)
		if (!first && U.leaf === "people" && typeof U.where === "number" && !U.house) askPeople(U.where);
		render(first ? undefined : "keep");
	};
	window.tlFocus = function (json) {
		let f; try { f = typeof json === "string" ? JSON.parse(json) : json; } catch (e) { return; }
		if (f.house) { const h = houseOf(f.house); if (h) { U.where = h.hold; U.house = h.id; } }
		else if (f.hold >= 0) { U.where = f.hold; U.house = null; }
		U.drag = null;
		render();
	};
	window.tlLang = function (json) {
		try { LANG = JSON.parse(json) || {}; } catch (e) { LANG = {}; }
		// the page's language: its fonts (Chinese, Japanese, Korean from Windows; Cyrillic shipped) and no capitals spacing
		document.documentElement.lang = (LANG["language.code"] || "en").toLowerCase();
		if (S) render("keep");
	};
	window.tlOpen = function (on) {
		U.open = on === "1" || on === 1 || on === true;
		U.openedAt = Date.now(); U.keyArmed = false;
		document.body.classList.toggle("open", U.open);
		if (U.open) { fit(); if (S) render(); }
		else { U.drag = null; escCapture(false); }
	};
	window.tlTenants = function (json) {
		let v; try { v = JSON.parse(json); } catch (e) { return; }
		if (U.tenants && U.tenants.house === v.house) { U.tenants.list = v.list || []; renderModal(); }
	};
	window.tlPeople = function (json) {
		let v; try { v = JSON.parse(json); } catch (e) { return; }
		if (U.people && U.people.hold === v.hold) { U.people.list = v.list || []; if (U.leaf === "people" && U.where === v.hold && !U.house) render("keep"); }
	};
	window.tlToast = function (json) { let v; try { v = JSON.parse(json); } catch (e) { v = { text: json }; } toast(v.text, v.kind); if (v.sound) sound(v.sound); };

	fit();
	requestAnimationFrame(motes);
	if (ML && ML.on) { ML.on("tlState", window.tlState); ML.on("tlLang", window.tlLang); ML.on("tlOpen", window.tlOpen); ML.on("tlFocus", window.tlFocus); ML.on("tlToast", window.tlToast); ML.on("tlTenants", window.tlTenants); }
	if (IN_GAME) send("ui", { ready: 1 });
	else if (window.tlMockState) { window.tlState(window.tlMockState()); window.tlOpen("1"); }
	if (ML) ML.send("__prepaint", "1");
})();
