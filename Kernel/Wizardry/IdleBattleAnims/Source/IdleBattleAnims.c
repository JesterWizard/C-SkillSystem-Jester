#include "common-chax.h"
#include "kernel-lib.h"
#include "constants/idle-battle-anims.h"

#include "ekrbattle.h"

/**
 * Idle battle animations: an animation's standing mode is one frame command, then C01, and the frame command runs
 * again every other game frame. While the unit waits there, point that command (in the battle's RAM copy of the
 * script) at the loop's current drawing. The interpreter then draws it and the battle uploads its sheet as for any
 * frame, and the battle's timing is vanilla's.
 *
 * A standing mode that opens with an intro (Nuramon's Archsage) has no C01: it stops on its last frame at the end of
 * the script. There the script is moved back one frame command, so that frame, now the idle's drawing, runs again.
 * (A C01 would replay the whole intro.)
 *
 * Data: Kernel/Wizardry/IdleBattleAnims/Data (Tools/banim/idle_anims.py). Documentation/Features/IdleBattleAnims.md.
 */

struct IdleBeat {
	const void *sheet;
	const void *oam_l;
	const void *oam_r;
};

/* An idle: its beats, in order. Most have 12; one that acts something out has more */
struct IdleLoop {
	u32 beat_count;
	struct IdleBeat beats[];
};

struct IdleBattleAnim {
	const void *stand_sheet; /* the sheet of the standing frame it replaces */
	u32 stand_oam; /* that frame's OBJ list offset */
	u32 stand_key; /* and what its OBJ list holds (ListKey): animations share sheets and offsets */
	const struct IdleLoop *loop;
};

/* Kernel/Wizardry/IdleBattleAnims/Data/IdleBattleAnimData.event; a null sheet ends it */
extern const struct IdleBattleAnim gIdleBattleAnims[];

/* A frame command: the word 0x86TTNNNN (T: flags, N: duration), its sheet, its OBJ list's offset in the OAM pool */
struct BanimFrameCommand {
	u32 command;
	const void *sheet;
	u32 oam_offset;
};

/* The command that ends a mode's script; the interpreter stays on it */
#define BANIM_SCRIPT_END 0x80000000

/* The drawings' OBJ lists all lie between these; the word before each list points at its idle's loop */
extern const u8 gIdleDrawingsStart[];
extern const u8 gIdleDrawingsEnd[];

/* Tools/banim/idle_anims.py list_key: the same for both sides' copies of an OBJ list */
static u32 ListKey(const u8 *oam)
{
	const u16 *entry;
	u32 key = 0;

	for (entry = (const u16 *)oam; entry[0] != 1 || entry[1] != 0; entry += 6) {
		key = key * 31 + entry[0]; /* attr0 */
		key = key * 31 + entry[2]; /* attr2 */
		key = key * 31 + entry[4]; /* y */
	}

	return key;
}

/* The loop of the idle whose standing frame, or one of whose drawings, the command draws */
static const struct IdleLoop *FindLoop(const struct BanimFrameCommand *frame, const u8 *pool)
{
	const u8 *oam = pool + frame->oam_offset;
	const struct IdleBattleAnim *idle;

	if ((frame->command >> 24) != 0x86)
		return NULL;

	if (oam > gIdleDrawingsStart && oam < gIdleDrawingsEnd)
		return ((const struct IdleLoop *const *)oam)[-1];

	for (idle = gIdleBattleAnims; idle->stand_sheet != NULL; idle++)
		if (frame->sheet == idle->stand_sheet && frame->oam_offset == idle->stand_oam &&
		    ListKey(oam) == idle->stand_key)
			return idle->loop;

	return NULL;
}

/* Called while a unit's front anim waits on C01 or has reached the end of its script (BanimSwitch_HookOnMain) */
void IdleBattleAnims_Tick(struct Anim *anim)
{
	struct BanimFrameCommand *frame = (struct BanimFrameCommand *)anim->pScrStart;
	const struct IdleLoop *loop;
	const struct IdleBeat *beat;
	const u8 *pool = anim->pSpriteDataPool;
	bool left = GetAnimPosition(anim) == EKR_POS_L;
	bool ended = *anim->pScrCurrent == BANIM_SCRIPT_END;

	if (!gpKernelDesignerConfig->idle_battle_anims || gPlaySt.config2.idle_battle_anims_off)
		return;

	if (ended)
		frame = (struct BanimFrameCommand *)anim->pScrCurrent - 1;

	loop = FindLoop(frame, pool);
	if (loop == NULL)
		return;

	beat = &loop->beats[DivRem(Div(GetGameClock(), IDLE_ANIM_BEAT_TICKS), loop->beat_count)];
	frame->sheet = beat->sheet;
	/* The interpreter adds the pool's address back, so the offset may wrap to reach ROM */
	frame->oam_offset = (const u8 *)(left ? beat->oam_l : beat->oam_r) - pool;

	if (ended)
		anim->pScrCurrent = (const u32 *)frame;
}
