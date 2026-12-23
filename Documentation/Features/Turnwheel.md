# Turnwheel (prototype)

Rewind to before an earlier action, in the style of Three Houses' Divine Pulse. The map menu row **Turnwheel** lists the
actions taken, newest first ("T2 Eirika Attack", "T1 End turn"), seven to a page. Picking one reloads the chapter as it
was before that action, with the same RNG state, so repeating the same moves gives the same results.

- **Rewinds per chapter:** `turnwheel_uses` in `Data/DesignerConfig/designer-config.c` (3). 0 turns the feature off.
- **Code:** `Kernel/Wizardry/Turnwheel/Source/Turnwheel.c`, `include/kernel/turnwheel.h`.

## How it works

The game writes a suspend save as you play, so before each write the SRAM copy still holds the previous state.
`WriteSuspendSave` passes every chunk through `Turnwheel_SaveChunk`, which keeps only the old bytes that changed.
A rewind writes those bytes back, rewrites the block's checksum and runs vanilla's resume path (label 8 of
`gProcScr_GameControl`) from inside the map.

An entry ends at a save the player can act from that changed a unit. When the last unit's action is about to end the
turn by itself, that point is not offered (the turn would only end again), so the action and the other armies' phases
are one entry.

## RAM

The journal is 2,604 bytes: a new 0x180 block in the main pool, `sReservedOldLearnedSkills` except FreeMovement's bytes
at `0x2028920`-`0x2028953`, and `sStatDebuffStatusAllyOldSlot`. No address moves. When it fills, the oldest actions are
dropped. An action too big for it on its own clears the history.

The smoke tests were run with marker bytes in these blocks and the feature off: nothing else wrote a byte into them
(they were only ever zeroed together by a full RAM clear at a reset).

## Limits

- The history is in RAM: a power off or reset loses it. The rewinds used are kept with the suspend save, in the bytes
  after its chunk table (no save layout change).
- Tutorial maps and real-time battle have no Turnwheel.
- With "no suspend in AI phase" on, an enemy phase is saved only at its end.
- The bytes after the chunk tables (Bestiary, Skill Codex and so on) are not rewound.
- There is no preview of the map while picking.
