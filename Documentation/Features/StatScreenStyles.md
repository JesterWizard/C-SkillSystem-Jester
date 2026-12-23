# Stat screen styles

Options screen, "Stat Screen" row: **Classic** (the usual screen), **Glass** (see-through windows over a chapel)
or **Slash** (a diagonal divider and a diamond crest, coloured by army). Stored in `gPlaySt.config2.stat_style`; the save layout does
not change.

Glass and Slash are drawn for ordinary portraits only. With `half_body_portraits` on, the screen stays Classic
(`StatStyle_Current`).

## How it works

`Kernel/Wizardry/StatStyle/`:

- `gen.py` (`python3 -I gen.py`) draws `Gfx/Glass.png`, `Gfx/Slash.png` and `Source/StatStyleData.h`.
- `StatStyle_InitDisplay` replaces `StatScreen_InitDisplay` in `gProcScr_StatScreen`. For a custom style it ends
  the scrolling background, clears BG1 (the panel chrome) and puts the still backdrop on BG3.
- `DisplayLeftPanel` calls `StatStyle_ApplyPalette`, so Slash changes colour when you switch units.

The installer leaves the hook out when `CONFIG_INSTALL_STATSCREENFX` is on, which hooks the same step.

## Adding a style

Add it to `include/kernel/stat-style.h`, its image and palette to `gen.py`, its name and description to the end of
`Districts.txt`, and the cases in `StatStyle.c`. The row holds at most 8 styles (`stat_style:3`).
