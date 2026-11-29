# Tower of Babel

<p align="center">
  <img src="../Gifs/Tower_Of_Babel.gif" alt="Tower of Babel demo" width="480"/>
</p>

*Prologue, turn 2: Eirika has the skill, two soldiers stand beside her and Seth waits up and to her left. Skills >
Tower of Babel, the plains above her (her other free neighbours are mountains): the summoning lightning strikes, the
monolith stands, and both soldiers and Seth are confused. Seth can't be ordered, so the turn ends; in the enemy
phase one soldier cuts down the other and the survivor attacks Eirika.*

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

**Tower of Babel** (`SID_TowerOfBabel`) is a menu skill: once a map, the unit summons a monolith on a free tile beside
it. Every unit within 3 tiles of the monolith, of any side, is confused: it can't tell friend from foe.

---

## 📏 Rules

- **Where:** a tile next to the unit (up, down, left, right) that is on the map, has no unit and no trap, and is ground
  the unit could walk on. With no such tile the command is greyed out ("No free tile beside the unit, or already
  used.").
- **Once a map:** `PLAYSTEXPA_BIT_TowerOfBabel_Used`, cleared at each chapter start.
- **Confusion** is the Berserk status (`UNIT_STATUS_BERSERK`) for 2 phases: the unit is driven by the AI and attacks
  the nearest unit, whatever its side. A player unit that is confused can't be ordered.
- **Reach:** every unit within 3 tiles (Manhattan distance) of the monolith but its summoner, allies included.
- **It lasts:** the monolith confuses the units in its reach again at the start of every phase, and crumbles after 3
  turns.
- **It blocks** its tile for every unit, fliers too.

---

## ⚙️ How it works

1. `TowerOfBabel_OnSelected` opens a tile selection over `TowerOfBabel_MakeTargetList`'s tiles.
2. `Action_TowerOfBabel` plays the unit's map animation without the skill's icon (`NewMuAnimOnActiveUnitWithDeamon`:
   the summon is the show); its `callback_anim` plays the Demon King's summoning
   lightning on the tile (`New6C_SummonGfx`, the effect of vanilla's Summon and of the Demon King's summon), and
   `callback_exec` adds a `TRAP_MONOLITH` trap (`data[0]` turns left, `data[1]` the summoner's unit index), sets the
   once-a-map bit and confuses the units in reach.
3. `PrePhase_TowerOfBabel` (`gPrePhaseFuncs`) confuses them again at every phase start; `DecayTraps` counts the turns
   down and removes the trap.
4. The monolith is drawn by `RefreshUnitSprites` with the standing map sprite `SMS_ID_MONOLITH` (`0x7F`, the last free
   id; `Kernel/Wizardry/TrapData/images/Monolith_Tile.png`, three frames of glowing runes). `PreGenerateMovementMap`
   marks its tile as a barrier.

The trap lives in vanilla's trap array, so a suspend keeps it.

---

## 🧪 Testing

`python3 Tools/cloud/smoketest.py --only towerofbabel`: from the prologue's turn 2, Seth moves one tile left, Eirika
summons the monolith on the plains above her; the two soldiers and Seth are berserk, Eirika and the far enemy are
not, and the trap pool holds a monolith at (4, 4).

---

## 🗂️ Code Locations

| Feature | Location | Description |
|---------|----------|-------------|
| The skill | `Kernel/Wizardry/SkillEffects/MenuSkills/TowerOfBabel.c` | Target list, usability, action, confusion, pre-phase hook |
| Trap type and data | `Tools/FE-CLib-Mokha/include/bmtrick.h` | `TRAP_MONOLITH`, `TRAP_EXTDATA_MONOLITH_*` |
| Lifetime | `DecayTraps` in `Kernel/Wizardry/TrapData/TrapData.c` | Removes the monolith after 3 turns |
| Sprite | `include/kernel/unit-icon.h`, `Data/UnitIcon/UnitIconWait.c`, `Kernel/Wizardry/TrapData/TrapData_Installer.event`, `RefreshUnitSprites` in `Kernel/Wizardry/MirrorMapSprites/MirrorSprites.c` | `SMS_ID_MONOLITH` |
| Barrier | `PreGenerateMovementMap` in `Kernel/Wizardry/Movement/Source/Movement.c` | No unit moves onto the monolith |
| Texts | End of `Contents/Texts/Source/texts/Districts.txt` | Name, description, refusal, target prompt |
| Icon | `Contents/Gfx/Sources/SkillIcon/TowerOfBabel.png` | A stepped tower struck by lightning |

---

## ⚠️ Limitations

- Confusion is Berserk, not a status of its own: a new status would need every vanilla Berserk check (many in
  assembly) to know it. The stat screen names it Berserk.
- The AI doesn't use the skill (no case in `AiTryDoMenuSkills`).
- Placement helpers that use `Generic_CanUnitBeOnPos` (`MiscFunctions.c`) don't know the monolith: a unit pushed or
  placed by another skill could land on it.
