# Eirika Idle

Eirika's Lord battle sprite moves while she stands waiting in battle: she breathes, settles into a shallow crouch and
blinks, with her sword and cape following a moment behind her body.

<p align="center"><img src="../Gifs/Eirika_Idle.gif" alt="Eirika idling on the battle screen during O'Neill's quote" width="480"/></p>

*The prologue, during O'Neill's battle quote with battle animations on.*

## Where it shows

Any time her sword animation holds its standing frame in battle: during a battle quote, and while she waits for the
other side to act. It is the sword animation of the Eirika Lord class (vanilla animation `0x03`, `lorf_sw1`). Her
unarmed animation and her Great Lord classes keep their still pose. The battle's timing is unchanged.

## Toggles

| Toggle | Where | Default |
|---|---|---|
| `eirika_idle_anim` | [Designer config](./SystemConfig.md) | on |
| **Eirika Idle** | [Options menu](./MenuOptions.md) (map menu, Options) | ON |

With the designer toggle off, the sprite is vanilla's and the Options row is hidden. The Options row is
`gPlaySt.config2.eirika_idle_off` (bit 5 of `PLAYST + 0x21`; 0 = ON). It takes a free bit, so the save layout does not
change and older saves load with it ON.

## How it works

| File | What it does |
|---|---|
| `Tools/banim/eirika_idle.py` | Makes the drawings from vanilla's standing frame and writes the data |
| `Kernel/Wizardry/EirikaIdle/Data/` | Generated: two sprite sheets, the OBJ lists of ten drawings, the table of 12 beats |
| `Kernel/Wizardry/EirikaIdle/Source/EirikaIdle.c` | Puts the current drawing on screen |
| `Kernel/Wizardry/BanimSync/Source/BanimMainHook.c` | Calls it while a unit waits on C01 |

The standing mode of a battle animation is one frame command, then `C01` (wait), and the battle moves on when that
`C01` is seen. So the script cannot hold a loop of its own: a looping standing mode never reaches `C01` again, and the
battle hangs after a dodge. Instead, the frame command runs again every other game frame while the unit waits, and
`EirikaIdle_Tick` points it (in the RAM copy of the script) at the current drawing. It only does so when the command
draws vanilla's standing sheet at OBJ list offset 0, or one of the idle's drawings, so no other animation is touched.

The loop is 12 beats of 6 game frames (1.2 seconds), using 10 different drawings, and takes about 4.2 KB of ROM.

## Changing the motion

The drawings are vanilla's standing frame cut into parts (body, sword, cape, shadow and feet) and moved by one pixel.
`CHEST` in `Tools/banim/eirika_idle.py` is the chest's height on each beat. Two rules keep it looking right:

- The head moves with the chest. Offsetting them stretches her neck.
- No new colours, and no half-pixel blending: the outline flickers.

After a change, run `python3 Tools/banim/eirika_idle.py` (it needs a clean `fe8.gba`), then build. If the number of
beats changes, change `EIRIKA_IDLE_BEATS` in `include/constants/eirika-idle.h` too.
