#include "common-chax.h"
#include "bmcontainer.h"
#include "prepscreen.h"
#include "map-anims.h"
#include "playst-expa.h"
#include "skill-system.h"
#include "constants/skills.h"
#include "constants/texts.h"

#ifndef CONFIG_UNIT_ACTION_EXPA_ExecSkill
    #define CONFIG_UNIT_ACTION_EXPA_ExecSkill 20
#endif

#if defined(SID_Airdrop) && (COMMON_SKILL_VALID(SID_Airdrop))

STATIC_DECLAR void AddTargetForAirdrop(struct Unit *unit)
{
	if (!UnitOnMapAvaliable(unit) || unit == gActiveUnit)
		return;

	if (!AreUnitsAllied(gActiveUnit->index, unit->index))
		return;

	if (unit->state & (US_RESCUING | US_RESCUED | US_IN_BALLISTA))
		return;

	AddTarget(unit->xPos, unit->yPos, unit->index, 1);
}

STATIC_DECLAR void MakeTargetListForAirdrop(struct Unit *unit)
{
	gSubjectUnit = unit;

	InitTargets(unit->xPos, unit->yPos);

	FOR_UNITS_ONMAP_ALL(unit_iter, {
		AddTargetForAirdrop(unit_iter);
	})
}

u8 Airdrop_Usability(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;

	if (gActiveUnit->state & (US_CANTOING | US_IN_BALLISTA | US_RESCUING))
		return MENU_NOTSHOWN;

	if (PlayStExpa_CheckBit(PLAYSTEXPA_BIT_Airdrop_Used))
		return MENU_NOTSHOWN;

	if (GetConvoyItemCount() == 0)
		return MENU_DISABLED;

	if (!HasSelectTarget(gActiveUnit, MakeTargetListForAirdrop))
		return MENU_DISABLED;

	return MENU_ENABLED;
}

STATIC_DECLAR u8 Airdrop_OnSelectTarget(ProcPtr proc, struct SelectTarget *target)
{
	gActionData.targetIndex = target->uid;

	gActionData.xOther = target->x;
	gActionData.yOther = target->y;

	HideMoveRangeGraphics();

	BG_Fill(gBG2TilemapBuffer, 0);
	BG_EnableSyncByMask(BG2_SYNC_BIT);

	gActionData.unk08 = SID_Airdrop;
	gActionData.unitActionType = CONFIG_UNIT_ACTION_EXPA_ExecSkill;

	return TARGETSELECTION_ACTION_ENDFAST | TARGETSELECTION_ACTION_END |
		TARGETSELECTION_ACTION_SE_6A | TARGETSELECTION_ACTION_CLEARBGS;
}

u8 Airdrop_OnSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	if (item->availability == MENU_DISABLED) {
		MenuFrozenHelpBox(menu, MSG_SKILL_CommonFail);
		return MENU_ACT_SND6B;
	}

	ClearBg0Bg1();

	MakeTargetListForAirdrop(gActiveUnit);
	BmMapFill(gBmMapMovement, -1);

	StartSubtitleHelp(
		NewTargetSelection_Specialized(&gSelectInfo_PutTrap, Airdrop_OnSelectTarget),
		GetStringFromIndex(MSG_SKILL_Common_Target));

	PlaySoundEffect(0x6A);
	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A;
}

struct AirdropProc {
	PROC_HEADER;

	struct Unit *actor;
	struct Unit *target;
	u16 saved_unk08;
	u8 saved_action_type;
};

STATIC_DECLAR void Airdrop_StartSupply(ProcPtr proc)
{
	struct AirdropProc *p = (void *)proc;

	p->actor = gActiveUnit;

	gActiveUnit = p->target;
	gActiveUnitId = p->target->index;
	gActiveUnitMoveOrigin.x = p->target->xPos;
	gActiveUnitMoveOrigin.y = p->target->yPos;

	gActionData.xMove = p->target->xPos;
	gActionData.yMove = p->target->yPos;
	gActionData.subjectIndex = p->target->index;
	gActionData.itemSlotIndex = -1;
	gActionData.moveCount = 0;

	StartBmSupply(p->target, proc);
}

STATIC_DECLAR void Airdrop_WaitSupply(ProcPtr proc)
{
	if (Proc_Find(ProcScr_PrepItemSupplyScreen))
		return;

	Proc_Break(proc);
}

STATIC_DECLAR void Airdrop_EndSupply(ProcPtr proc)
{
	struct AirdropProc *p = (void *)proc;

	gActiveUnit = p->actor;
	gActiveUnitId = p->actor->index;
	gActionData.subjectIndex = p->actor->index;
	gActionData.unitActionType = p->saved_action_type;
	gActionData.unk08 = p->saved_unk08;
}

STATIC_DECLAR const struct ProcCmd ProcScr_Airdrop[] = {
	PROC_CALL(Airdrop_StartSupply),
	PROC_YIELD,
	PROC_REPEAT(Airdrop_WaitSupply),
	PROC_CALL(Airdrop_EndSupply),
	PROC_END,
};

bool Action_Airdrop(ProcPtr parent)
{
	struct AirdropProc *proc;
	struct Unit *target = GetUnit(gActionData.targetIndex);

	if (!UNIT_IS_VALID(target))
		return false;

	proc = Proc_StartBlocking(ProcScr_Airdrop, parent);
	proc->target = target;
	proc->saved_unk08 = gActionData.unk08;
	proc->saved_action_type = gActionData.unitActionType;

	PlayStExpa_SetBit(PLAYSTEXPA_BIT_Airdrop_Used);
	return true;
}

#endif
