Hearthlord
Copyright (C) 2026 evodube

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License (LICENSE.txt,
beside this file) for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see
<https://www.gnu.org/licenses/>.

The fonts and libraries Hearthlord uses keep their own copyrights and licenses: see Licenses\THIRD-PARTY-NOTICES.txt.

Hearthlord - be the landlord of the holds where you're Thane (SE 1.5.97, AE 1.6 and 1.7)
=========================================================================================

Needs: SKSE64, Address Library for SKSE Plugins.
Optional: Magelight UI (the Tenants ledger), SKSE Menu Framework (in-game pages and settings), Hearthhub (one key for
all of the Hearth mods), OStim Standalone or SexLab (sexual favors).
Enable Hearthlord.esp.

Press F6 anywhere: your Tenants ledger opens, as you left it. Every hold you're Thane of is down the left side; each
hold has its Houses, the Homeless, Other homes, the Jarl's Standing and your Account. With Hearthhub installed, open
Tenants from Hearthhub instead. Without Magelight UI, everything is in SKSE Menu Framework > Hearthlord.

Taxes
  Set each house's weekly tax (or a whole hold's at once). A household pays what it can on tax day (Loredas by
  default); what it can't pay is written down as owed. The Jarl keeps 75% of a house's taxes until you buy the house
  from them; once it's yours, you keep 75%. Four weeks behind and the grown-ups go to jail for 3 days (someone on a
  quest or following you pays a fine instead). Children earn nothing and are never jailed or fined.

Tenants
  Kick out: they live on their town's streets, up to 4 an inn at night. Let them back in when you like, or have them
  pay their way home. Move: to another house in the same hold; they keep their days and come home there at night.
  Homeless: those of a hold with no house of their own (kicked out, on the streets, lodging at the inn) and its
  adoptable orphans; give any of them a house. Inns are taxed and bought like shops; their keepers and staff are
  protected by the Jarl. Rename any house.

Followers and other mods' homes
  A tenant you recruit follows you day and night, and goes home when you let them go. Someone you moved or kicked out
  whom another mod gives a home (a follower framework's set home, a spouse mod): Hand over on their card, and
  Hearthlord stays out of it till you Take back.

Standing
  Households' moods, the towns' opinion and the Jarl's standing follow what you do. A pleased Jarl takes a smaller
  share and sends gifts; an angry one takes more, warns you, and can take away your right to tax. A new Jarl (the
  civil war) starts over.

Sexual favors (optional)
  With OStim Standalone (or SexLab), an overdue tenant can pay in other ways, in person: talk to them. They follow you
  to a spot of your choosing. A jailed tenant can be bought out the same way. With women, men or both, or off
  (Settings). Never children.

A mod that makes you Thane its own way: set ThaneByHousecarl=1 in the INI to count a hold's housecarl given to you.
Settings: in Tenants (Settings, on the left), SKSE Menu Framework > Hearthlord, or Data\SKSE\Plugins\Hearthlord.ini.
Translations: Data\SKSE\Plugins\Hearthlord\Translations\english.txt; copy it as your language (russian.txt,
japanese.txt, chinese.txt...), translate after each "=", save as UTF-8.
Uninstalling: Settings > Prepare to uninstall first (everyone goes home, every house is handed back), save, then
remove the mod.
Hearthlord.log (Documents\My Games\Skyrim Special Edition\SKSE) says what it found and did.

By evodube - https://ko-fi.com/evodube - The Hearth & Wasteland on Discord: https://discord.com/invite/vCEZ86h9SA
