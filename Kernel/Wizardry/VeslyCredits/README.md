# Credits roll

A scrolling credits roll drawn over darkened backgrounds and CGs.

**Original author: [Vesly](https://github.com/Veslyquix).** The feature and its code are Vesly's:
<https://github.com/Veslyquix/ASM/tree/main/Credits>. This folder is that code adapted to the C Skill System (FE8U).

## Files

| File | Contents |
|---|---|
| `CreditsRoll.event` | The roll: which text goes over which image. Edit this one. |
| `VeslyCredits_Installer.event` | Settings and includes. |
| `C_Code.c` | The code. `C_Code.lyn.event` is its committed build output. |
| `LynJump.event` | Replaces vanilla `DisplayCGfx`, so each CG id shows its own CG. |

## Usage

1. Edit `CreditsRoll.event` and build.
2. Call it from a chapter's events:

   ```c
   ASMC(StartCreditsProc_ASMC)
   ```

   The event waits until the roll ends. The screen fades to black and the map is shown again.

The roll only runs when `.vesly_credits_cgs` is on in `Data/DesignerConfig/designer-config.c` (it is by default).
No event in the campaign calls it yet.

Holding A or B scrolls faster.

## Writing the roll

`gCreditsData` is a list of entries, ended by `CreditsEnd`. Each entry is a header, a body and an image:

| Entry | Image |
|---|---|
| `CreditsEntryBG(header, body, bgId)` | a conversation background |
| `CreditsEntryCG(header, body, cgId)` | a CG |
| `CreditsEntry(header, body)` | keeps the current image |
| `CreditsGap` | a screenful of blank lines, so the text scrolls off before the next image |

`CreditsEntryBG` and `CreditsEntryCG` take an optional fourth value, the image's brightness under the text, from
`0x01` to `0xFF` (`0x100` would be full). Without it, `DarkenAmount` is used.

The image changes when an entry starts being read, which is why the sample roll puts a `CreditsGap` after each one.

### Text

Strings end with `BYTE 0`. `BYTE 1` starts a new line.

- **Headers** (big font): letters, spaces, `-` and `.` only. Anything else, digits included, shows as `X`. At most
  16 characters per line; the rest of the line is dropped.
- **Body** (normal font): digits and punctuation work. Long lines wrap onto an indented line.
- A string cannot be empty. Use two spaces.

### Settings

In `VeslyCredits_Installer.event`:

| Label | Default | Meaning |
|---|---|---|
| `DefaultSpeed` | 3 | frames per scroll step |
| `HeldButtonSpeed` | 1 | frames per scroll step while A or B is held |
| `Width_BigChar` | 14 | header letter spacing in pixels (above 15, 16 characters no longer fit) |
| `DarkenAmount` | `0x60` | image brightness under the text |
| `SkipWithStartEnabled` | 0 | 1: Start ends the roll |

## Images

All images are 240x160.

### Backgrounds (`CreditsEntryBG`)

`bgId` is an index into the conversation background table, the one `TEXT_BG` events use.

| Kind | Where | Restrictions |
|---|---|---|
| Vanilla | `0x00`-`0x34` | none |
| Black | `0x35` | none |
| Random vanilla | `0x37` | a new one of `0x00`-`0x34` each time |
| Custom 16-colour-palette | added to the table | the vanilla format: LZ77 4bpp tiles, a 30x20 tile map, up to 8 palettes of 16 colours |
| Custom 224-colour | `0x38` and up | flag `1` in the table |
| Custom 256-colour | added to the table | flag `0` in the table |

The custom entries are in `Kernel/Wizardry/Backgrounds_224_256_Colors/gfx/BG/BG.event`. See
[Max Color Backgrounds](../../../Documentation/Features/MaxColorBackgrounds.md) for how to convert and add one.

- 224- and 256-colour backgrounds need `.max_color_backgrounds` on (the default). With it off, showing one breaks
  the game.
- They fade through black. Other images crossfade into each other.
- No 256-colour background is in the table at present, so that kind is untested.

### CGs (`CreditsEntryCG`)

`cgId` is an index into the CG table (the pointer at `0x80B65F0`). Vanilla has CGs `0`-`9`.

- A custom CG must be in the vanilla CG format: a list of 10 LZ77 4bpp tile strips of 256x16 pixels, a tile map
  and up to 8 palettes of 16 colours. Adding one means repointing the CG table with a longer copy.
- There are no 224- or 256-colour CGs here. Add a high-colour picture as a **background** instead.

`bgId` and `cgId` are one byte each, and `0xFF` means "no change".
