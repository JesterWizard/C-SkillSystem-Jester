#include "common-chax.h"
#include "kernel-lib.h"
#include "map-anims.h"
#include "skill-system.h"
#include "debuff.h"
#include "playst-expa.h"
#include "constants/skills.h"
#include "constants/texts.h"

/*
 * Tower of Babel: once a map, the unit summons a monolith (TRAP_MONOLITH, drawn with SMS_ID_MONOLITH) on a free
 * adjacent tile (TowerOfBabel_MakeTargetList), with the summon's lightning (New6C_SummonGfx, the effect of the Demon
 * King's summon). Every unit within 3 tiles of it (but its summoner) is confused: Berserk, so it cannot tell friend
 * from foe. The monolith confuses the
 * units in its reach again at the start of every phase, blocks the tile for every unit (Movement.c), and crumbles
 * after TOWER_OF_BABEL_TURNS turns (DecayTraps, TrapData.c).
 */

#define TOWER_OF_BABEL_TURNS    3
#define TOWER_OF_BABEL_RANGE    3
#define TOWER_OF_BABEL_DURATION 2

/* Berserk every unit within TOWER_OF_BABEL_RANGE tiles of the monolith, but its summoner */
static void TowerOfBabel_Confuse(struct Trap *trap)
{
	int dx, dy;

	FOR_UNITS_ONMAP_ALL(unit, {
		if (unit->state & (US_HIDDEN | US_DEAD | US_RESCUED | US_BIT16))
			continue;

		if ((u8)unit->index == trap->data[TRAP_EXTDATA_MONOLITH_SUMMONER])
			continue;

		dx = unit->xPos - trap->xPos;
		dy = unit->yPos - trap->yPos;
		if (ABS(dx) + ABS(dy) > TOWER_OF_BABEL_RANGE)
			continue;

		SetUnitStatusExt(unit, UNIT_STATUS_BERSERK, TOWER_OF_BABEL_DURATION);
	})
}

/* gPrePhaseFuncs: each monolith confuses the units in its reach at the start of every phase */
bool PrePhase_TowerOfBabel(ProcPtr proc)
{
	struct Trap *trap;

	for (trap = GetTrap(0); trap->type != TRAP_NONE; trap++)
		if (trap->type == TRAP_MONOLITH)
			TowerOfBabel_Confuse(trap);

	return false;
}

#if defined(SID_TowerOfBabel) && (COMMON_SKILL_VALID(SID_TowerOfBabel))

/* The tiles beside the unit the monolith can rise on: on the map, empty, with no trap, ground the unit can walk on */
static void TowerOfBabel_MakeTargetList(struct Unit *unit)
{
	int i, x, y;

	InitTargets(unit->xPos, unit->yPos);
	gSubjectUnit = unit;

	for (i = 0; i < ARRAY_COUNT_RANGE1x1; i++) {
		x = unit->xPos + gVecs_1x1[i].x;
		y = unit->yPos + gVecs_1x1[i].y;

		if (x < 0 || y < 0 || x >= gBmMapSize.x || y >= gBmMapSize.y)
			continue;

		if (gBmMapUnit[y][x] || GetTrapAt(x, y))
			continue;

		if (unit->pClassData->pMovCostTable[0][gBmMapTerrain[y][x]] <= 0)
			continue;

		AddTarget(x, y, 0, 0);
	}
}

u8 TowerOfBabel_Usability(const struct MenuItemDef *def, int number)
{
	if (gActiveUnit->state & US_CANTOING)
		return MENU_NOTSHOWN;

	if (PlayStExpa_CheckBit(PLAYSTEXPA_BIT_TowerOfBabel_Used))
		return MENU_DISABLED;

	/* A free adjacent tile to raise the monolith on */
	if (!HasSelectTarget(gActiveUnit, TowerOfBabel_MakeTargetList))
		return MENU_DISABLED;

	return MENU_ENABLED;
}

static u8 TowerOfBabel_OnSelectTarget(ProcPtr proc, struct SelectTarget *target)
{
	gActionData.xOther = target->x;
	gActionData.yOther = target->y;

	HideMoveRangeGraphics();

	BG_Fill(gBG2TilemapBuffer, 0);
	BG_EnableSyncByMask(BG2_SYNC_BIT);

	gActionData.unk08 = SID_TowerOfBabel;
	gActionData.unitActionType = CONFIG_UNIT_ACTION_EXPA_ExecSkill;

	return TARGETSELECTION_ACTION_ENDFAST | TARGETSELECTION_ACTION_END
		| TARGETSELECTION_ACTION_SE_6A | TARGETSELECTION_ACTION_CLEARBGS;
}

u8 TowerOfBabel_OnSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	if (item->availability == MENU_DISABLED) {
		MenuFrozenHelpBox(menu, MSG_SKILL_TowerOfBabel_FRtext);
		return MENU_ACT_SND6B;
	}

	ClearBg0Bg1();

	TowerOfBabel_MakeTargetList(gActiveUnit);
	BmMapFill(gBmMapMovement, -1);

	StartSubtitleHelp(
		NewTargetSelection_Specialized(&gSelectInfo_PutTrap, TowerOfBabel_OnSelectTarget),
		GetStringFromIndex(MSG_SKILL_TowerOfBabel_Target));

	PlaySoundEffect(0x6A);
	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A;
}

static void callback_anim(ProcPtr proc)
{
	/* The Demon King's summon: lightning strikes the tile */
	New6C_SummonGfx(proc, gActionData.xOther, gActionData.yOther);
}

static void callback_exec(ProcPtr proc)
{
	struct Trap *trap = AddTrap(gActionData.xOther, gActionData.yOther, TRAP_MONOLITH, 0);

	PlayStExpa_SetBit(PLAYSTEXPA_BIT_TowerOfBabel_Used);

	if (trap) {
		trap->data[TRAP_EXTDATA_MONOLITH_TURNSLEFT] = TOWER_OF_BABEL_TURNS;
		trap->data[TRAP_EXTDATA_MONOLITH_SUMMONER] = gActiveUnit->index;
		TowerOfBabel_Confuse(trap);
	}

	RefreshUnitSprites();
}

bool Action_TowerOfBabel(ProcPtr parent)
{
	/* The unit's map animation without the skill's icon: the summon is its own show */
	NewMuAnimOnActiveUnitWithDeamon(parent, callback_anim, callback_exec);
	return true;
}

#endif
