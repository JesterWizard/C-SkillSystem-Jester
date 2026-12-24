# Idle Battle Animations

Units with an idle animation move while they stand waiting in battle, in place of vanilla's still pose. The battle's
timing is unchanged.

<p align="center"><img src="../Gifs/Idle_Battle_Anims.gif" alt="Eirika idling on the battle screen during O'Neill's quote" width="480"/></p>

*The prologue, during O'Neill's battle quote with battle animations on.*

## Which units idle

| Animation | Motion |
|---|---|
| Eirika Lord, sword (vanilla `0x03`, `lorf_sw1`) | Breathing, a shallow crouch and a blink, the sword and cape following a moment behind the body |

Every other animation keeps its still pose, including Eirika's unarmed and Great Lord ones.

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
| `Tools/banim/eirika_idle.py` | Makes Eirika's drawings from vanilla's standing frame and writes her data |
| `Kernel/Wizardry/IdleBattleAnims/Data/` | Generated: two sprite sheets, the OBJ lists of ten drawings, the table of 12 beats |
| `Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c` | Puts the current drawing on screen |
| `Kernel/Wizardry/BanimSync/Source/BanimMainHook.c` | Calls it while a unit waits on C01 |

The standing mode of a battle animation is one frame command, then `C01` (wait), and the battle moves on when that
`C01` is seen. So the script cannot hold a loop of its own: a looping standing mode never reaches `C01` again, and the
battle hangs after a dodge. Instead, the frame command runs again every other game frame while the unit waits, and
`IdleBattleAnims_Tick` points it (in the RAM copy of the script) at the current drawing. It only does so when the
command draws a standing frame it has an idle for, or one of that idle's drawings, so no other animation is touched.

A loop is up to 12 beats of 6 game frames (1.2 seconds). Eirika's uses 10 different drawings and about 4.2 KB of ROM.

## Changing Eirika's motion

The drawings are vanilla's standing frame cut into parts (body, sword, cape, shadow and feet) and moved by one pixel.
`CHEST` in `Tools/banim/eirika_idle.py` is the chest's height on each beat. Two rules keep it looking right:

- The head moves with the chest. Offsetting them stretches her neck.
- No new colours, and no half-pixel blending: the outline flickers.

After a change, run `python3 Tools/banim/eirika_idle.py` (it needs a clean `fe8.gba`), then build. If the number of
beats changes, change `IDLE_ANIM_BEATS` in `include/constants/idle-battle-anims.h` too.

## Adding another unit

`IdleBattleAnims.c` holds one idle. A second one needs:

1. Its drawings and beat table, made the way `Tools/banim/eirika_idle.py` makes Eirika's.
2. A table in `IdleBattleAnims.c` of each idle's standing sheet and beats, searched in `IsStandingCommand` and
   `IdleBattleAnims_Tick` in place of the two `gEirikaIdle*` symbols.

The standing frame must be at OBJ list offset 0, which the generator asserts.
