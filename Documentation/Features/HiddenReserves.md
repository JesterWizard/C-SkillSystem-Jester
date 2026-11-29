# Hidden Reserves

<p align="center">
  <img src="../Gifs/Hidden_Reserves.gif" alt="Hidden Reserves demo" width="480"/>
</p>

*Prologue, turn 2: Eirika has the skill (and 40 HP, Spd, Lck and Def 0, so the soldiers' hits land). Skills > Hidden
Reserves is refused: nothing is stored. She waits; the enemy phase takes her from 40 to 28 HP, storing 12. On turn 3
Attack's forecast shows Mt 7 against the soldier. Hidden Reserves' bar starts full (12/12); LEFT four times sets 8/12, and
the forecast shows Mt 15 (8 more). The fight spends the 8; 4 stay stored.*

---

## 📑 Index
- [Introduction](#introduction)
- [Rules](#rules)
- [How it works](#how-it-works)
- [Testing](#testing)
- [Code Locations](#code-locations)
- [Limitations](#limitations)

---

## 🧩 Introduction

**Hidden Reserves** (`SID_HiddenReserves`) stores every point of damage the unit takes. The Skills menu's Hidden
Reserves shows a bar to choose how much of the store to spend, then attacks like Attack with that much added to
Atk (1 for 1), and spends it.

---

## 📏 Rules

- **Storing:** after each battle, the HP the unit lost in it (`hpInitial - curHP`, as the Chapter Awards count damage
  taken) is added to its store, up to 255. Only player units with the skill store.
- **Choosing:** Skills > Hidden Reserves shows a window in the middle of the screen: "Hidden Reserves" on the left,
  the amount over the store on the right ("12/12"), and under them a bar filled in proportion (6/12 is half full).
  It starts on the whole store. LEFT takes 1 off and RIGHT adds 1, from 1 to the store; held, the change repeats
  after 16 frames, then faster and faster (every 8 frames, down to every frame). A goes on to the weapon select; B
  goes back to the unit menu.
- **Spending:** that fight's Atk (and the forecast's) is raised by the amount chosen. After the fight the store loses
  that amount and gains whatever that fight cost the unit.
- **Nothing stored:** the command is greyed out ("No damage stored yet.").
- **Lasting:** the store carries over from map to map, through game saves and suspends. A new game clears it, and
  so does the unit's death.

---

## ⚙️ How it works

- **Storage:** `gHiddenReserves`, one byte per ally slot (`CONFIG_UNIT_AMT_ALLY`, 41 slots; 0x2C bytes in the demo
  pool, `include/link/config-memmap.s`). The `_kernel_malloc2` region had 0x18 bytes left. The byte after the slots
  (`HIDDEN_RESERVES_SPEND`) holds the amount chosen; it is not saved.
- **Bar:** a proc (`ProcScr_HiddenReservesBar`, PROC_TREE_3). The menu row's `OnSelected` locks the game before the
  Skills menu ends (as a menu does), so the player phase keeps waiting; the proc unlocks it when A starts the weapon
  select or B the unit menu. The window is on BG1 (`DrawUiFrame`), the texts and the bar on BG0: the bar is drawn into
  a `Text`'s tiles (two 8x8 tiles per 8-pixel column), built in RAM and copied to VRAM 16 bits at a time, in the text
  palette's colours 3 (edge), 7 (filled) and 5 (empty).
- **Saving:** the bytes after the save tables (`SaveTail.c`), in the game save and in the suspend save, behind a
  magic word. They are not a chunk, so the save layout and its signature don't change: older saves still load (with
  nothing stored).
- **Backing out:** the unit menu's `onInit` (`UnitActionMenu_OnInitRe`, `Kernel/Wizardry/UnitMenu/Source/hooks.c`)
  drops the mark of every menu skill that attacks (Bide, Capture, Geomancy, Grim Reaper, Lethality+, Loadstar Rush,
  Resolved Heart, Thrust, Wyvern Crash, Hidden Reserves), so backing out of their weapon select and choosing Attack
  (or Arts) is a plain fight. Before, the mark stayed and the next Attack fought as the skill.
- **Storing and spending:** `HiddenReserves_OnBattleToUnit` (`gExternalBattleToUnitHook`). The fight started from
  the menu keeps `SID_HiddenReserves` in `gActionData.unk08` (as Bide and Resolved Heart do); the hook spends the
  amount chosen and clears it.
- **Atk:** `PreBattleCalc_HiddenReserves` (`PreBattleCalcFuncs`), before the end-of-calc clamps.

---

## 🧪 Testing

`python3 Tools/cloud/smoketest.py --only hiddenreserves`: Eirika waits beside the soldiers and stores exactly the HP she
loses; the bar opens on the whole store and LEFT x3 takes 3 off; Hidden Reserves' forecast Atk is Attack's plus that
amount; the fight spends only it; backing out to the unit menu leaves no bonus on a plain Attack; held, LEFT repeats
faster and faster; and the store comes back through a suspend and through a game save and reset.

---

## 🗂️ Code Locations

| Feature | Location | Description |
|---------|----------|-------------|
| The skill | `Kernel/Wizardry/SkillEffects/MenuSkills/HiddenReserves.c` | Storage, save tail, battle hooks, menu |
| Declarations | `include/kernel/hidden-reserves.h` | `gHiddenReserves` and the hooks |
| RAM | `include/link/config-memmap.s` | `_kernel_malloc_demo gHiddenReserves, 0x2C` |
| Save | `Kernel/Wizardry/SaveData/Source/SaveTail.c` | `SAV_RESERVES_AT`, `SUS_RESERVES_AT` |
| Hooks | `Kernel/Wizardry/UnitHooks/data.event`, `Kernel/Wizardry/BattleSys/data.event`, `Kernel/Wizardry/SaveData/data.event` (`gNewSaveHooks`) | Battle-to-unit, pre-battle calc, new game |
| Texts | End of `Contents/Texts/Source/texts/Districts.txt` | Name, description, refusal |
| Icon | `Contents/Gfx/Sources/SkillIcon/HiddenReserves.png` | A jar of red reserve under a gold arrow |

---

## ⚠️ Limitations

- Only battle damage is stored: poison, traps and other map damage are not.
- The store is shown only on the bar and in the forecast of a Hidden Reserves attack.
- The store belongs to the ally slot, not the character: a slot that a dead unit left and a new unit takes starts at 0
  only because death clears it.
- The AI doesn't use the skill.
