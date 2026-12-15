# Changes

Better Looting is an improved version of QuickLoot IE LE (see [NOTICE.md](NOTICE.md)). This file lists what
it adds or changes, newest first.

## 0.17

- **Passive loot window mode** (`iLootMode=1`, MCM > General): the window is shown but the keys keep their game functions
  (Hunterborn, Hunting in Skyrim, mods that use corpses) until you select the menu with a key chord (Alt + E by default, LB + A
  on the gamepad) or the mouse wheel. The button bar appears when the menu is selected; before that a hint is shown.
- **The window stays open near the target**: a small mouse movement no longer closes it. It closes when you walk away
  (`iKeepOpenDistance`) or look at something else you can interact with. The same target keeps its selection.
- **Auto-loot redesigned as "pick up by radius"**: when you pick up an item, it picks up the rest of its category nearby
  (nearest first). No scanning, no loop, and no glow of its own (colors stay in the Highlight page). It is now on by default
  ("Always on"); the hold and toggle modes remain as ways to arm it. `iALGlowRadius` and the `Glow` rules are gone.
- **Better Third Person Selection compatibility**: its widget hides while the loot window answers, and the mouse wheel is left
  to it when it cycles objects with the wheel.

## 0.16.2

- Loot window hidden while still aiming at the target: if the window is open but hidden, nothing pauses the game and the
  crosshair is still on the same target, it is shown again (checked 10 times a second). Before, it only came back after
  walking away and looking again.
- With `bHLDebug=1` the log records every crosshair event (target, whether it can open, open and visible state), to find what
  hides the window.

## 0.16

- **Fix: "take one at a time" without pressing a modifier.** Modifier keys (Shift, Ctrl, Alt) were followed through input events,
  and a missed key release (typically after Alt+Tab) left Alt "stuck", so E took a single item. The real keyboard state is read
  now, and gamepad modifiers are forgotten while the loot window is closed.
- **Auto-loot:** the toggle key can switch it on for a time (`iALTimedMinutes`, 0 to 30 minutes); it picks up to 10 items per pass
  by default (up to 50) nearest first; the hold key works every 0.2 s; classification is cached per object kind and names are only
  prepared when a list needs them; `bHLDebug=1` logs the time of each pass.
- **Highlight module switch** in the MCM and in the INI (`bHLModule`): off means no glow and no work.

## 0.15.2

- New defaults for auto-loot: it works while you hold E (A on the gamepad), together with the area scan, which now also
  has A on the gamepad; hold time 500 ms. Auto-loot stays off until turned on in the MCM.
- Every type picks up by default, except spell tomes, other books and ore veins (skill books are on); the auto-loot glow is off
  for all types.

## 0.15.1

- Auto-loot diagnosis: with `bHLDebug=1` the log says why auto-loot is stopped (off, no activation mode, in combat, loot
  window open), counts the objects it ignored by reason, and records every pick-up attempt with the game's answer.
- Auto-loot now activates objects through the game's native `ObjectReference.Activate` (the way other mods do), with the
  engine function as fallback.

## 0.15

- **MCM reorganized into five pages** (General, Controls, Highlight, Auto-loot, Corpses). The menu is in English by
  default and Portuguese is optional: texts are never shown in both languages, and the page names follow the language
  (reopen the menu after changing it).
- **One color table for everything.** The glow color is now chosen per category (the 30 item types plus activators,
  containers, doors and furniture) in the Highlight page, and the crosshair highlight, the area scan and auto-loot all use
  it. Each category can be Off, Classic or one of 5 colors. This replaces the global color and the per-type switches of
  the crosshair highlight, and ends the fight between colors.
- **Classic glow**: the original look of the first versions (no color), as an option for any category. Doors, containers,
  activators and furniture are Classic by default. The ESP has 12 more shaders for it.
- **Controls page** shows the keyboard or the gamepad, by choice or following the device you used last.
- Auto-loot rules in the MCM are grouped (weapons and ammo, armor and jewelry, consumables, books and keys, valuables,
  other) instead of three long pages.
