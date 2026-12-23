# Stat screen styles

Options screen, "Stat Screen" row: **Classic** (the usual screen), **Glass** (see-through windows over a chapel)
or **Slash** (a diagonal divider and a diamond crest, coloured by army). Stored in `gPlaySt.config2.stat_style`; the save layout does
not change.

Glass and Slash each have two layouts, picked by the unit on screen (`StatStyle_IsHalfBody`): a half body face,
with `half_body_portraits` on, gets the large art and narrowed pages, and any other face gets the usual layout.
Classic is unchanged.

## How it works

`Kernel/Wizardry/StatStyle/`:

- `gen.py` (`python3 -I gen.py`) draws the backdrops in `Gfx/` and `Source/StatStyleData.h` (palettes, and the
  tile maps of the half body backdrops).
- `StatStyle_InitDisplay` replaces `StatScreen_InitDisplay` in `gProcScr_StatScreen`. For a custom style it ends
  the scrolling background and clears BG1 (the panel chrome).
- `DisplayLeftPanel` calls `StatStyle_DrawUnit`, so the backdrop and art follow the unit as you switch.

For a half body:

- The art is BG tiles on BG1 (`sHalfPieces`, the pieces of `RightMugOAM`) at `0x600B000`, and the backdrop's
  tiles follow at `0x600D000`. A half body backdrop may use 384 different tiles at most.
- Pages have 15 tiles instead of 18. `DisplayPage` calls `StatStyle_NarrowPage`, which takes three tile columns
  out of each drawn page (the `sNarrow*` tables). A new or re-laid-out page needs its columns checked.
- `StatStyle_MoveHelpCursor` moves the help cursor with them.
- The map sprite, its platform and the prestige stars are not shown.

The installer leaves the hook out when `CONFIG_INSTALL_STATSCREENFX` is on, which hooks the same step.

## Adding a style

Add it to `include/kernel/stat-style.h`, its image and palette to `gen.py`, its name and description to the end of
`Districts.txt`, and the cases in `StatStyle.c`. The row holds at most 8 styles (`stat_style:3`).
