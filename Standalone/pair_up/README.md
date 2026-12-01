# Pair Up

<p align="center">
  <img src="./Feature - Pair Up.png" alt="Pair Up: the target preview, a pair on the map, the support behind its leader in battle, and the leader's stat screen" width="720"/>
</p>

An upgrade of Rescue in the style of Fire Emblem Awakening: two adjacent allies pair up. The **leader** stays on the map and gains **30% of its support's stats**; the **support** rides along, drawn behind the leader on the map and in battle animations.

## Commands

The unit menu gets four commands (they replace **Rescue**, which stays for anything Pair Up doesn't cover):

| Command | What it does |
|---------|--------------|
| **Pair Up** | The unit pairs with an adjacent ally and becomes the leader. Ends its turn. |
| **Shelter** | The unit pairs into an adjacent ally, which becomes the leader. If that ally hasn't acted yet, it still can. |
| **Transfer** | A leader hands its support to an adjacent ally. If that ally is a leader too, they swap supports. |
| **Switch** | The leader and the support change places. The new leader is the active unit and can still act. |

Choosing Pair Up or Shelter shows both units and the bonuses the leader would gain (`+0` included), on the side of the screen away from the cursor. **Drop**, **Take** and **Give** are vanilla's and work on pairs as on rescues.

- **Stats.** The leader gains 30% (rounded down) of its support's Str, Skl, Spd, Lck, Def, Res and Mov, each with the support's equipped weapon's bonus (and Res with Pure Water). A pair is not halved as a vanilla rescue is. The stat screen shows the bonus in green (Move as well) and no rescue arrows.
- **Map.** The support is drawn behind its leader, up and to the left.
- **Battle animations.** The support stands behind its leader in its own standing pose, in its own colours (faction palette, or its character palette for its class). It grows in from the map with the leader as the battle opens and shrinks back with it at the end. Both sides can show one. None in promotions or the arena.
- **Name tags.** In the battle's top bar, the support's name tag is stacked under its leader's.
- **Who can pair.** Two units of the same allegiance, neither already in a pair or a rescue, not berserk, not phantoms, not in a ballista, and the unit is not using Canto. Pair Up has no Aid/Con limit. Enemies that rescue each other are a pair too (their stats and banims), but the AI never chooses to pair.
- Anything else (a player unit carrying an NPC, for example) is a vanilla rescue: Skl and Spd halved.
- After the player acts with one unit of a pair (by Shelter or Switch), selecting the pair again picks that unit as leader.

### Unlocking it later

With `PAIR_UP_UNLOCK_FLAG` set to an event flag, the game plays as vanilla (the Rescue command, vanilla rescues, no stat bonus, nothing drawn) until that flag is set, for example by the event that gives the upgrade (`ENUT flag`). Use a permanent flag (0x65 and up) so it stays on in later chapters. Rescues made before the flag becomes pairs once it is set.

## Target ROM

- **FE8U (USA)** clean ROM
- Free space: about 13 KB, wherever Insert EA (or your `ORG`) puts it; see [Free space](../README.md#free-space)
- EWRAM: 4 bytes at `0x0203DD00` (`PAIR_UP_RAM`): the Pair Up / Shelter choice, the unit the player last acted with, and the leader and support while the stat screen draws
- Text IDs `$419`-`$41C` (unused vanilla dummy texts) for the four commands' R-button help

### Hooks

| Address | Size | What |
|---------|------|------|
| `$59D1F8` | 4 | `gUnitActionMenuDef.menuItems`: the unit menu with the pair-up rows (`Menu.event`) |
| `$59D934` | 4 | the map task's `PROC_CALL(PutUnitSpritesOam)`: the supports' map sprites, then vanilla's |
| `$205B24` | 4 | the stat screen's page table: `DisplayPage0` wrapped |
| `$A009B4` | 4 | the stat screen proc's `PROC_REPEAT(0x08088385)` (a rescuer's red arrows) wrapped |
| `$191B0`, `$191D0`, `$19210`, `$19250`, `$19270`, `$19298` | 8 each | `GetUnitPower`, `GetUnitSkill`, `GetUnitSpeed`, `GetUnitDefense`, `GetUnitResistance`, `GetUnitLuck` replaced |
| `$1A38C` | 8 | `GenerateUnitMovementMap` replaced (the leader's Mov bonus) |
| `$1865C` | 8 | `UnitBeginAction` replaced |
| `$1D344` | 8 | `PlayerPhase_FinishAction` replaced (Shelter's "the ally can still act") |
| `$32164` | 8 | `ActionRescue` replaced |
| `$51BB0` | 8 | `ekrDispUPMain` replaced (the name tags) |
| `$51F1C` | 8 | `EfxPrepareScreenFx` replaced (the name tags) |
| `$5B938C`, `$5B9CF0`, `$5B9CF8`, `$5B9B40` | 4 each | the battle procs' steps `ekrBattle_Init`, `UnitKakudaiPrepareAnimScript`, `UnitKakudaiMain`, `ekrBattleEnding_8056228`, each wrapped (the poses) |
| `$15D48C + 4 * $419`-`$41C` | 4 each | the text table entries of the help texts |

The 8-byte hooks are `jumpToHack` at the function's entry; the 4-byte ones are pointers. Every one has a `PROTECT`, as does the body.

## Settings

In `Installer.event`, or `#define` them before including it:

| Define | Default | Meaning |
|--------|---------|---------|
| `PAIR_UP_UNLOCK_FLAG` | `0` | `0`: Pair Up from the start. Otherwise the event flag that unlocks it (see above). |
| `PAIR_UP_BANIM` | `1` | `0` turns off the poses in battle animations (the name tags stay). |
| `PAIR_UP_RAM` | `0x0203DD00` | 4 bytes of free EWRAM (a multiple of 4). |
| `TEXT_PAIR_UP_DESC` ... `TEXT_SWITCH_DESC` | `$419`-`$41C` | Text IDs of the help texts. |

### Text

The command names are plain strings in `Menu.event` (`String(" Pair Up")`). The R-button help texts in `Text.event` are **Huffman-compressed** for clean FE8U, whose text decoder can't read uncompressed text without an anti-Huffman patch. To change one, encode it with your own ROM:

```bash
python3 encode_text.py fe8.gba "Pair Up with an adjacent ally.[N]Gain 30 percent of their stats.[.][X]"
```

and paste the `BYTE` lines into `Text.event`. `[N]` is a new line, `[X]` the end, and `[.]` a character that draws nothing. Vanilla's tree only has some character pairs, so a text may not encode (for example `30%`): the script says so; reword it slightly. In FEBuilder you can also edit the texts in the text editor after installing.

## Build

No build step is required to install the patch. The `Source/*.lyn.event` files are checked in, so you can install `Installer.event` as-is.

Run `make` only if you edit `Source/*.c`:

```bash
make -C Standalone/pair_up
```

That requires [devkitARM](https://devkitpro.org/wiki/Getting_Started) and this repo's [FE-CLib](https://github.com/MokhaLeee/FE-CLib-Mokha) / [Event Assembler](https://github.com/MokhaLeee/EventAssembler/tree/mokha-fix) tools. See [Documentation/Setup.md](../../Documentation/Setup.md) for full setup.

## Installation

This folder is self-contained. It does not include `EAstdlib.event` or `Hack Installation.txt`. FEBuilder's bundled Event Assembler is enough.

### FEBuilderGBA

1. Copy the `pair_up` folder (or download this standalone package).
2. Open a clean FE8U ROM in FEBuilder.
3. Go to **Advanced Editors → Insert EA**.
4. Click **Select File**, choose `Installer.event`, then click **Load Script**.

### Event Assembler

From a copy of clean `fe8.gba`, with this folder as the working directory:

```bash
# ORG: where the code goes. $1000000 is free on a clean ROM; in an edited ROM, use free space.
printf 'ORG $1000000\n#include "Installer.event"\n' > _install.event
ColorzCore A FE8 -input:_install.event -output:/path/to/fe8-pair-up.gba
```

## Files

| File | Purpose |
|------|---------|
| `Installer.event` | Settings, hooks, free-space placement |
| `Menu.event` | The unit menu: vanilla's commands plus the pair-up rows |
| `Text.event` | The R-button help texts (Huffman) |
| `encode_text.py` | Encodes a help text with your ROM's Huffman tree |
| `Source/PairUp.c` | Pair state, commands, target preview, stats, Mov, map sprites, stat screen |
| `Source/PairUpBanim.c` | The supports' poses in battle animations |
| `Source/PairUpTags.c` | The supports' name tags in the battle's top bar |
| `Source/pair-up.h` | What the three files share |
| `Source/*.lyn.event` | Checked-in lyn output (rebuild with `make` after editing a `.c`) |
| `makefile` | Compiles the C to `.lyn.event` |

## Limitations

- The pose is the standing frame only: the support does not attack, dodge or react, and doesn't flash with its leader. A frame larger than 128x96 isn't shown, nor two large poses at once (the player's side goes first). It hides for good once the level-up box shows.
- Battle animations come from the support's class (`pBattleAnimDef`): FEBuilder's per-character animation patches are not read. Animations must be LZ77-compressed, as vanilla's and FEBuilder's are.
- The Mov bonus counts for the movement range and the stat screen. Vanilla's Canto (`UNIT_MOV - moveCount`), the path arrow's limit and the AI's planning read Mov directly and don't include it.
- The support gains no EXP and doesn't block hits (no Dual Strike / Dual Guard).

## Conflicts

- Do not install over the C Skill System kernel (it has Pair Up built in).
- Anything else that repoints the unit menu table (`$59D1F8`): [refuge](../refuge/), [item_stack](../item_stack/), Skill System's `UnitMenu`, FEBuilder's unit menu editor rows. Only one installer can own it; to combine them, add their rows to one menu table.
- [custom_droppable_item_icon](../custom_droppable_item_icon/) (both wrap the map task's `PutUnitSpritesOam` at `$59D934`).
- [refuge](../refuge/) also replaces `PlayerPhase_FinishAction`. Both use the same "can still act" marker (`gActionData.unk08 = 0x52`).
- Any patch that replaces the stat getters (`$191B0`-`$192B8`), `GenerateUnitMovementMap`, `UnitBeginAction`, `ActionRescue`, `EfxPrepareScreenFx` or `ekrDispUPMain` (battle UI patches that redraw the top bar), or wraps the battle proc steps above.
- EWRAM `0x0203DD00`-`0x0203DD03` and text IDs `$419`-`$41C`.

## Credits

- **CirclesEverywhere**: the original Pair Up (rescue-based pairing ASM; see [Circles' Compendium](https://feuniverse.us/t/circles-compendium/13510)).
- **Jester**: the C port and the additions and changes: Shelter, Transfer and Switch, the target stat preview, the stat bonuses and stat screen, the supports on the map, their poses in battle animations and their name tags, the unlock flag, and this standalone version.

Extracted from [C Skill System](https://github.com/JesterWizard/C-SkillSystem-Jester) (`Kernel/Wizardry/PairUp`, `Kernel/Wizardry/PairUpBanim`, `Documentation/Features/PairUp.md`, `Documentation/Features/PairUpBanim.md`).
