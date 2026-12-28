# Credits rolls

Two scrolling credits rolls. The original credits code is by **[Vesly](https://github.com/Veslyquix/ASM/tree/main/Credits)**.

Text, pictures and settings are all in `VeslyCredits_Installer.event`.

| Roll | Looks like | Start it with |
|---|---|---|
| Vesly's | big headers over darkened backgrounds and CGs | `ASMC(StartCreditsProc_ASMC)` |
| Staff | FE8's end credits | `ASMC(StartStaffCredits)` |

See [Credits.md](../../../Documentation/Features/Credits.md) for a preview.

**To replace vanilla's end credits** with the staff roll, uncomment `#define OverrideEndCredits` in
`VeslyCredits_Installer.event`. This campaign has no route split, so vanilla would show no credits at its end: with
the override on, the roll plays there too, before "Fin".

Holding A or B scrolls faster. No event in the campaign starts either roll yet.

## Vesly's roll

It needs `.vesly_credits_cgs` on in the designer config (it is by default).

| Entry | Image behind the text |
|---|---|
| `CreditsEntryBG(header, body, bgId)` | a conversation background |
| `CreditsEntryCG(header, body, cgId)` | a CG |
| `CreditsEntry(header, body)` | the one already shown |
| `CreditsGap` | a screen of blank lines, to put before the next image |

End the list with `CreditsEnd`. Strings end with `BYTE 0`, and `BYTE 1` starts a new line.
Headers take only letters, spaces, `-` and `.`, up to 16 per line.
## Staff roll

Its commands are listed in the installer. Its code is `Standalone/credits_roll/Source/StaffCredits.c`, and it shares the
test pictures in `Standalone/credits_roll/Images` ([their credits](../../../Standalone/credits_roll/README.md#pictures)).

## Images

All images are 240x160.

| Image | Vesly's roll | Staff roll |
|---|---|---|
| CGs | vanilla `0`-`9`, or your own in the vanilla CG format (10 strips of 16 colour tiles, up to 8 palettes) | same |
| Backgrounds | vanilla `0x00`-`0x35`, `0x37` (random), or your own 16-colour-palette ones | vanilla and 16-colour-palette only |
| 224 and 256 colours | [Max Color Backgrounds](../../../Documentation/Features/MaxColorBackgrounds.md) (needs `.max_color_backgrounds`; 256 is untested) | [StaffPicture](../../../Standalone/credits_roll/README.md#pictures) |
