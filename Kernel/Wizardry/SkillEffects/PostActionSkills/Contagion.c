#include "common-chax.h"
#include "debuff.h"
#include "kernel-lib.h"
#include "skill-system.h"
#include "battle-system.h"
#include "constants/items.h"
#include "constants/skills.h"

#if defined(SID_Contagion) && (COMMON_SKILL_VALID(SID_Contagion))

STATIC_DECLAR bool IsContagionDebuff(int status)
{
	if (status <= UNIT_STATUS_NONE || status >= NEW_UNIT_STATUS_MAX)
		return false;

	return IsDebuff(status);
}

STATIC_DECLAR void Contagion_SpreadStatus(struct Unit *source, struct Unit *target, int status)
{
	int i;

	if (!UNIT_IS_VALID(source) || !UNIT_IS_VALID(target) || !IsContagionDebuff(status))
		return;

	for (i = 0; i < ARRAY_COUNT_RANGE1x1; i++) {
		struct Unit *adj = GetUnitAtPosition(
			target->xPos + gVecs_1x1[i].x,
			target->yPos + gVecs_1x1[i].y);

		if (!UnitOnMapAvaliable(adj) || adj == target)
			continue;

		if (AreUnitsAllied(source->index, adj->index))
			continue;

		SetUnitStatus(adj, status);
	}
}

STATIC_DECLAR void Contagion_SpreadCure(struct Unit *source, struct Unit *target)
{
	int i;

	if (!UNIT_IS_VALID(source) || !UNIT_IS_VALID(target))
		return;

	for (i = 0; i < ARRAY_COUNT_RANGE1x1; i++) {
		struct Unit *adj = GetUnitAtPosition(
			target->xPos + gVecs_1x1[i].x,
			target->yPos + gVecs_1x1[i].y);

		if (!UnitOnMapAvaliable(adj) || adj == target)
			continue;

		if (!AreUnitsAllied(source->index, adj->index))
			continue;

		RemoveUnitNegativeStatus(adj);
	}
}

#endif

bool PostAction_Contagion(ProcPtr parent)
{
#if defined(SID_Contagion) && (COMMON_SKILL_VALID(SID_Contagion))
	struct Unit *target;
	int status;

	if (!UnitAvaliable(gActiveUnit) || UNIT_STONED(gActiveUnit))
		return false;

	if (!SkillListTester(gActiveUnit, SID_Contagion))
		return false;

	switch (gActionData.unitActionType) {
	case UNIT_ACTION_COMBAT:
	case CONFIG_UNIT_ACTION_EXPA_GaidenMagicCombat:
		target = GetUnit(gActionData.targetIndex);
		if (!UNIT_IS_VALID(target))
			return false;

		Contagion_SpreadStatus(gActiveUnit, target, gBattleTarget.statusOut);
		break;

	case UNIT_ACTION_STAFF:
	case CONFIG_UNIT_ACTION_EXPA_GaidenMagicStaff:
		target = GetUnit(gActionData.targetIndex);
		if (!UNIT_IS_VALID(target))
			return false;

		status = GetItemIndex(GetItemFromSlot(gActiveUnit, gActionData.itemSlotIndex));
		if (status == ITEM_STAFF_RESTORE) {
			if (AreUnitsAllied(gActiveUnit->index, target->index))
				Contagion_SpreadCure(gActiveUnit, target);
		} else {
			Contagion_SpreadStatus(gActiveUnit, target, gBattleTarget.statusOut);
		}
		break;

	case CONFIG_UNIT_ACTION_EXPA_ExecSkill:
		target = GetUnit(gActionData.targetIndex);
		if (!UNIT_IS_VALID(target))
			return false;

		Contagion_SpreadStatus(gActiveUnit, target, GetUnitStatusIndex(target));
		break;

	default:
		break;
	}
#endif

	return false;
}