- Corpse glow uses the same choices (`iHLCorpseGlow`, default green).
- `BetterLooting_AutoLoot.ini`: `GlowColor` per type (old `Color` values are converted) and `[Category.*]` sections.

## 0.14

- **Auto-loot.** Picks up loose objects and harvests flora by itself, and makes them glow, following per-type rules:
  30 item types, each with pick-up and glow switches, a glow color and thresholds (minimum value, value per weight,
  armor rating, weapon damage), plus name filters (exact, contains, starts with, ends with), form filters and
  forbid lists for forms, names and activators (flora and ore veins). Never touches corpses, containers, doors, levers
  or anything owned by someone, and does nothing in combat or with the loot window open.
- Activation: always on, a toggle key or gamepad button, or a hold key or button.
- New files: `BetterLooting_AutoLoot.ini` (rules) and four MCM pages for auto-loot.
- Classified storage is not part of this version: everything goes into the player's inventory.

## 0.13

- **Gamepad.** Every loot window action has a remappable gamepad button and modifier (LB, RB, LT, RT), shown with the
  right icons in the button bar when you last used the gamepad. Defaults: A take, X take all, Y use / equip, Back
  search, RB + Y and LB + Y equip in the right and left hands. The area scan can be given a gamepad button.
- **Corpse loot filters**: only highlight corpses that have quest items, keys, enchanted gear, books, consumables, or
  an item worth a minimum value (optional).
- **Always-on corpse highlight** (optional): lootable corpses glow without holding a key.
- **Searched corpses are saved with the game** (SKSE co-save), so they stay hidden after loading.
- **Books** can be used from the loot window (experimental).
- Button bar shows the modifier next to the action (for example "Shift + Use").

## 0.12

- **Remappable keys.** Every action of the loot window (take, take one, use/equip, take all, search, equip in
  the right hand, equip in the left hand) has its own key and modifier (Shift, Ctrl or Alt), for keyboard and
  mouse. All of them are on the **Keys** page of the MCM.
- **Use / equip** from the loot window (Shift+E): armor and clothes are equipped, potions, food and
  ingredients are consumed, ammo is taken whole and equipped. **Shift + left mouse button** equips a
  one-handed weapon in the right hand, **Shift + right mouse button** in the left hand; two-handed weapons
  use either. Books, keys and other items are only taken.
- **Take only one** moves to **Alt+E** (it was Shift+E).
- The game's own Activate and Ready Weapon keys no longer do anything on their own while the loot window is
  open on the keyboard, so remapping is strict.
- MCM rebuilt: all key options are on the Keys page; the dead "take whole stack" option is gone.
- README, INI and license documents in English; license documents follow QuickLoot IE LE.

## 0.11

- Glow intensity is now the brightness of the glow color (5 steps: 100, 60, 35, 18 and 8%), because the
  shader blends additively and ignores alpha.

## 0.9 - 0.10

- Glow intensity steps, scan independent of the crosshair highlight, texture check at start-up.

## 0.8

- Colored glow: one solid-color palette texture per color; lootable corpses glow under the crosshair too.

## 0.6 - 0.7

- Area scan: hold a key to light up nearby objects and lootable corpses (corpses already searched are hidden).

## 0.5

- Player weight in the loot window.
- Highlight of the object under the crosshair, with filters by object type and red for what would be stealing.
  The highlight uses the game's own effect shaders (`BetterLooting.esp`), applied by calling the native
  `EffectShader.Play` directly: no Papyrus scripts.

## 0.4

- Sorting by category (gold, gems, soul gems, lockpicks, ingots, ores, potions, food, books, notes, scrolls,
  ammo, jewelry, weapons, armor, clothes, other) and by name, value, weight or value per weight.

## 0.1 - 0.3

- Loot window with the QuickLoot IE protocol (two looks: QuickLoot Redesigned, the default, and the original),
  take all (C), search (R), MCM in English and Portuguese, options saved in `BetterLooting.ini`.
