# Silencer Red Flash

| Before (vanilla) | After (patched) |
|:---:|:---:|
| <img src="./Before.gif" alt="Vanilla FE8: the Assassin blurs, then the Silencer flashes purple" width="480"/> | <img src="./After.gif" alt="Patched: no blur, and the Silencer flashes red" width="480"/> |

*Joshua, as an Assassin, lands a Silencer (Lethality). Each GIF plays the attack once, then replays the moment before the attack and the flashes in slow motion.*

- **Red flashes.** The Silencer flashes are red, as in FE7, instead of purple. FE8 still has FE7's red palette, but takes 12 off its red and adds blue before loading it. This patch skips that step, so the palette is loaded as it is, which is what FE7's code does. The black blinks between the flashes are the same in both games and are kept.
- **No blur.** In vanilla, the Assassin's sprite jumps up to 16 pixels left and right for 20 frames before the strike. With this patch the attack starts right away, as a normal critical does, so a Silencer is 20 frames shorter.

Normal criticals, damage and the Silencer's activation rate don't change.

## Configuration

Both parts are on by default. To keep the vanilla version of one, put `//` in front of its line at the top of `Installer.event` before installing.

| Line | Effect |
|------|--------|
| `#define SILENCER_RED_FLASH` | Red flashes instead of purple |
| `#define SILENCER_NO_BLUR` | No side-to-side blur before the strike |

## Target ROM

- **FE8U (USA)** clean ROM
- Three instructions, rewritten in place (2 bytes each)
- Free space: none

## Build

There is nothing to build: `Installer.event` writes the three Thumb instructions directly.

## Installation

This folder is self-contained. It does not include `EAstdlib.event` or `Hack Installation.txt`. FEBuilder’s bundled Event Assembler is enough.

### FEBuilderGBA

1. Copy the `silencer_red_flash` folder (or download this standalone package).
2. Open a clean FE8U ROM in FEBuilder.
3. Go to **Advanced Editors → Insert EA**.
4. Click **Select File**, choose `Installer.event`, then click **Load Script**.

### Event Assembler

From a copy of clean `fe8.gba`, with this folder as the working directory:

```bash
ColorzCore A FE8 -input:Installer.event -output:/path/to/fe8-silencer-red-flash.gba
```

## Files

| File | Purpose |
|------|---------|
| `Installer.event` | EA installer: the two settings and the three instructions |
| `Before.gif`, `After.gif` | Preview |

## Hooks & Free Space

| Function | `ORG` | Vanilla | Patched |
|----------|-------|---------|---------|
| `EfxChillEffectBGCOL_Loop` | `$6E182` | `movs r6, #0` (starts the recolor loop) | `b 0x0806E1CE` (loads the palette) |
| `BattleAIS_ExecCommands`, command C2D | `$59508` | `bne 0x0805950C` (on a Silencer, start the blur) | `nop` (go on to the next frame) |
| `BattleAIS_ExecCommands`, command C52 | `$5964C` | `beq 0x08059686` (not a Silencer: next frame) | `b 0x08059686` (always the next frame) |

C2D is the command FE8's Assassin animations use. C52 is the one FE7's other Assassin animation uses. FE8 has no sprite data for C52, so on a Silencer vanilla reads an unset pointer. With `SILENCER_NO_BLUR` on, both commands do nothing.

**Free space:** none. No RAM.

## Conflicts

- Any patch that rewrites the instructions above, or replaces `EfxChillEffectBGCOL_Loop` or `BattleAIS_ExecCommands`.
- Custom animations that use C2D or C52 also lose the blur.

`Installer.event` uses `PROTECT` on each instruction. If another patch writes there, Event Assembler should report the conflicting write location.

## Limitations

- The flashes fill most of the screen with bright red for a few frames, as in FE7. Keep this in mind for photosensitive players.
- Map animations (battle animations off) don't show these effects and are not changed.

## Credits

Made for [C Skill System](https://github.com/JesterWizard/C-SkillSystem-Jester).
