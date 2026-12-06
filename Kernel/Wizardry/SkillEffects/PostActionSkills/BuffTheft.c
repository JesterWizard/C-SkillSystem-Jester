#include "common-chax.h"
#include "debuff.h"
#include "kernel-lib.h"
#include "skill-system.h"
#include "battle-system.h"
#include "constants/skills.h"

#if defined(SID_BuffTheft) && (COMMON_SKILL_VALID(SID_BuffTheft))

STATIC_DECLAR bool UnitHasPositiveStatBuffs(struct Unit *unit)
{
	int i;
	struct StatDebuffStatus *stat;

	if (!UNIT_IS_VALID(unit))
		return false;

	stat = GetUnitStatDebuffStatus(unit);
	for (i = UNIT_STAT_DEBUFF_IDX_START; i < UNIT_STAT_DEBUFF_MAX_REAL; i++) {
		if (!_BIT_CHK(stat->st.bitmask, i))
			continue;

		if (gpStatDebuffInfos[i].positive_type == STATUS_DEBUFF_POSITIVE)
			return true;
	}

	return false;
}

STATIC_DECLAR void StealPositiveStatBuffs(struct Unit *from, struct Unit *to)
{
	int i;
	struct StatDebuffStatus *stat;

	if (!UNIT_IS_VALID(from) || !UNIT_IS_VALID(to))
		return;

	stat = GetUnitStatDebuffStatus(from);
	for (i = UNIT_STAT_DEBUFF_IDX_START; i < UNIT_STAT_DEBUFF_MAX_REAL; i++) {
		if (!_BIT_CHK(stat->st.bitmask, i))
			continue;

		if (gpStatDebuffInfos[i].positive_type != STATUS_DEBUFF_POSITIVE)
			continue;

		ClearUnitStatDebuff(from, i);
		SetUnitStatDebuff(to, i);
	}
}

#endif

bool PostAction_BuffTheft(ProcPtr parent)
{
#if defined(SID_BuffTheft) && (COMMON_SKILL_VALID(SID_BuffTheft))
	struct Unit *target;
	bool skip;

	if (!UnitAvaliable(gActiveUnit) || UNIT_STONED(gActiveUnit))
		return false;

	switch (gActionData.unitActionType) {
	case UNIT_ACTION_COMBAT:
	case CONFIG_UNIT_ACTION_EXPA_GaidenMagicCombat:
		break;

	default:
		return false;
	}

	if (!gBattleActorGlobalFlag.enemy_defeated)
		return false;

	if (!SkillListTester(gActiveUnit, SID_BuffTheft))
		return false;

	if (UnitHasPositiveStatBuffs(gActiveUnit))
		return false;

	target = GetUnit(gActionData.targetIndex);
	if (!UNIT_IS_VALID(target) || !UnitHasPositiveStatBuffs(target))
		return false;

	StealPositiveStatBuffs(target, gActiveUnit);

	skip = CheckKernelHookSkippingFlag();
	if (!skip)
		NewMuSkillAnimOnActiveUnitWithDeamon(parent, SID_BuffTheft, NULL, NULL);

	return !skip;
#endif

	return false;
}
