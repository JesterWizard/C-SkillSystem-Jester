# Idle Battle Animations

Units with an idle animation move while they stand waiting in battle, in place of vanilla's still pose. The battle's
timing is unchanged.

<p align="center"><img src="../Gifs/Idle_Battle_Anims.gif" alt="Eirika idling on the battle screen during O'Neill's quote" width="480"/></p>

*The prologue, during O'Neill's battle quote with battle animations on.*

<p align="center"><img src="../Gifs/Idle_Battle_Anims_Great_Lord.gif" alt="Eirika idling as a Great Lord" width="480"/></p>

*The same scene with her promoted (class set in RAM for the recording).*

## Which units idle

| Animation | Motion |
|---|---|
| Eirika Lord, sword (vanilla `0x03`, `lorf_sw1`) | Breathing, a shallow crouch and a blink, the sword and cape following a moment behind the body |
| Eirika Great Lord, sword (class `CLASS_EIRIKA_MASTER_LORD`, custom anim `0xD2`, unmounted) | Head and shoulders breathe, the shield follows a beat later and the arm two; the sword, waist and legs stay still |

Every other animation keeps its still pose, including Eirika's unarmed ones. The Great Lord idle belongs to the custom
animation, so it needs `CONFIG_CUSTOM_BATTLE_ANIMS` and the designer config's `custom_character_animations`; with
either off she uses vanilla's mounted sprite, which has no idle. That sprite has no drawn eyes, so she does not blink.

An idle shows any time the animation holds its standing frame in battle: during a battle quote, and while the unit
waits for the other side to act.

## Toggles

Both switch every idle animation at once.

| Toggle | Where | Default |
|---|---|---|
| `idle_battle_anims` | [Designer config](./SystemConfig.md) | on |
| **Idle Anims** | [Options menu](./MenuOptions.md) (map menu, Options) | ON |

With the designer toggle off, units stand as in vanilla and the Options row is hidden. The Options row is
`gPlaySt.config2.idle_battle_anims_off` (bit 5 of `PLAYST + 0x21`; 0 = ON). It takes a free bit, so the save layout
does not change and older saves load with it ON.

## How it works

| File | What it does |
|---|---|
| `Tools/banim/eirika_idle.py` | Makes each idle's drawings from its standing frame and writes the data |
| `Kernel/Wizardry/IdleBattleAnims/Data/` | Generated: each idle's two sprite sheets, ten OBJ lists and 12 beats, and `gIdleBattleAnims`, the list of idles |
| `Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c` | Puts the current drawing on screen |
| `Kernel/Wizardry/BanimSync/Source/BanimMainHook.c` | Calls it while a unit waits on C01 |

The standing mode of a battle animation is one frame command, then `C01` (wait), and the battle moves on when that
`C01` is seen. So the script cannot hold a loop of its own: a looping standing mode never reaches `C01` again, and the
battle hangs after a dodge. Instead, the frame command runs again every other game frame while the unit waits, and
`IdleBattleAnims_Tick` points it (in the RAM copy of the script) at the current drawing. It only does so when the
command draws a standing frame it has an idle for, or one of that idle's drawings, so no other animation is touched.

A loop is 12 beats of 6 game frames (1.2 seconds). Each idle uses 10 different drawings and about 4.2 KB of ROM.

## Changing the motion

The drawings are the standing frame cut into parts and moved by one pixel (`part_of` and `lord_beats` for the Lord,
`master_lord_part` and `master_lord_beats` for the Great Lord). `CHEST` in `Tools/banim/eirika_idle.py` is the chest's height on each beat. Two rules keep it looking right:

- The head moves with the chest. Offsetting them stretches her neck.
- Don't move a long diagonal blade: it crawls. Keep it still, with what is under it.
- Move only a small part on any one beat, on as many beats as possible. The Lord's idle is the measure of smoothness.
- Keep the shadow still.
- No new colours, and no half-pixel blending: the outline flickers.

After a change, run `python3 Tools/banim/eirika_idle.py` (it needs a clean `fe8.gba`), then build. If the number of
beats changes, change `IDLE_ANIM_BEATS` in `include/constants/idle-battle-anims.h` too.

## Adding another unit

1. In `Tools/banim/eirika_idle.py`, add a source (the standing frame and its sheet's event line) and a beats function,
   and list them in `IDLES`. A drawing must fit 40x40 pixels, from 20 left of and 22 above the unit's origin.
2. Run the generator and build. `IdleBattleAnims.c` reads the list, so no C changes.

The standing frame must be at OBJ list offset 0, and the standing mode must be one frame command then `C01`.
