# Stat screen styles

Options screen, **Stat Screen** row. LEFT and RIGHT pick a style, and the next stat screen you open uses it.
The choice is stored in `gPlaySt.config2.stat_style`, so it is kept with the save; the save layout does not change.
**Classic** is the default, and is the stat screen as it was before this feature.

## The styles

| Style | Portrait | What it looks like |
|---|---|---|
| Classic | left | The usual screen. |
| Glass | left | See-through windows over a chapel. |
| Slash | left | A wedge in the army's colour, cut by a gold diagonal; a blue diamond crest under an ordinary portrait. |
| Stone | left | A lit panel behind the portrait, a flagged stone floor behind the pages. |
| Mirror | right | Pages on the left, the portrait and its labels on the right. |
| Arch | middle | The portrait in an arch with the page on both sides of it, in the army's colour. |
| Mural | right | Mirrored, with see-through windows over a green wall. |

## Ordinary and half body portraits

Every style but Classic has two layouts, picked by the unit on screen (`StatStyle_IsHalfBody`): a face with half
body art, with `half_body_portraits` on, gets the large art, and any other face gets the ordinary layout. It
switches as you move between units.

Beside a half body:

- Pages have 15 tiles instead of 18.
- The name, class, LV and HP sit under the art. The map sprite, its platform and the prestige stars are not shown.
- Arch puts the portrait at the left, because a 128 pixel wide portrait does not fit between two halves of a page.

## Arch's two layouts

- Stats, Items, Weapon & Skills, Support and Magic are split around the portrait, and the name, class, LV and HP
  share a bar at the bottom. EXP is not shown.
- Pages too wide to split (Promotions, Growths, Skill Tree, Personal Data) move the arch to the left, and only the
  name and class stay in the bar.

## How it works

`Kernel/Wizardry/StatStyle/`:

- `gen.py` (`python3 -I gen.py`) draws the backdrops in `Gfx/` and `Source/StatStyleData.h` (palettes, and the
  tile maps of the half body backdrops). It reads its pictures from `Contents/External/StatScreenfx/Gfx/`.
- `sStyles` in `Source/StatStyle.c` lists each style's name, layout and backdrops.
- `StatStyle_InitDisplay` replaces `StatScreen_InitDisplay` in `gProcScr_StatScreen`. For a custom style it ends
  the scrolling background and clears BG1 (the panel chrome).
- `DisplayLeftPanel` calls `StatStyle_DrawUnit` (backdrop and art) before it draws the labels, and
  `StatStyle_FinishPanel` after.
- `DisplayPage` calls `StatStyle_LayoutPage` once a page is drawn.
- `StatStyle_HoldPanel` runs every frame and puts back what vanilla's page copies and slides overwrite.
- `StatStyle_MovePoint` moves the help box's cursor and icons with whatever they point at. The page's name, arrows
  and number use `StatStyle_TitleShiftX`.

Layouts:

- **Mirrored:** BG0 and BG2 are scrolled sideways (`BgOffCtrl_OnLoop` keeps the scroll), which brings the page to
  the left edge. The panel's map columns are rotated by two so that they appear on the right.
- **Arch:** `SplitPage` cuts each page into blocks (the `sSplit*` tables) and places them on both sides. An
  ordinary face moves from BG2 to BG1, which can be scrolled on its own.
- **Half body:** the art is BG tiles on BG1 (`sHalfPieces`, the pieces of `RightMugOAM`) at `0x600B000`, and the
  backdrop's tiles follow at `0x600D000`, so a half body backdrop may use 384 different tiles at most.
  `NarrowPage` takes three tile columns out of each drawn page (the `sNarrow*` tables).

A new or re-laid-out page needs its columns checked in the `sNarrow*` tables and, if it is one of the split pages,
the `sSplit*` tables.

SELECT's growth toggle writes over the page where vanilla places it, so in a layout that moves pages
`ToggleUnitPage` redraws the page there first and lays it out again after.

The installer leaves the `InitDisplay` hook out when `CONFIG_INSTALL_STATSCREENFX` is on, which hooks the same step.

## Adding a style

1. Add it before `STAT_STYLE_COUNT` in `include/kernel/stat-style.h`.
2. Draw its backdrops in `gen.py`, and add their images to `StatStyle_Installer.event`.
3. Add its name and description to the end of `Contents/Texts/Source/texts/Districts.txt`.
4. Add its row to `sStyles` in `StatStyle.c`, with a plain, mirrored or centred layout.

The row holds at most 8 styles (`stat_style:3`), and 7 are used.
