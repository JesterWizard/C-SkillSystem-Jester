# Idle Battle Animations

Units with an idle animation move while they stand waiting in battle, in place of vanilla's still pose. The battle's
timing is unchanged.

<p align="center"><img src="../Gifs/Idle_Battle_Anims.gif" alt="Eirika idling on the battle screen during O'Neill's quote" width="480"/></p>

*The prologue, during O'Neill's battle quote with battle animations on.*

<p align="center"><img src="../Gifs/Idle_Battle_Anims_Great_Lord.gif" alt="Eirika idling as a Great Lord" width="480"/></p>

*The same scene with her promoted (class set in RAM for the recording).*

## Which units idle

An idle belongs to a battle animation, so any unit drawn with that animation has it (a generic Necromancer moves like
Lyon).

| Idle | Animation |
|---|---|
| Eirika Lord | vanilla `0x03`, sword |
| Eirika Great Lord | custom `0xD2`, sword, unmounted |
| Eirika Great Lord, mounted | vanilla `0x08`, sword |
| Ephraim Lord | vanilla `0x01`, lance |
| Ephraim Great Lord | custom `0xD3`, lance, unmounted |
| Ross (Journeyman) | vanilla `0x92`, axe |
| Ewan (Pupil) | vanilla `0x95`, magic |
| Amelia (Recruit) | custom `0xCC`, lance |
| Tethys (Dancer) | vanilla `0x91` |
| Gerik (Mercenary) | custom `0xCA`, sword |
| Joshua (Myrmidon) | custom `0xDA`, sword |
| Lyon (Necromancer) | vanilla `0x9D` |
| Tana (Pegasus Knight) | custom `0xCB`, lance |
| Tana (Wyvern Knight) | vanilla `0x62`, lance (she has no custom animation for this class) |
| Tana (Falcoknight) | vanilla `0x69`, lance (the same) |
| Myrrh (Manakete) | vanilla `0xC7` |
| L'Arachel (Troubadour) | custom `0xD8`, staff |

Eirika's Lord breathes, with her head and shoulders dipping and her sword and cape following a moment behind. In the
others everything above the feet (weapon and mount included) rises and sinks as one piece; flyers rise and sink over
their shadow. All of them blink except the Wyvern Knight, whose face is under the helmet.

Every other animation keeps its still pose, including a unit's other weapons and unarmed. The custom animations' idles
need `CONFIG_CUSTOM_BATTLE_ANIMS` and the designer config's `custom_character_animations`.

An idle shows any time the animation holds its standing frame in battle: during a battle quote, and while the unit
waits for the other side to act. Where an animation stands differently when the foe is further away (Ephraim Lord's
lance), that pose is still.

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
| `Tools/banim/idle_anims.py` | Makes each idle's drawings from its standing frame and writes the data |
| `Kernel/Wizardry/IdleBattleAnims/Data/` | Generated: each idle's sprite sheets, OBJ lists and 12 beats, and `gIdleBattleAnims`, the list of idles (about 50 KB in all, outside the kernel region) |
| `Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c` | Puts the current drawing on screen |
| `Kernel/Wizardry/BanimSync/Source/BanimMainHook.c` | Calls it while a unit waits on C01 |

The standing mode of a battle animation is one frame command, then `C01` (wait), and the battle moves on when that
`C01` is seen. So the script cannot hold a loop of its own: a looping standing mode never reaches `C01` again, and the
battle hangs after a dodge. Instead, the frame command runs again every other game frame while the unit waits, and
`IdleBattleAnims_Tick` points it (in the RAM copy of the script) at the current drawing. It only does so when the
command draws a standing frame it has an idle for, or one of that idle's drawings, so no other animation is touched.

A loop is 12 beats of 6 game frames (1.2 seconds). Eirika's Lord uses 10 different drawings, the others 3 or 4. An
idle takes about 1.7 to 2.4 KB of ROM; the big mounts more (the Wyvern Knight about 8.6 KB).

## Changing the motion

The drawings are the standing frame with pixels moved by one pixel. `CHEST` in `Tools/banim/idle_anims.py` is the
height on each beat. Each entry in `IDLES` gives a `bob` its numbers: the first row that stays on the ground, the
columns where a blade or tail reaches below that row and still moves, and the pixels painted for the blink. Eirika's
Lord has its own `part_of` and `lord_beats`. The rules that keep it looking right:

- The head moves with the chest. Offsetting them stretches the neck.
- Where a weapon or shield overlaps the body, move the whole thing as one piece: parts moving against each other open
  gaps.
- Keep the feet and shadow still.
- A blink needs a dark lid line, not only skin over the eye.
- No new colours, and no half-pixel blending: the outline flickers.

After a change, run `python3 Tools/banim/idle_anims.py` (it needs a clean `fe8.gba`), then build. If the number of
beats changes, change `IDLE_ANIM_BEATS` in `include/constants/idle-battle-anims.h` too.

## Adding another unit

1. In `Tools/banim/idle_anims.py`, add a line to `IDLES`: the source (`vanilla(id)` or `custom(folder, prefix)`) and
   the motion, usually `bob(plant_row, blink=shut(x, y))`. Coordinates are from the unit's origin.
2. Run the generator and build. `IdleBattleAnims.c` reads the list, so no C changes.

The standing mode must be one frame command then `C01`.
