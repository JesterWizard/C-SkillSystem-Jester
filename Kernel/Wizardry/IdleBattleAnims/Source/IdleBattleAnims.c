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
	u32 stand_oam; /* that frame's OBJ list offset */
	u32 stand_key; /* and what its OBJ list holds (ListKey): animations share sheets and offsets */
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

/* The drawings' OBJ lists all lie between these; the word before each list points at its idle's beats */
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

/* The beats of the idle whose standing frame, or one of whose drawings, the command draws */
static const struct IdleBeat *FindBeats(const struct BanimFrameCommand *frame, const u8 *pool)
{
	const u8 *oam = pool + frame->oam_offset;
	const struct IdleBattleAnim *idle;

	if ((frame->command >> 24) != 0x86)
		return NULL;

	if (oam > gIdleDrawingsStart && oam < gIdleDrawingsEnd)
		return ((const struct IdleBeat *const *)oam)[-1];

	for (idle = gIdleBattleAnims; idle->stand_sheet != NULL; idle++)
		if (frame->sheet == idle->stand_sheet && frame->oam_offset == idle->stand_oam &&
		    ListKey(oam) == idle->stand_key)
			return idle->beats;

	return NULL;
}

/* Called while a unit's front anim waits on C01 (BanimSwitch_HookOnMain) */
void IdleBattleAnims_Tick(struct Anim *anim)
{
	struct BanimFrameCommand *frame = (struct BanimFrameCommand *)anim->pScrStart;
	const struct IdleBeat *beats, *beat;
	const u8 *pool = anim->pSpriteDataPool;
	bool left = GetAnimPosition(anim) == EKR_POS_L;

	if (!gpKernelDesignerConfig->idle_battle_anims || gPlaySt.config2.idle_battle_anims_off)
		return;

	beats = FindBeats(frame, pool);
	if (beats == NULL)
		return;

	beat = &beats[DivRem(Div(GetGameClock(), IDLE_ANIM_BEAT_TICKS), IDLE_ANIM_BEATS)];
	frame->sheet = beat->sheet;
	/* The interpreter adds the pool's address back, so the offset may wrap to reach ROM */
	frame->oam_offset = (const u8 *)(left ? beat->oam_l : beat->oam_r) - pool;
}
