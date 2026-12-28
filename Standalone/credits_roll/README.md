# Credits Roll

<p align="center">
  <img src="../../Documentation/Gifs/Credits.gif" alt="The credits roll" width="480"/>
</p>

End credits in the style of FE8's, over your own 256-colour pictures. It can replace vanilla's end credits.

The original credits code is by **[Vesly](https://github.com/Veslyquix/ASM/tree/main/Credits)**.

## Install

On a clean FE8U ROM, in FEBuilderGBA: **Advanced Editors → Insert EA**, choose `Installer.event`, **Load Script**.
Nothing needs compiling.

With Event Assembler, from this folder:

```bash
EA=../../Tools/EventAssembler   # wherever your Event Assembler is
printf '#include "Extensions/Hack Installation.txt"\n#include "EAstdlib.event"\nORG $1000000\n#include "Installer.event"\n' > _install.event
$EA/ColorzCore A FE8 -I:$EA -input:_install.event -output:/path/to/your-copy-of-fe8.gba
```

`$1000000` is free on a clean ROM. In an edited ROM, use free space.

## Change it

`Installer.event` is the only file to edit. The settings are at the top, then the credits (`StaffName("..")` and so
on), then the pictures. Delete `#define OverrideEndCredits` to keep vanilla's end credits.

The roll also runs from any event with `ASMC(StartStaffCredits)`.

## Pictures

The installer links PNG files directly. To make one from any image:

```bash
python3 png2picture.py photo.jpg Images/photo.png    # needs Pillow
```

This crops the image to 3:2, scales it to 240x160 with bilinear filtering and dithers it to up to 255 colours plus
black, which hides the banding of the GBA's colours. Then add it to the pictures at the bottom of `Installer.event`.

The PNG is saved uncompressed so the game can read it as it is. If you edit one in an image editor, run
`png2picture.py` on it again; otherwise it shows as black.

The test pictures are Ubuntu 24.04 wallpapers, cropped and recoloured for the GBA, under
[CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/): *Fuji san* by amaral, *Northern Lights* by mizuno and
*Monument Valley* by orbitelambda.

You can also use vanilla CGs (`StaffCG(n)`) and 16-colour conversation backgrounds (`StaffBG(n)`).

## Technical

- Hook: `StartEndingCredits` at `$C4878` (8 bytes), only with `OverrideEndCredits`.
- Free space: wherever Insert EA (or your `ORG`) puts it; see [Free space](../README.md#free-space).
- Conflicts: anything else that replaces `StartEndingCredits`.
- With the override on, the screen is black when the roll ends, as after vanilla's.
- Letters that FE8's staff roll never draws (G, P, Q, V, X, Z, g, q, x, digits and punctuation) were drawn to match.
  `staff_font.py` builds `Source/StaffFont.h` from a clean `fe8.gba`.
- Run `make` only after editing `Source/StaffCredits.c`.
