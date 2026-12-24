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
 * Data: Kernel/Wizardry/IdleBattleAnims/Data (Tools/banim/idle_anims.py). Documentation/Features/IdleBattleAnims.md.
 */

struct IdleBeat {
	const void *sheet;
	const void *oam_l;
	const void *oam_r;
};

struct IdleBattleAnim {
	const void *stand_sheet; /* the sheet of the standing frame it replaces */
	u32 stand_oam; /* and that frame's OBJ list offset */
	const struct IdleBeat *beats;
};

/* Kernel/Wizardry/IdleBattleAnims/Data/IdleBattleAnimData.event; a null sheet ends it */
extern const struct IdleBattleAnim gIdleBattleAnims[];

/* A frame command: the word 0x86TTNNNN (T: flags, N: duration), its sheet, its OBJ list's offset in the OAM pool */
struct BanimFrameCommand {
	u32 command;
	const void *sheet;
	u32 oam_offset;
};

/* The idle whose standing frame, or one of whose drawings, the command draws */
static const struct IdleBattleAnim *FindIdle(const struct BanimFrameCommand *frame, const u8 *pool, bool left)
{
	const void *oam = pool + frame->oam_offset;
	const struct IdleBattleAnim *idle;
	int i;

	if ((frame->command >> 24) != 0x86)
		return NULL;

	for (idle = gIdleBattleAnims; idle->stand_sheet != NULL; idle++) {
		if (frame->sheet == idle->stand_sheet && frame->oam_offset == idle->stand_oam)
			return idle;

		for (i = 0; i < IDLE_ANIM_BEATS; i++)
			if (oam == (left ? idle->beats[i].oam_l : idle->beats[i].oam_r))
				return idle;
	}

	return NULL;
}

/* Called while a unit's front anim waits on C01 (BanimSwitch_HookOnMain) */
void IdleBattleAnims_Tick(struct Anim *anim)
{
	struct BanimFrameCommand *frame = (struct BanimFrameCommand *)anim->pScrStart;
	const struct IdleBattleAnim *idle;
	const struct IdleBeat *beat;
	const u8 *pool = anim->pSpriteDataPool;
	bool left = GetAnimPosition(anim) == EKR_POS_L;

	if (!gpKernelDesignerConfig->idle_battle_anims || gPlaySt.config2.idle_battle_anims_off)
		return;

	idle = FindIdle(frame, pool, left);
	if (idle == NULL)
		return;

	beat = &idle->beats[DivRem(Div(GetGameClock(), IDLE_ANIM_BEAT_TICKS), IDLE_ANIM_BEATS)];
	frame->sheet = beat->sheet;
	/* The interpreter adds the pool's address back, so the offset may wrap to reach ROM */
	frame->oam_offset = (const u8 *)(left ? beat->oam_l : beat->oam_r) - pool;
}
