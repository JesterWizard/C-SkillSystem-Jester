#include "common-chax.h"
#include "kernel-lib.h"
#include "constants/eirika-idle.h"

#include "ekrbattle.h"

/**
 * Eirika's Lord idle: her sword animation's standing mode is one frame command, then C01, and the frame command runs
 * again every other game frame. While the unit waits there, point that command (in the battle's RAM copy of the
 * script) at the loop's current drawing. The interpreter then draws it and the battle uploads its sheet as for any
 * frame, and the battle's timing is vanilla's.
 *
 * Data: Kernel/Wizardry/EirikaIdle/Data (Tools/banim/eirika_idle.py). Documentation/Features/EirikaIdle.md.
 */

struct EirikaIdleBeat {
	const void *sheet;
	const void *oam_l;
	const void *oam_r;
};

/* Kernel/Wizardry/EirikaIdle/Data/EirikaIdleData.event */
extern const void *const gpEirikaIdleStandSheet[];
extern const struct EirikaIdleBeat gEirikaIdleBeats[];

/* A frame command: the word 0x86TTNNNN (T: flags, N: duration), its sheet, its OBJ list's offset in the OAM pool */
struct BanimFrameCommand {
	u32 command;
	const void *sheet;
	u32 oam_offset;
};

/* Does the command draw vanilla's standing frame, or one of the idle's? */
static bool IsStandingCommand(const struct BanimFrameCommand *frame, const u8 *pool, bool left)
{
	const void *oam = pool + frame->oam_offset;
	int i;

	if ((frame->command >> 24) != 0x86)
		return false;

	if (frame->sheet == gpEirikaIdleStandSheet[0] && frame->oam_offset == 0)
		return true;

	for (i = 0; i < EIRIKA_IDLE_BEATS; i++)
		if (oam == (left ? gEirikaIdleBeats[i].oam_l : gEirikaIdleBeats[i].oam_r))
			return true;

	return false;
}

/* Called while a unit's front anim waits on C01 (BanimSwitch_HookOnMain) */
void EirikaIdle_Tick(struct Anim *anim)
{
	struct BanimFrameCommand *frame = (struct BanimFrameCommand *)anim->pScrStart;
	const struct EirikaIdleBeat *beat;
	const u8 *pool = anim->pSpriteDataPool;
	bool left = GetAnimPosition(anim) == EKR_POS_L;

	if (!gpKernelDesignerConfig->eirika_idle_anim || gPlaySt.config2.eirika_idle_off)
		return;

	if (!IsStandingCommand(frame, pool, left))
		return;

	beat = &gEirikaIdleBeats[DivRem(Div(GetGameClock(), EIRIKA_IDLE_BEAT_TICKS), EIRIKA_IDLE_BEATS)];
	frame->sheet = beat->sheet;
	/* The interpreter adds the pool's address back, so the offset may wrap to reach ROM */
	frame->oam_offset = (const u8 *)(left ? beat->oam_l : beat->oam_r) - pool;
}
