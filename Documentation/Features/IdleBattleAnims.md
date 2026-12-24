# Idle Battle Animations

Units with an idle animation move while they stand waiting in battle, in place of vanilla's still pose. The battle's
timing is unchanged.

<p align="center"><img src="../Gifs/Idle_Battle_Anims.gif" alt="Eirika idling on the battle screen during O'Neill's quote" width="480"/></p>

*The prologue, during O'Neill's battle quote with battle animations on.*

<p align="center"><img src="../Gifs/Idle_Battle_Anims_Great_Lord.gif" alt="Eirika idling as a Great Lord" width="480"/></p>

*The same scene with her promoted (class set in RAM for the recording).*

## Which units idle

Every battle animation that a unit can use idles, except unarmed ones and the Gorgon egg (vanilla `0xDE`, left
still). That covers the classes, monsters,
third-tier classes and custom character animations. An idle belongs to a battle animation, so any unit drawn with that
animation has it (a generic Necromancer moves like Lyon).

The first ones were tuned one by one:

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

Everything above the feet (weapon, cape and mount included) rises and sinks as one piece; flyers rise and sink over
their shadow, and robes and hems move down to the floor. Units with a visible eye blink; helmets, hoods and most
monsters do not. Eirika's Lord idle also closes the right edge of her cape with a dark outline, which vanilla draws in
blue. The others are the rows of `MORE` in `Tools/banim/idle_anims.py`.

Nuramon's Archsage (custom `0xE1`) opens a battle by drawing his staff, and idles once that intro is over.

The custom animations' idles need `CONFIG_CUSTOM_BATTLE_ANIMS` and the designer config's
`custom_character_animations`. The third-tier animations' idles also need `CONFIG_THIRD_TIER_CLASSES`.

An idle shows any time the animation holds its standing frame in battle: during a battle quote, and while the unit
waits for the other side to act. Vanilla `0x01`, `0x05` and `0x4F` (lances) stand differently when the foe is further
away, and that pose has an idle of its own.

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
| `Tools/banim/idle_anims.py` | Makes each idle's drawings from its standing frame, or reads the painted PNGs, and writes the data |
| `Kernel/Wizardry/IdleBattleAnims/Data/` | Generated: each idle's sprite sheets, OBJ lists and beats, and `gIdleBattleAnims`, the list of idles (about 320 KB of drawings, outside the kernel region) |
| `Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c` | Puts the current drawing on screen |
| `Kernel/Wizardry/BanimSync/Source/BanimMainHook.c` | Calls it while a unit waits on C01 |

The standing mode of a battle animation is one frame command, then `C01` (wait), and the battle moves on when that
`C01` is seen. So the script cannot hold a loop of its own: a looping standing mode never reaches `C01` again, and the
battle hangs after a dodge. Instead, the frame command runs again every other game frame while the unit waits, and
`IdleBattleAnims_Tick` points it (in the RAM copy of the script) at the current drawing. It only does so when the
command draws a standing frame it has an idle for, or one of that idle's drawings, so no other animation is touched.

A standing mode that opens with an intro (Nuramon's Archsage) has no `C01`: the script stops on its last frame at its
end. There the tick moves the script back one frame command, so that frame, now the current drawing, runs again. Adding
a `C01` to such a mode would replay the whole intro while the unit waits. Its row in `IDLES` wraps the source in
`rest()`, so that the idle is made from the intro's last frame.

A standing frame is matched by its sheet, the offset of its OBJ list and a key of the list's contents, because some
animations share a sheet and offset but draw different things. Each drawing's OBJ list has a pointer to its idle's
beats in the word before it, so only the first tick of a wait searches the list of idles.

A loop is a list of beats of 6 game frames each: 12 (1.2 seconds) for most idles, made of 3 or 4 different drawings. An
idle takes about 2 KB of ROM for a foot unit; the big mounts and monsters take more (the Wyvern Knight about 8.6 KB).

## Acted-out idles

L'Arachel as a Troubadour does more than breathe: she reaches out and brushes the top of her horse's head with her
hand, and later the horse dips its head and lifts it again, about every 10 seconds. `larachel()` in
`Tools/banim/idle_anims.py` is that loop: a list of beats, each naming a drawing. She uses her right arm, on the far
side of the horse, which reaches over the horse's head from a shoulder cap; the arm that hung to the reins is
painted out (`LARACHEL_BARE`). The arm and the small flat hand are drawn there as small pictures of colours
(`LARACHEL_ARM`); the head tilts and the neck bends. The bob-style rules below about moving everything as one piece
do not apply to it. Her horse blinks (`HORSE_SHUT`) and flaps both ears, one after the other (`horse_ears`), standing, under her hand
and with its head down.

## Painting the drawings

An idle with a folder in `Tools/banim/idle_frames/` is built from the PNGs in it. L'Arachel's is there:
`Tools/banim/idle_frames/Larachel/00.png` to `17.png`, one for each different drawing of the loop, in the order they
first appear (`00.png` is the standing frame).

- Paint them and build. The build runs `idle_anims.py` when a PNG changes, which updates the files in
  `Kernel/Wizardry/IdleBattleAnims/Data/`; commit those with the PNGs. It needs Python's Pillow.
- Use the 16 colours of the file's palette. The first one, and transparent pixels, are see-through. A colour that is
  not in the palette stops the build and names the pixel.
- Keep the canvas size. All frames share it, so a pixel is at the same place on screen in each. It has 8 spare pixels
  around the drawings.
- The PNGs face left, as a unit on the right of the screen does; the game mirrors them for the left side.
- The order and timing of the beats stay in the script.

For another idle, run `python3 Tools/banim/idle_anims.py --export NAME` (a name from `IDLES`, such as `EirikaLord`).
Export does not overwrite a folder. If the script's own drawings of a painted idle change later, the build stops and
says so, because the frame numbers may no longer fit: move the folder away, export again and repeat the edits.

## Changing the motion

The drawings are the standing frame with pixels moved by one pixel. `CHEST` in `Tools/banim/idle_anims.py` is the
height on each beat. Each entry in `IDLES` gives a `bob` its numbers: the first row that stays on the ground, the
columns where a blade, tail or hem reaches below that row and still moves, the feet to leave there, any missing
outline, and the pixels painted for the blink. The rules that keep it looking right:

- Move everything above the feet as one piece. Parts moving against each other (a lagging cape or sword arm) open
  gaps and pull arms loose.
- Keep the feet and shadow still.
- A blink needs a dark lid line, not only skin over the eye.
- No new colours, and no half-pixel blending: the outline flickers.

After a change, build: the build runs `idle_anims.py` (it needs a clean `fe8.gba`). Each loop stores its own
beat count, so a motion may return any number of drawings.

## Adding another unit

1. In `Tools/banim/idle_anims.py`, add a row to `MORE`: the animation's ID, the first row that stays on the ground,
   the columns where something reaches below it and still moves, and the eye (or `None`). Coordinates are from the
   unit's origin. For a motion that needs more than that, add it to `IDLES` instead: the source (`vanilla(id)` or
   `custom(folder, prefix)`) and usually `bob(plant_row, blink=shut(x, y))`.
2. Run the generator and build. `IdleBattleAnims.c` reads the list, so no C changes.

The standing mode must be one frame command then `C01`, or an intro (see above).
