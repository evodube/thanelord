# Thane Lord

A Skyrim Special Edition mod: being Thane makes you the hold's landlord. Look at the door of a house in a hold where you're Thane and press a key: you see who lives there, set the house's weekly tax, and can kick people out onto the streets (and let them back in).

Works with SE 1.5.97, AE 1.6.x and 1.7.x (Steam and GOG) from one DLL. Changes no vanilla record or script.

## In game

- **The key** (F6 by default; Bind / Unbind in Settings): Tenants open wherever you are. At a house's door (in reach, under the crosshair), at that house's page; inside a house, its own way out works too. At any other door (an inn, a castle, a house in a hold that isn't yours), Tenants open as you left them with a word on why not that door. Anywhere else, Tenants as you left them.
- **Hearthhub**: with Hearthhub installed, Thane Lord joins its launcher as "Tenants" (Hearthhub's key, F3 by default). While it's in the launcher Thane Lord's own key is off; picked from the launcher it does what the key does (at a house's door, that house; anywhere else, Tenants). Take it out of the launcher in Hearthhub's settings and F6 works again.
- **Which houses**: every home, shop and farm in a hold where you're Thane that someone lives in. Not inns, castles and palaces, temples, barracks, jails, guild halls, or your own homes. Not your hold yet? Tenants tell you whose Thane you'd need to be.
- **Who lives there**: whoever owns the house (an NPC, or a family's faction), and whoever the game places there. Each grown-up earns toward the household's taxes by what they wear (their outfit's worth), and more if they keep a shop; children earn nothing.
- **Taxes**: set each house's weekly tax with a slider (0 to 300 gold by default), or tax every house in the hold at once. Tenants show what the household can pay against it.
- **The Jarl's share and buying houses**: until you buy a house, the Jarl keeps 75% of its taxes (JarlShare in the INI, or Settings) and you get the rest. Buy it on its page in Tenants (a home 2000 gold, a farm 3000, a shop 3500, plus 25 gold for each gold a week the household can pay; BuyPrice scales it) and it turns around: the Jarl keeps 25% (OwnedJarlShare) and you keep 75%.
- **Debts: jail or a fine**: a household that ends 4 tax days in a row owing something (JailWeeks) has its grown-ups taken to the hold's jail (the Jarl's crime faction's jail) for 3 days (JailDays), the debt served; then they go home. The children stay home. If any of the grown-ups is on a quest (a quest with an objective showing) or following you, or the hold has no jail, nobody is taken: the household pays what it owes and a fine (FinePercent, 50% of the debt) instead, so no quest breaks. **Let out** on their card lets them go early.
- **Tax day** is every Loredas from 8 in the morning (any day can be chosen). Every taxed house in a hold where you're Thane pays: as much as it can, the gold straight into your purse ("Taxes from Whiterun: 140 gold (2 households behind)."). Slept or travelled through tax days are collected at once, up to four weeks.
- **Can't pay**: what a household can't pay is written down as owed, and paid off from what they have left over in later weeks. You can **forgive** the debt, or **kick them out**.
- **Kicking someone out**: they leave the house and live on the streets of their town, homeless, round the town's centre (sitting, eating, wandering, talking) until you **let them back in**; then they go home. Children can be kicked out too (on their own, or with the household). Nobody following you can be, nor anyone or in a quest you're on (one with an objective in your journal). Up to 64 people can be homeless at once.
- **Going home again**: talk to a grown-up you kicked out, out on the street (a child has no lines: let them back in from Tenants). If their household owed anything, "Pay me <price> gold and you can go home." has them pay you double (double what the household owes, or double its weekly tax if that's more; at least 10 gold): the gold is yours, the debt is cleared and they go home. Kicked out owing nothing, that line isn't offered. With OStim Standalone and sexual favors on, "You can earn your way back home in other ways." has them follow you to a spot, the same way, and the scene there takes them home once it's over. Tenants show how each one gets home on their card.
- **Moving house**: **Move** on anyone's card in Tenants (at home or kicked out, grown-up or child) lists the other houses in the same hold (nobody moves to another hold): pick one and they live there from then on (the homeless sandbox, round a spot inside the new house) and pay its taxes. **Send home** puts them back in their own house. Kicked out of the new house, they're homeless in its town; let back in, they go back to the new house.
- **Renaming**: **Rename** by a house's name in Tenants. The new name shows in Tenants and in the game (its doors, "Entering ..."); **Its own name** puts the old one back. Kept in the co-save.
- **Overdue and sexual favors** (with OStim Standalone installed; switchable in Settings): a household that owes back taxes shows as **Overdue** in Tenants. Talk to one of its grown-ups in person and the line "You can pay your taxes in other ways." is there. They answer ("If it settles what we owe... all right. Lead the way.") and follow you, so you can pick the spot. Talk to them again: "I think this spot is good enough." holds them still where they stand and the OStim scene starts there (OStim's own checks first); "Never mind. Go on your way." sends them off. With **Pick the scenes yourself** on (the default), OStim's auto mode is off for it, so you choose each scene with OStim's navigation. Once it's over, what they owe is forgiven and the next tax day is paid ("Paid in favors" in Tenants). Never offered to children, those kicked out, or anyone not overdue. No OStim scene can ever involve a child: every line carries an IsChild == 0 condition in the plugin, the DLL never puts a child in the factions the lines check, and the scene itself is refused in the DLL for a child (the actor's own flag and its race's child flag), before OStim is ever asked.
- **No longer Thane** (the civil war gave the hold to the other side's Jarl): its houses stop paying until the new Jarl names you Thane too. Those you kicked out stay out.

## Tenants

With **Magelight UI** installed, Tenants is a page in the Dear Diary style (as Hearthsworn's ledger wears it: near-black pages in a bronze frame, warm peach text in Barlow Condensed, capitals on labels, the chosen thing in dark red): your holds down the spine, a hold's houses as cards (tax, what they can pay, who's behind, who's out), a house's page (tax slider, what's owed and Forgive, who lives there with Kick out / Let back in), the account of every tax day, and Settings.

Without Magelight UI, the key gives a word in the corner (who lives there, the tax, what they owe), and everything is in **SKSE Menu Framework > Thane Lord > Holdings** (and **Settings**).

## Builds

Every push compiles the DLL. A commit message with `[dist]` (or running the workflow by hand) publishes a package for testing, with the testing tools (Make me Thane of every hold, Tax day now) on the Settings pages; `[nexus]` (or ticking "Nexus release" when running it by hand) publishes a Nexus release without them (`src/BuildFlags.h`, `TL_TESTING`). The `dist` branch's BUILD.txt says which.

## Files

- `ThaneLord.esp`: generated by `tools/make_esp.py` (ESL-flagged, no scripts): the homeless quest, its sandbox package, the evicted faction, the keyword linking someone kicked out to their street, and the pay-in-kind line (its topic, a goodbye answer, and TLOverdueFaction, which the DLL keeps overdue tenants in so the line shows only to them). The line and its answer are silent until voice files are added. Also writes `SEQ/ThaneLord.seq` (the homeless quest is start-game enabled and has dialogue: without the SEQ file its lines never show) and `src/EspIds.h`. CI fails if they're out of date.
- `src/`: the SKSE plugin (CommonLibSSE-NG). `Houses.cpp` is the mod (houses, residents, taxes, kicking out, the co-save); `Holds.cpp` where you're Thane (the game's own flags, as Thane Stipend reads them); `WebUi.cpp` the Magelight page's side; `Menu.cpp` the SKSE Menu Framework pages; `Config.cpp` `ThaneLord.ini`.
- `assets/magelight/ThaneLord/views/ledger/`: the Tenants page. Open `index.html` in a browser to see it with sample data (`mock.js`); the fonts go in `Data/Magelight/ThaneLord/fonts` (CI copies them from `assets/fonts`).
- Requirements: SKSE, Address Library. Optional: Hearthhub (one key for all the menus), Magelight UI (Tenants), SKSE Menu Framework (the menu pages; without it, settings are in `ThaneLord.ini`), OStim Standalone 7.4d or newer (paying in kind; `src/InKind.cpp` calls its Papyrus API as Frustrated Wives does, NoAutoMode included, and hears `ostim_thread_end` for the player's thread).

## Translations

Every word the DLL shows is in `translations/english.txt` (UTF-8, `key = value`; the file explains how to translate it). Tenants page's English is the `EN` table in `ledger.js` (keys `ui.*`): a translation file can carry those keys too.

## License

GPL-3.0 (LICENSE.txt). Fonts: Barlow Condensed, Cormorant Garamond and Inter (SIL OFL, `assets/fonts`).
