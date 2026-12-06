#include "common-chax.h"
#include "kernel-lib.h"
#include "skill-system.h"
#include "battle-system.h"
#include "traps.h"
#include "constants/skills.h"

#if defined(SID_DeathRattle) && (COMMON_SKILL_VALID(SID_DeathRattle))

STATIC_DECLAR bool IsInGraveyardAura(struct Unit *unit)
{
	int ix, iy;

	if (!UNIT_IS_VALID(unit))
		return false;

	for (iy = -2; iy <= 2; iy++) {
		for (ix = -2; ix <= 2; ix++) {
			int x, y;

			if (ABS(ix) + ABS(iy) > 2)
				continue;

			x = unit->xPos + ix;
			y = unit->yPos + iy;

			if (x < 0 || y < 0 || x >= gBmMapSize.x || y >= gBmMapSize.y)
				continue;

			if (GetTypedTrapAt(x, y, TRAP_GRAVEYARD))
				return true;
		}
	}

	return false;
}

#endif

int DeathRattle_OnUnitKill(struct Unit *unit)
{
#if defined(SID_DeathRattle) && (COMMON_SKILL_VALID(SID_DeathRattle))
	if (!UNIT_IS_VALID(unit))
		return 0;

	if (!SkillListTester(unit, SID_DeathRattle))
		return 0;

	AddGraveyard(unit->xPos, unit->yPos);
#endif

	return 0;
}

void PreBattleCalc_GraveyardAura(struct BattleUnit *attacker, struct BattleUnit *defender)
{
#if defined(SID_DeathRattle) && (COMMON_SKILL_VALID(SID_DeathRattle))
	if (IsInGraveyardAura(&attacker->unit)) {
		attacker->battleHitRate -= 20;
		attacker->battleAvoidRate -= 20;
	}

	if (IsInGraveyardAura(&defender->unit)) {
		defender->battleHitRate -= 20;
		defender->battleAvoidRate -= 20;
	}
#endif
}
