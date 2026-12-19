# Better Looting

An improved version of [QuickLoot IE LE](https://github.com/Mhacks79/QuickLoot-LE) by Mhacks79 for
**Skyrim Legendary Edition** (TESV 1.9.32.0.8, SKSE 1.7.3). Better Looting also adds the object
highlight of *Highlight Objects* and the lootable-corpse highlight of *Highlight Lootable Corpses*,
rebuilt for Skyrim LE, and a full MCM.

Look at a chest, a barrel or a body and its contents show up in a small window next to the crosshair.
Take one item, take everything, use or equip it, or open the container the usual way, without going through
the inventory screen. Hold a key to light up nearby loot and lootable corpses.

> Status: **v0.18**. Early versions are tested by one person; expect rough edges. See [CHANGES.md](CHANGES.md).

## Features

- Loot window for containers and corpses, with item icons, stolen / read / enchanted markers, value, weight and
  value-per-weight columns, and your carried weight.
- Two looks: **QuickLoot Redesigned** (default) and the original **QuickLoot IE** window. Switch in the MCM.
- Take, take only one, take all, use / equip, search (open the container). Every action has a remappable key
  and modifier for keyboard and mouse, and a remappable button and modifier for the **gamepad**, with the right
  icons in the button bar.
- Sorting by category and by name, value, weight or value per weight.
- **Highlight** of the object under the crosshair, with a colored glow (5 colors, 5 intensity steps, or the Classic
  original look), one color per kind of object (34 categories, each can be Off), and red for what would be stealing.
  The same colors are used by the area scan and by auto-loot.
- **Area scan**: hold a key (or a gamepad button) to light up nearby objects and **lootable corpses**. Works even if
  the crosshair highlight is off.
- **Lootable corpses**: optional filters (quest items, keys, enchanted gear, books, consumables, minimum value), an
  optional always-on highlight, and the list of corpses you already searched is saved with your game.
- **Auto-loot** (pick up by radius): when you pick something up from the ground, it picks up the rest of its category
  nearby, nearest first, following your rules (30 item types, limits, name filters, forbid lists). It only reacts to what you
  pick up: no scanning and no loop. It never takes what is owned by someone and pauses in combat. See below.
- **Two loot window modes:** Standard, and **Passive**, where the window is shown but E, C and R keep doing what the game does
  (skinning, harvesting, mods that use the corpse) until you select the menu with Alt + E or the mouse wheel.
- The window stays open while you are near the target, even if the mouse moves the crosshair off it.
- Works with **Better Third Person Selection**: its selection widget hides while the loot window answers, and the mouse wheel is
  left to it when it uses the wheel to cycle objects.
- Full MCM (SkyUI) in English and Portuguese; options are saved in `BetterLooting.ini`.
- No Papyrus polling: the highlight and use/equip call the game's native functions from the plugin.

## Requirements

- Skyrim Legendary Edition 1.9.32.0.8
- [SKSE](https://skse.silverlock.org/) 1.7.3
- [SkyUI](https://www.nexusmods.com/skyrim/mods/3863) (for the MCM)
- **Disable Quick Loot 1.1f** (`QuickLoot.dll`, `QuickLoot.ini`, `LootMenu.swf`) and any other loot plugin:
  they compete for the same menu.

## Installation

Install the release archive with your mod manager. It contains:

- `Data/SKSE/Plugins/BetterLooting.dll`, `BetterLooting.ini` and `BetterLooting_AutoLoot.ini`
- `Data/BetterLooting.esp` (keep it **enabled**: it holds the MCM quest and the glow shaders) and `Data/SEQ/BetterLooting.seq`
- `Data/Scripts/BetterLootingNative.pex`, `BetterLootingMCM.pex`
- `Data/Interface/LootMenuRedesigned.swf`, `LootMenuIE.swf`
- `Data/Textures/Effects/Gradients/BetterLooting_*.dds` (glow colors and intensities)

Check `Documents/My Games/Skyrim/SKSE/BetterLooting.log`: it should say that the Papyrus functions were registered,
that the shaders and the textures were found, and the loot window functions level.

## Default controls (loot window open)

| Action | Keyboard / mouse | Gamepad |
|---|---|---|
| Take | E | A |
| Take only one | Alt+E | (none) |
| Use / equip | Shift+E | Y |
| Equip in the right hand | Shift + left mouse button | RB + Y |
| Equip in the left hand | Shift + right mouse button | LB + Y |
| Take all | C | X |
| Search (open the container) | R | Back |
| Scroll the list | mouse wheel / zoom keys | D-pad |
| Area scan (loot window closed) | hold E for 500 ms | hold A for 500 ms |
| Select the menu (passive mode only) | Alt + E, or the mouse wheel | LB + A |

All of the above, except scrolling, can be changed in the MCM (page **Keys**): each action has a key and a modifier
(none, Shift, Ctrl, Alt) for keyboard and mouse, and a button and a modifier (none, LB, RB, LT, RT) for the gamepad.
With the window open, the game does nothing else with a key or button that is bound to an action, and its own Activate
and Ready Weapon keys and buttons do nothing on their own. Holding the Ready Weapon key for 2 seconds (window closed)
turns the loot window on or off.

Use / equip: armor and clothes are equipped; potions, food and ingredients are consumed; scrolls and ammo are equipped
(ammo is taken whole); books are taken and then used, which is **experimental** (if a book is only taken, tell me).
One-handed weapons go to the hand you choose, two-handed weapons use either. Other items are only taken. If your hands
come out swapped, swap `iEquipSlotIdRight` and `iEquipSlotIdLeft` in the INI.

## Auto-loot (pick up by radius)

On by default, and it works all the time ("Always on"). Pick something up from the ground and, within the radius (300 by
default), it picks up the other loose objects of the **same category**, nearest first, up to 20 per pick-up. Nothing runs
until you pick something up.

- **What it touches:** loose objects, flora (it harvests them) and, optionally, ore veins (you need a pickaxe equipped).
  **Never** corpses, containers, doors, levers or anything owned by someone (that would be stealing). Nothing happens in
  combat or with the loot window answering.
- **How it decides:** the forbid lists always win; a match in the allow lists is always picked up; otherwise the type must
  have **Pick** on and every limit of the type (value, value per weight, armor rating, damage) must be met.
- **30 types:** one-handed and two-handed weapons, bows, staves, ammo, heavy and light armor, clothing, shields, jewelry,
  potions, poisons, food, ingredients, scrolls, spell tomes, skill books, other books, keys, empty and filled soul gems, gems,
  ingots, loose ore, lockpicks, gold, torches, other misc items, flora, ore veins.
- **Defaults:** every type picks up, except spell tomes, other books and ore veins (opening a book interrupts the game and
  mining needs a pickaxe); skill books are on.
- **Modes:** "Always on" (default). With it off, auto-loot only works while you hold a key or button (E / A by default) or
  after a toggle key, which can stay on for 1 to 30 minutes and then switches itself off.
- **No glow of its own.** Glow colors belong to the Highlight page. If you want the same gesture to light things up and pick
  them up, give the area scan key and the auto-loot hold key the same key.
- **Rules file:** `BetterLooting_AutoLoot.ini` holds the per-type values (the MCM edits them) and the lists you edit by hand:
  name filters (`exact:`, `contains:`, `starts:`, `ends:`), form filters (`Plugin.esp|0x...`), and forbid lists for forms,
  names and activators (flora and ore veins).
- **If it picks nothing up:** turn **Pick up** on for the type, stand within the radius, out of combat. With `bHLDebug=1` in
  `BetterLooting.ini`, `BetterLooting.log` shows what it saw and why it skipped each object.
- **Not included:** a classified storage (everything goes into your inventory) and emptying corpses or containers.

## Loot window modes

- **Standard** (default): the window answers as soon as it appears.
- **Passive**: the window is shown, but nothing is taken from the game. E, C and R do what the game does, which keeps mods
  that act on corpses (Hunterborn, Hunting in Skyrim, carrying or skinning mods) working. To use the menu, **select** it:
  the key chord of the Controls page (Alt + E by default; LB + A on the gamepad) or the mouse wheel. The button bar then
  appears and every key works as in Standard mode. It goes back to passive when you look at another target or the window
  closes. If Better Third Person Selection uses the mouse wheel, the wheel is left to it and only the chord selects the menu.
- **Stays open near the target** (both modes): if the mouse moves the crosshair off the target, the window stays while you
  are within 250 units of it, and closes when you walk away or look at something else you can interact with.

## Better Third Person Selection

Install both. The BTPS widget hides while the loot window answers and shows again afterwards (the call is protected: if the
LE version has a different API, the integration turns itself off). The mouse wheel is left to the BTPS when it uses it.

## KHA-OS edition (no MCM)

There is a second build of the same plugin that uses the **KHA-OS** menu instead of the SkyUI MCM. It has no Papyrus scripts and
no MCM quest: the ESP only holds the glow shaders. Open KHA-OS in game and choose **Better Looting**: the page has the same five
tabs (General, Controls, Highlight, Auto-loot, Corpses), the same texts (English, with Portuguese as an option) and writes to the
same INI files. Without KHA-OS you still edit the INI files.

- It is built by its own workflow, `.github/workflows/build-khaos.yml`, which produces the artifact `BetterLooting-KHAOS-instalacao`.
  The normal workflow (`build.yml`, MCM edition) is unchanged.
- It needs the Dear ImGui sources: upload `ThirdParty_imgui.zip` to the repository (the workflow unpacks it).
- Install only one of the two editions: they share the file name `BetterLooting.dll`.
- The page is tested only by compiling; if it ever fails three times it turns itself off and the game goes on.

## Configuration

Everything is in the MCM (**Better Looting**) and in `BetterLooting.ini` and `BetterLooting_AutoLoot.ini`, which the MCM
writes to. The menu is in English; Portuguese is optional (page General), never both at once. Five pages:

- **General**: language, look, which controls the Controls page shows, behavior, sorting, and the window (size,
  position, opacity, columns and icons).
- **Controls**: all keys, buttons and modifiers, for the keyboard and mouse or for the gamepad. By default it shows the
  device you used last (changeable in General).
- **Highlight**: a master switch for the whole module (off = no glow and no work), the crosshair highlight, the area scan, and the glow color of every category (Off, Classic, Gold, White,
  Green, Cyan, Red). Doors, containers, activators and furniture are Classic by default.
- **Auto-loot**: the switch, radius, number of items and rules by group (pick up, limits).
- **Corpses**: corpse glow, distance, searched corpses, always-on highlight and loot filters.

The names of the pages change language when you close and reopen the menu.

## Objectives

Done in this version: auto-loot with per-type rules, thresholds, name and form filters and forbid lists.
Done before: full gamepad support with icons, filters for lootable corpses, an always-on corpse highlight, the
searched-corpses list saved with the game, and use for books and scrolls.

Next:

- **Phase 3**: survival (EatingSleepingDrinking) and the activation animations patch, integrated into the same plugin.
- Confirm that books are read when used from the loot window, and improve it if not.
- Auto-loot: classified storage.
- Optional KHA-OS settings page, as in QuickLoot IE LE.
- Fill in the remaining authors in `NOTICE.md` before a public release.

Known limitations: with the **Redesigned** look, a short list can show fewer rows than expected (the original look does
not do this); it comes from that movie, which has no source.

## What differs from QuickLoot IE LE

Better Looting needs SkyUI and an ESP (for the MCM and the highlight), which QuickLoot IE LE avoids on purpose.
Better Looting is built on the code base of Quick Loot 1.1f and speaks QuickLoot IE's window protocol; see
[NOTICE.md](NOTICE.md). Visibility conditions and exclusions are not implemented.

## Building from source

Releases are built by GitHub Actions (`.github/workflows/build.yml`), Win32 / Release / v143:

1. Put the Quick Loot 1.1f source archive (`Quick_Loot_1_1f_Source_Files__for_modders_-73096-1-1f.7z`) in `third_party/`.
2. Push. The workflow extracts it, compiles libSkyrim and the plugin, compiles the Papyrus scripts with Caprica
   and builds the installation package (artifact `BetterLooting-instalacao`).

`tools/make_esp.py` generates `BetterLooting.esp`, the `.seq` file and the glow textures.

## Repository layout

- `betterlooting/` C++ source and Visual Studio project
- `papyrus/` scripts (`src`) and the stubs used only to compile them
- `tools/make_esp.py` ESP, SEQ and texture generator
- `dist/Data/` files that go in the package (looks, INI, ESP, SEQ, textures)
- `third_party/` the Quick Loot 1.1f source archive used to build

## License

GPL-3.0-or-later with the Modding Exception and the GPL-3.0 Linking Exception, as QuickLoot IE and QuickLoot IE LE.
See [LICENSE](LICENSE), [EXCEPTIONS.md](EXCEPTIONS.md), [MIT](MIT) and [NOTICE.md](NOTICE.md).

## Credits

QuickLoot IE LE by Mhacks79; QuickLoot IE by Miss Corruption and contributors; QuickLootEE by ilian53; QuickLootRE by
ryan-rsm-mckenzie; Quick Loot 1.1f for LE and libSkyrim; QuickLoot Redesigned; Highlight Objects - EdgeLight Edition;
Highlight Lootable Corpses by AmazingBuff; SKSE and SkyUI teams. Developed with AI assistance (Claude).
