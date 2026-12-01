#include "gbafe.h"
#include "unit_icon_data.h"
#include "pair-up.h"

/*
 * Pair Up for clean FE8U (Standalone/pair_up, README.md).
 *
 * Original Pair Up ASM by CirclesEverywhere. C port, Shelter / Transfer / Switch, the stat preview, the map sprites
 * and the battle animations (PairUpBanim.c) by Jester.
 *
 * Pairs use vanilla's rescue fields: the leader stays on the map with US_RESCUING, the support is hidden with
 * US_RESCUED | US_HIDDEN, and their `rescue` bytes point at each other. Allies of the same allegiance that are in a
 * rescue are a pair; any other rescue (an NPC carried by a player unit, a captured unit) stays a vanilla rescue.
 *
 * Settings come from Installer.event (no recompiling):
 *   PairUpUnlockFlag: 0, or an event flag; until it is set, the unit menu has vanilla's Rescue instead.
 */

#pragma GCC optimize("Os", "no-jump-tables")

extern const u16 PairUpUnlockFlag;
extern u8 *const PairUpRam; /* 4 bytes of EWRAM: the mode, then the unit the player last acted with */

#define PAIR_UP_MODE_BYTE          (PairUpRam[0])
#define PAIR_UP_VIEWED_UNIT_BYTE   (PairUpRam[1])
#define PAIR_UP_SCREEN_LEADER_BYTE (PairUpRam[2]) /* PairUp_DisplayPage0: the leader on the stat screen... */
#define PAIR_UP_SCREEN_SUPPORT_BYTE (PairUpRam[3]) /* ...and its support */

#define PAIR_UP_MODE_PAIR_UP       1
#define PAIR_UP_MODE_SHELTER       2

/* gActionData.unk08: the unit sheltered into keeps its turn (the same value Standalone/refuge uses) */
#define PAIR_UP_REFRAIN_FLAG       0x52

#define PAIR_UP_PREVIEW_X          16
#define PAIR_UP_PREVIEW_Y          8
#define PAIR_UP_PREVIEW_WIDTH      14
#define PAIR_UP_PREVIEW_HEIGHT     10
#define PAIR_UP_PREVIEW_STAT_COUNT 7

/* Vanilla text IDs of the stat names */
#define MSG_STAT_STR 0x4FE
#define MSG_STAT_SKL 0x4EC
#define MSG_STAT_SPD 0x4ED
#define MSG_STAT_LCK 0x4EE
#define MSG_STAT_DEF 0x4EF
#define MSG_STAT_RES 0x4F0
#define MSG_STAT_MOV 0x4F6

/* The standing map sprite table, read from RefreshUnitSprites' literal pool (FEBuilder repoints it there) */
#define gpUnitIconWaitTable (*(const UnitIconWait * const *)0x080272D0)

static const char sPairUpTargetHelp[] = "Select a unit.";

extern const struct SelectInfo gSelectInfo_PairUp;
extern const struct ProcCmd gProcScr_UnitInfoWindow[];
extern u8 RescueEffect(struct MenuProc *menu, struct MenuItemProc *item);
extern void sub_802C334(void);

static struct Unit *PairUp_GetRescuePartner(const struct Unit *unit);

/* ------------------------------------------------------------------------------------------------------------------
 * State
 */

static bool PairUp_IsValidUnit(const struct Unit *unit)
{
	return unit && UNIT_IS_VALID(unit) && (u8)unit->index != 0;
}

bool PairUp_IsUnlocked(void)
{
	return PairUpUnlockFlag == 0 || CheckFlag(PairUpUnlockFlag);
}

static bool PairUp_IsRescuer(const struct Unit *unit)
{
	if (!PairUp_IsUnlocked() || !PairUp_IsValidUnit(unit) || !(unit->state & US_RESCUING))
		return false;

	return PairUp_GetRescuePartner(unit) != NULL;
}

static bool PairUp_IsRescued(const struct Unit *unit)
{
	if (!PairUp_IsUnlocked() || !PairUp_IsValidUnit(unit) || !(unit->state & US_RESCUED))
		return false;

	return PairUp_GetRescuePartner(unit) != NULL;
}

static struct Unit *PairUp_GetRescuePartner(const struct Unit *unit)
{
	struct Unit *partner;

	if (!PairUp_IsValidUnit(unit) || !unit->rescue)
		return NULL;

	partner = GetUnit(unit->rescue);
	if (!PairUp_IsValidUnit(partner) || partner == unit)
		return NULL;

	if (partner->rescue != (u8)unit->index)
		return NULL;

	/* A rescue across allegiances is a vanilla rescue, not a pair */
	if (!AreUnitsAllied(unit->index, partner->index) || !IsSameAllegiance(unit->index, partner->index))
		return NULL;

	return partner;
}

bool PairUp_IsPaired(const struct Unit *unit)
{
	return PairUp_IsRescuer(unit) || PairUp_IsRescued(unit);
}

bool PairUp_IsLeader(const struct Unit *unit)
{
	return PairUp_IsRescuer(unit);
}

bool PairUp_IsSupport(const struct Unit *unit)
{
	return PairUp_IsRescued(unit);
}

struct Unit *PairUp_GetLeader(const struct Unit *unit)
{
	if (PairUp_IsRescuer(unit))
		return (struct Unit *)unit;

	if (PairUp_IsRescued(unit))
		return PairUp_GetRescuePartner(unit);

	return NULL;
}

struct Unit *PairUp_GetSupport(const struct Unit *unit)
{
	if (!PairUp_IsRescuer(unit))
		return NULL;

	return PairUp_GetRescuePartner(unit);
}

static bool PairUp_AreAdjacent(const struct Unit *left, const struct Unit *right)
{
	int dx, dy;

	if (!PairUp_IsValidUnit(left) || !PairUp_IsValidUnit(right))
		return false;

	dx = left->xPos - right->xPos;
	dy = left->yPos - right->yPos;

	if (dx < 0)
		dx = -dx;
	if (dy < 0)
		dy = -dy;

	return dx + dy == 1;
}

static bool PairUp_OnMap(const struct Unit *unit)
{
	return UNIT_IS_VALID(unit) && !(unit->state & (US_UNAVAILABLE | US_HIDDEN));
}

static void PairUp_SetMode(u8 mode)
{
	PAIR_UP_MODE_BYTE = mode;
}

static u8 PairUp_GetMode(void)
{
	u8 mode = PAIR_UP_MODE_BYTE;

	return mode == PAIR_UP_MODE_SHELTER ? PAIR_UP_MODE_SHELTER : PAIR_UP_MODE_PAIR_UP;
}

static void PairUp_SetRescueState(struct Unit *leader, struct Unit *support)
{
	leader->state &= ~(US_RESCUED | US_HIDDEN);
	leader->state |= US_RESCUING;
	leader->rescue = support->index;

	support->state &= ~US_RESCUING;
	support->state |= US_RESCUED | US_HIDDEN;
	support->rescue = leader->index;
	support->xPos = leader->xPos;
	support->yPos = leader->yPos;

	if (gBmMapUnit)
		gBmMapUnit[leader->yPos][leader->xPos] = leader->index;
}

static void PairUp_ClearRescueState(struct Unit *leader, struct Unit *support)
{
	if (leader) {
		leader->state &= ~US_RESCUING;
		leader->rescue = 0;
	}

	if (support) {
		support->state &= ~(US_RESCUED | US_HIDDEN);
		support->rescue = 0;
	}
}

static bool PairUp_IsValidTarget(const struct Unit *unit)
{
	return PairUp_IsValidUnit(unit)
		&& !(unit->state & US_UNAVAILABLE)
		&& unit->statusIndex != UNIT_STATUS_BERSERK
		&& !UNIT_IS_PHANTOM(unit);
}

bool PairUp_CanPair(struct Unit *support, struct Unit *leader)
{
	if (!PairUp_IsValidTarget(support)
		|| !PairUp_IsValidTarget(leader)
		|| support == leader
		|| !PairUp_AreAdjacent(support, leader)
		|| !IsSameAllegiance(support->index, leader->index))
		return false;

	if (PairUp_IsPaired(support) || PairUp_IsPaired(leader))
		return false;

	if ((!PairUp_OnMap(support) && support != gActiveUnit)
		|| (!PairUp_OnMap(leader) && leader != gActiveUnit))
		return false;

	if ((support->state | leader->state) & (US_IN_BALLISTA | US_RESCUING | US_RESCUED))
		return false;

	return true;
}

bool PairUp_CanTransfer(struct Unit *leader, struct Unit *target)
{
	if (!PairUp_IsLeader(leader)
		|| !PairUp_GetSupport(leader)
		|| !PairUp_IsValidTarget(target)
		|| target == leader
		|| !PairUp_AreAdjacent(leader, target)
		|| !IsSameAllegiance(leader->index, target->index)
		|| (target->state & (US_IN_BALLISTA | US_RESCUED)))
		return false;

	if (!PairUp_OnMap(target) && target != gActiveUnit)
		return false;

	/* A unit carrying someone it isn't paired with (an NPC) can't take a companion */
	if ((target->state & US_RESCUING) && !PairUp_GetSupport(target))
		return false;

	return true;
}

bool PairUp_Transfer(struct Unit *leader, struct Unit *target)
{
	struct Unit *support, *targetSupport;

	if (!PairUp_CanTransfer(leader, target))
		return false;

	support = PairUp_GetSupport(leader);
	targetSupport = PairUp_IsLeader(target) ? PairUp_GetSupport(target) : NULL;

	PairUp_ClearRescueState(leader, support);

	if (targetSupport)
		PairUp_ClearRescueState(target, targetSupport);

	PairUp_SetRescueState(target, support);

	if (targetSupport)
		PairUp_SetRescueState(leader, targetSupport);

	RefreshEntityBmMaps();
	RefreshUnitSprites();
	return true;
}

bool PairUp_Switch(struct Unit *leader)
{
	struct Unit *support;
	s8 x, y;

	if (!PairUp_IsLeader(leader))
		return false;

	support = PairUp_GetSupport(leader);
	if (!PairUp_IsValidUnit(support))
		return false;

	x = leader->xPos;
	y = leader->yPos;

	leader->state &= ~(US_RESCUING | US_HIDDEN);
	leader->state |= US_RESCUED | US_HIDDEN;
	leader->rescue = support->index;

	support->state &= ~(US_RESCUED | US_HIDDEN);
	support->state |= US_RESCUING;
	support->rescue = leader->index;
	support->xPos = x;
	support->yPos = y;

	if (gBmMapUnit)
		gBmMapUnit[y][x] = support->index;

	gActionData.subjectIndex = support->index;
	gActionData.targetIndex = leader->index;
	gActionData.unitActionType = UNIT_ACTION_TRADED;
	gActiveUnit = support;
	gActiveUnitId = support->index;
	PAIR_UP_VIEWED_UNIT_BYTE = support->index;

	EndAllMus();
	HideUnitSprite(leader);
	RefreshUnitSprites();
	return true;
}

/* ------------------------------------------------------------------------------------------------------------------
 * Stats: the leader gains 30% (rounded down) of its support's Str, Skl, Spd, Lck, Def, Res and Mov. A vanilla rescue
 * still halves the rescuer's Skl and Spd.
 */

enum {
	PAIR_UP_STAT_POW,
	PAIR_UP_STAT_SKL,
	PAIR_UP_STAT_SPD,
	PAIR_UP_STAT_LCK,
	PAIR_UP_STAT_DEF,
	PAIR_UP_STAT_RES,
	PAIR_UP_STAT_MOV,
};

/* Vanilla's getter, before any rescue: the stat (signed, as vanilla reads it) plus the equipped weapon's bonus */
static int PairUp_BaseStat(struct Unit *unit, int stat)
{
	u16 weapon = GetUnitEquippedWeapon(unit);

	switch (stat) {
	case PAIR_UP_STAT_POW:
		return (s8)unit->pow + GetItemPowBonus(weapon);
	case PAIR_UP_STAT_SKL:
		return (s8)unit->skl + GetItemSklBonus(weapon);
	case PAIR_UP_STAT_SPD:
		return (s8)unit->spd + GetItemSpdBonus(weapon);
	case PAIR_UP_STAT_LCK:
		return (s8)unit->lck + GetItemLckBonus(weapon);
	case PAIR_UP_STAT_DEF:
		return (s8)unit->def + GetItemDefBonus(weapon);
	case PAIR_UP_STAT_RES:
		/* vanilla adds the Pure Water barrier, the high nibble of byte 0x31 */
		return (s8)unit->res + GetItemResBonus(weapon) + (((u8 *)unit)[0x31] >> 4);
	case PAIR_UP_STAT_MOV:
		return UNIT_MOV(unit);
	default:
		return 0;
	}
}

static int PairUp_ThirtyPercent(int stat)
{
	if (stat >= 0)
		return stat * 30 / 100;

	return -((-stat * 30 + 99) / 100);
}

static int PairUp_GetStatBonus(struct Unit *unit, int stat)
{
	if (!PairUp_IsValidUnit(unit))
		return 0;

	/* The support is rescued, not rescuing: its own stats have no bonus or penalty */
	return PairUp_ThirtyPercent(PairUp_BaseStat(unit, stat));
}

static int PairUp_GetStat(struct Unit *unit, int stat)
{
	int status = PairUp_BaseStat(unit, stat);
	struct Unit *support;

	/* The stat screen hides the leader's US_RESCUING while it draws (PairUp_DisplayPage0) */
	if (PAIR_UP_SCREEN_LEADER_BYTE && PAIR_UP_SCREEN_LEADER_BYTE == (u8)unit->index) {
		support = GetUnit(PAIR_UP_SCREEN_SUPPORT_BYTE);
		return support ? status + PairUp_GetStatBonus(support, stat) : status;
	}

	if (!(unit->state & US_RESCUING))
		return status;

	support = PairUp_GetSupport(unit);
	if (support)
		return status + PairUp_GetStatBonus(support, stat);

	/* vanilla's rescue: the rescuer's own Skl and Spd are halved, not its weapon's bonus */
	if (stat == PAIR_UP_STAT_SKL)
		return (s8)unit->skl / 2 + GetItemSklBonus(GetUnitEquippedWeapon(unit));
	if (stat == PAIR_UP_STAT_SPD)
		return (s8)unit->spd / 2 + GetItemSpdBonus(GetUnitEquippedWeapon(unit));

	return status;
}

/* Replace vanilla's getters (Installer.event) */
int PairUp_GetUnitPower(struct Unit *unit)
{
	return PairUp_GetStat(unit, PAIR_UP_STAT_POW);
}

int PairUp_GetUnitSkill(struct Unit *unit)
{
	return PairUp_GetStat(unit, PAIR_UP_STAT_SKL);
}

int PairUp_GetUnitSpeed(struct Unit *unit)
{
	return PairUp_GetStat(unit, PAIR_UP_STAT_SPD);
}

int PairUp_GetUnitDefense(struct Unit *unit)
{
	return PairUp_GetStat(unit, PAIR_UP_STAT_DEF);
}

int PairUp_GetUnitResistance(struct Unit *unit)
{
	return PairUp_GetStat(unit, PAIR_UP_STAT_RES);
}

int PairUp_GetUnitLuck(struct Unit *unit)
{
	return PairUp_GetStat(unit, PAIR_UP_STAT_LCK);
}

/* Replaces vanilla GenerateUnitMovementMap: the leader's movement range counts its MOV bonus */
void PairUp_GenerateUnitMovementMap(struct Unit *unit)
{
	SetWorkingMoveCosts(GetUnitMovementCost(unit));
	SetWorkingBmMap(gBmMapMovement);

	GenerateMovementMap(unit->xPos, unit->yPos, PairUp_GetStat(unit, PAIR_UP_STAT_MOV), unit->index);
}

/* ------------------------------------------------------------------------------------------------------------------
 * Target lists
 */

static void PairUp_AddPairTarget(struct Unit *unit)
{
	struct Unit *active = gActiveUnit;

	if (!PairUp_IsValidTarget(unit) || !PairUp_IsValidUnit(active))
		return;

	if (PairUp_GetMode() == PAIR_UP_MODE_SHELTER) {
		if (PairUp_CanPair(active, unit))
			AddTarget(unit->xPos, unit->yPos, unit->index, 0);
	} else {
		if (PairUp_CanPair(unit, active))
			AddTarget(unit->xPos, unit->yPos, unit->index, 0);
	}
}

static void PairUp_MakeTargetList(struct Unit *unit, bool shelter)
{
	PairUp_SetMode(shelter ? PAIR_UP_MODE_SHELTER : PAIR_UP_MODE_PAIR_UP);
	InitTargets(0, 0);
	gSubjectUnit = unit;
	BmMapFill(gBmMapRange, 0);

	ForEachAdjacentUnit(unit->xPos, unit->yPos, PairUp_AddPairTarget);
}

static void PairUp_AddTransferTarget(struct Unit *unit)
{
	if (PairUp_CanTransfer(gActiveUnit, unit))
		AddTarget(unit->xPos, unit->yPos, unit->index, 0);
}

static void PairUp_MakeTransferTargetList(struct Unit *unit)
{
	InitTargets(0, 0);
	gSubjectUnit = unit;
	BmMapFill(gBmMapRange, 0);

	ForEachAdjacentUnit(unit->xPos, unit->yPos, PairUp_AddTransferTarget);
}

/* ------------------------------------------------------------------------------------------------------------------
 * Unit menu (Menu.event)
 */

/* The Rescue row: vanilla's, until Pair Up is unlocked */
u8 PairUp_RescueUsability(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;

	if (PairUp_IsUnlocked())
		return MENU_NOTSHOWN;

	/* vanilla: not after Canto (0x40), nor while rescuing or in a ballista (0x810) */
	if (gActiveUnit->state & 0x40)
		return MENU_NOTSHOWN;

	if (gActiveUnit->state & 0x810)
		return MENU_NOTSHOWN;

	MakeRescueTargetList(gActiveUnit);
	return GetSelectTargetCount() ? MENU_ENABLED : MENU_NOTSHOWN;
}

static u8 PairUp_RescueUsabilityCore(bool shelter)
{
	if (!PairUp_IsUnlocked())
		return MENU_NOTSHOWN;

	if (!PairUp_IsValidTarget(gActiveUnit) || (gActiveUnit->state & US_HAS_MOVED))
		return MENU_NOTSHOWN;

	PairUp_MakeTargetList(gActiveUnit, shelter);
	return GetSelectTargetCount() ? MENU_ENABLED : MENU_NOTSHOWN;
}

u8 PairUp_Usability(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;
	return PairUp_RescueUsabilityCore(false);
}

u8 Shelter_Usability(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;
	return PairUp_RescueUsabilityCore(true);
}

static u8 PairUp_OnSelectedCore(struct MenuItemProc *item, bool shelter)
{
	if (!PairUp_IsUnlocked() || item->availability == MENU_DISABLED)
		return MENU_ACT_SND6B;

	ClearBg0Bg1();
	PairUp_MakeTargetList(gActiveUnit, shelter);
	BmMapFill(gBmMapMovement, -1);

	StartSubtitleHelp(NewTargetSelection(&gSelectInfo_PairUp), sPairUpTargetHelp);
	PlaySoundEffect(0x6A);

	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A;
}

u8 PairUp_OnSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	(void)menu;
	return PairUp_OnSelectedCore(item, false);
}

u8 Shelter_OnSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	(void)menu;
	return PairUp_OnSelectedCore(item, true);
}

static u8 PairUp_TransferOnSelect(ProcPtr proc, struct SelectTarget *target)
{
	struct Unit *leader = GetUnit(gActionData.subjectIndex);
	struct Unit *recipient = GetUnit(target->uid);

	gActionData.targetIndex = target->uid;
	gActionData.xOther = target->x;
	gActionData.yOther = target->y;

	if (!PairUp_Transfer(leader, recipient))
		return GenericSelection_BackToUM(proc, target);

	gActionData.unitActionType = UNIT_ACTION_TRADED;
	HideMoveRangeGraphics();
	BG_Fill(gBG2TilemapBuffer, 0);
	BG_EnableSyncByMask(BG2_SYNC_BIT);

	return TARGETSELECTION_ACTION_ENDFAST
		| TARGETSELECTION_ACTION_END
		| TARGETSELECTION_ACTION_SE_6A
		| TARGETSELECTION_ACTION_CLEARBGS;
}

u8 PairUp_TransferUsability(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;

	if (!PairUp_IsUnlocked()
		|| !gActiveUnit
		|| (gActiveUnit->state & US_HAS_MOVED)
		|| !PairUp_IsLeader(gActiveUnit))
		return MENU_NOTSHOWN;

	PairUp_MakeTransferTargetList(gActiveUnit);
	return GetSelectTargetCount() ? MENU_ENABLED : MENU_NOTSHOWN;
}

u8 PairUp_TransferEffect(struct MenuProc *menu, struct MenuItemProc *item)
{
	(void)menu;

	if (!PairUp_IsUnlocked() || item->availability == MENU_DISABLED)
		return MENU_ACT_SND6B;

	ClearBg0Bg1();
	PairUp_MakeTransferTargetList(gActiveUnit);
	BmMapFill(gBmMapMovement, -1);

	StartSubtitleHelp(
		NewTargetSelection_Specialized(&gSelectInfo_Rescue, PairUp_TransferOnSelect),
		sPairUpTargetHelp);
	PlaySoundEffect(0x6A);

	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A;
}

u8 PairUp_SwitchUsability(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;

	if (!PairUp_IsUnlocked()
		|| !gActiveUnit
		|| (gActiveUnit->state & US_HAS_MOVED)
		|| !PairUp_IsLeader(gActiveUnit)
		|| !PairUp_GetSupport(gActiveUnit))
		return MENU_NOTSHOWN;

	return MENU_ENABLED;
}

u8 PairUp_SwitchEffect(struct MenuProc *menu, struct MenuItemProc *item)
{
	(void)menu;

	if (!PairUp_IsUnlocked() || item->availability == MENU_DISABLED)
		return MENU_ACT_SND6B;

	if (!PairUp_Switch(gActiveUnit))
		return MENU_ACT_SND6B;

	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A | MENU_ACT_CLEAR;
}

/* ------------------------------------------------------------------------------------------------------------------
 * The action: replaces vanilla ActionRescue (Installer.event)
 */

s8 PairUp_ActionRescue(ProcPtr proc)
{
	struct Unit *actor = GetUnit(gActionData.subjectIndex);
	struct Unit *target = GetUnit(gActionData.targetIndex);
	bool shelter;

	if (!PairUp_IsUnlocked()) {
		/* vanilla's Rescue */
		TryRemoveUnitFromBallista(actor);
		Make6CKOIDO(target,
			GetSomeFacingDirection(actor->xPos, actor->yPos, target->xPos, target->yPos), 0, proc);
		UnitRescue(actor, target);
		HideUnitSprite(target);
		return 0;
	}

	if (!PairUp_IsValidUnit(actor) || !PairUp_IsValidUnit(target))
		return true;

	TryRemoveUnitFromBallista(actor);
	shelter = PairUp_GetMode() == PAIR_UP_MODE_SHELTER;

	if (shelter) {
		if (!PairUp_CanPair(actor, target))
			return true;

		Make6CKOIDO(actor,
			GetSomeFacingDirection(target->xPos, target->yPos, actor->xPos, actor->yPos), 0, proc);
		UnitRescue(target, actor);
		HideUnitSprite(actor);

		gActionData.xMove = target->xPos;
		gActionData.yMove = target->yPos;
		gActionData.subjectIndex = target->index;
		gActionData.targetIndex = actor->index;
		gActiveUnit = target;
		gActiveUnitId = target->index;

		/* The ally sheltered into keeps its turn (PairUp_PlayerPhase_FinishAction) */
		if (!(target->state & US_HAS_MOVED))
			gActionData.unk08 = PAIR_UP_REFRAIN_FLAG;

		Proc_EndEach(ProcScr_Mu);
	} else {
		if (!PairUp_CanPair(target, actor))
			return true;

		UnitRescue(actor, target);
		gActionData.xMove = actor->xPos;
		gActionData.yMove = actor->yPos;
		gActiveUnit = actor;
	}

	RefreshEntityBmMaps();
	RefreshUnitSprites();

	if (shelter) {
		gActiveUnit = target;
		gActiveUnitId = target->index;
		PAIR_UP_VIEWED_UNIT_BYTE = target->index;
	}

	return true;
}

/* Replaces vanilla PlayerPhase_FinishAction: as vanilla's, but the unit sheltered into can still act */
void PairUp_PlayerPhase_FinishAction(ProcPtr proc)
{
	if (gPlaySt.chapterVisionRange != 0) {
		RenderBmMapOnBg2();
		MoveActiveUnit(gActionData.xMove, gActionData.yMove);
		RefreshEntityBmMaps();
		RenderBmMap();
		NewBMXFADE(0);
		RefreshUnitSprites();
	} else {
		MoveActiveUnit(gActionData.xMove, gActionData.yMove);
		RefreshEntityBmMaps();
		RenderBmMap();
	}

	SetCursorMapPosition(gActiveUnit->xPos, gActiveUnit->yPos);

	gPlaySt.xCursor = gBmSt.playerCursor.x;
	gPlaySt.yCursor = gBmSt.playerCursor.y;

	if (gActionData.unk08 == PAIR_UP_REFRAIN_FLAG) {
		gActionData.unk08 = 0;
		gActiveUnit->state &= ~(US_UNSELECTABLE | US_CANTOING);
	} else if (TryMakeCantoUnit(proc)) {
		HideUnitSprite(gActiveUnit);
		return;
	}

	if (ShouldCallEndEvent()) {
		EndAllMus();
		RefreshEntityBmMaps();
		RenderBmMap();
		RefreshUnitSprites();
		MaybeCallEndEvent_();
		Proc_Goto(proc, 8);
		return;
	}

	EndAllMus();
}

/*
 * Replaces vanilla UnitBeginAction. Selecting a pair after its other unit was the last one the player acted with
 * (it was sheltered into, or switched to) makes that one the leader again.
 */
static struct Unit *PairUp_TrySwitchViewedUnit(struct Unit *unit)
{
	struct Unit *previous, *leader;

	if (!unit || gBmSt.taken_action || !PAIR_UP_VIEWED_UNIT_BYTE)
		return unit;

	previous = GetUnit(PAIR_UP_VIEWED_UNIT_BYTE);
	if (!PairUp_IsValidUnit(previous) || previous == unit)
		return unit;

	if (PairUp_IsLeader(previous) && PairUp_GetSupport(previous) == unit) {
		PairUp_Switch(previous);
		return unit;
	}

	leader = PairUp_IsSupport(previous) ? PairUp_GetLeader(previous) : NULL;
	if (leader && leader == unit && PairUp_Switch(leader))
		return previous;

	return unit;
}

void PairUp_UnitBeginAction(struct Unit *unit)
{
	unit = PairUp_TrySwitchViewedUnit(unit);
	PAIR_UP_VIEWED_UNIT_BYTE = unit->index;

	gActiveUnit = unit;
	gActiveUnitId = unit->index;

	gActiveUnitMoveOrigin.x = unit->xPos;
	gActiveUnitMoveOrigin.y = unit->yPos;

	gActionData.xMove = unit->xPos;
	gActionData.yMove = unit->yPos;
	gActionData.subjectIndex = unit->index;
	gActionData.unitActionType = 0;
	gActionData.moveCount = 0;

	gBmSt.taken_action = 0;
	gBmSt.unk3F = 0xFF;

	sub_802C334();

	gActiveUnit->state |= US_HIDDEN;
	gBmMapUnit[unit->yPos][unit->xPos] = 0;
}

/* ------------------------------------------------------------------------------------------------------------------
 * Target selection: both units' windows and the bonuses the leader would gain (gSelectInfo_PairUp)
 */

static int PairUp_GetPreviewLabelId(int stat)
{
	static const u16 labels[] = {
		[PAIR_UP_STAT_POW] = MSG_STAT_STR,
		[PAIR_UP_STAT_SKL] = MSG_STAT_SKL,
		[PAIR_UP_STAT_SPD] = MSG_STAT_SPD,
		[PAIR_UP_STAT_LCK] = MSG_STAT_LCK,
		[PAIR_UP_STAT_DEF] = MSG_STAT_DEF,
		[PAIR_UP_STAT_RES] = MSG_STAT_RES,
		[PAIR_UP_STAT_MOV] = MSG_STAT_MOV,
	};

	return labels[stat];
}

/* Left column Str, Skl, Spd, Lck; right column Def, Res, Mov */
static const u8 sPairUpPreviewStats[PAIR_UP_PREVIEW_STAT_COUNT] = {
	PAIR_UP_STAT_POW, PAIR_UP_STAT_SKL, PAIR_UP_STAT_SPD, PAIR_UP_STAT_LCK,
	PAIR_UP_STAT_DEF, PAIR_UP_STAT_RES, PAIR_UP_STAT_MOV,
};

/* On the right of the screen, or on the left when the target is on the right half (the cursor would cover them) */
static int PairUp_WindowX(const struct Unit *target)
{
	if (target && target->xPos * 16 - gBmSt.camera.x >= DISPLAY_WIDTH / 2)
		return 0;

	return PAIR_UP_PREVIEW_X;
}

static void PairUp_ClearStatPreview(void)
{
	int x;

	for (x = 0; x <= PAIR_UP_PREVIEW_X; x += PAIR_UP_PREVIEW_X) {
		TileMap_FillRect(TILEMAP_LOCATED(gBG0TilemapBuffer, x, PAIR_UP_PREVIEW_Y),
			PAIR_UP_PREVIEW_WIDTH, PAIR_UP_PREVIEW_HEIGHT, 0);
		TileMap_FillRect(TILEMAP_LOCATED(gBG1TilemapBuffer, x, PAIR_UP_PREVIEW_Y),
			PAIR_UP_PREVIEW_WIDTH, PAIR_UP_PREVIEW_HEIGHT, 0);
	}
	BG_EnableSyncByMask(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

static void PairUp_DrawStatPreview(struct Unit *target)
{
	struct Unit *partner = target;
	struct Text texts[PAIR_UP_PREVIEW_STAT_COUNT];
	int x = PairUp_WindowX(target);
	int i;

	/* Shelter: the active unit is the one giving the bonus */
	if (PairUp_GetMode() == PAIR_UP_MODE_SHELTER)
		partner = gActiveUnit;

	if (!PairUp_IsValidUnit(partner))
		return;

	DrawUiFrame2(x, PAIR_UP_PREVIEW_Y, PAIR_UP_PREVIEW_WIDTH, PAIR_UP_PREVIEW_HEIGHT, 0);

	for (i = 0; i < PAIR_UP_PREVIEW_STAT_COUNT; i++) {
		int column = i / 4;
		int row = i % 4;
		int stat = sPairUpPreviewStats[i];
		int bonus = PairUp_GetStatBonus(partner, stat);
		int labelX = x + (column == 0 ? 1 : 7);
		int bonusX = x + (column == 0 ? 4 : 10);
		u16 *tilemap;
		struct Text *text = &texts[i];

		InitText(text, 3);
		ClearText(text);
		Text_InsertDrawString(text, 0, TEXT_COLOR_SYSTEM_GOLD, GetStringFromIndex(PairUp_GetPreviewLabelId(stat)));
		tilemap = TILEMAP_LOCATED(gBG0TilemapBuffer, labelX, PAIR_UP_PREVIEW_Y + 1 + row * 2);
		PutText(text, tilemap);
		tilemap = TILEMAP_LOCATED(gBG0TilemapBuffer, bonusX, PAIR_UP_PREVIEW_Y + 1 + row * 2);
		PutSpecialChar(tilemap, TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_PLUS);
		PutNumber(tilemap + 1, TEXT_COLOR_SYSTEM_BLUE, bonus);
	}

	BG_EnableSyncByMask(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

void PairUp_SelectionOnConstruction(ProcPtr proc)
{
	NewUnitInfoWindow(proc);
	NewUnitInfoWindow(proc);
	StartSpriteRefresher(proc, 2, 0, 0, gObject_16x16_VFlipped, 6);
}

static struct UnitInfoWindowProc *PairUp_GetUnitInfoWindow(ProcPtr parent, int number)
{
	struct ProcFindIterator iterator;
	struct UnitInfoWindowProc *window;

	Proc_FindBegin(&iterator, gProcScr_UnitInfoWindow);
	while ((window = (struct UnitInfoWindowProc *)Proc_FindNext(&iterator))) {
		if (window->proc_parent != parent)
			continue;

		if (number-- == 0)
			return window;
	}

	return NULL;
}

static void PairUp_DrawUnitInfoWindows(ProcPtr parent, struct Unit *target)
{
	struct UnitInfoWindowProc *activeWindow = PairUp_GetUnitInfoWindow(parent, 0);
	struct UnitInfoWindowProc *targetWindow = PairUp_GetUnitInfoWindow(parent, 1);
	int x;

	if (!activeWindow || !targetWindow)
		return;

	x = PairUp_WindowX(target);
	ClearBg0Bg1();
	UnitInfoWindow_DrawBase(activeWindow, gActiveUnit, x, 0, PAIR_UP_PREVIEW_WIDTH, 0);
	UnitInfoWindow_DrawBase(targetWindow, target, x, 4, PAIR_UP_PREVIEW_WIDTH, 0);
	MoveSpriteRefresher(0, (x + 4) * 8, (4 - 2) * 8 + 7);
}

u8 PairUp_SelectionOnSwitchIn(ProcPtr proc, struct SelectTarget *target)
{
	struct Unit *unit = GetUnit(target->uid);

	PairUp_ClearStatPreview();
	ChangeActiveUnitFacing(target->x, target->y);
	PairUp_DrawUnitInfoWindows(proc, unit);
	PairUp_DrawStatPreview(unit);
	return 0;
}

void PairUp_SelectionOnEnd(ProcPtr proc)
{
	(void)proc;
	PairUp_ClearStatPreview();
}

u8 PairUp_SelectionOnSelect(ProcPtr proc, struct SelectTarget *target)
{
	u8 result = RescueSelection_OnSelect(proc, target);

	PairUp_ClearStatPreview();
	return result;
}

u8 PairUp_SelectionOnCancel(ProcPtr proc, struct SelectTarget *target)
{
	u8 result = GenericSelection_BackToUM(proc, target);

	PairUp_ClearStatPreview();
	return result;
}

const struct SelectInfo gSelectInfo_PairUp = {
	.onInit = PairUp_SelectionOnConstruction,
	.onEnd = PairUp_SelectionOnEnd,
	.onUnk08 = NULL,
	.onSwitchIn = PairUp_SelectionOnSwitchIn,
	.onSwitchOut = NULL,
	.onSelect = PairUp_SelectionOnSelect,
	.onCancel = PairUp_SelectionOnCancel,
	.onHelp = RescueSelection_OnHelp,
};

/* ------------------------------------------------------------------------------------------------------------------
 * Map: a leader's support is drawn behind it, a little up and to the left. Wraps the map task's PutUnitSpritesOam.
 */

static void PairUp_PutSupportSpritesOam(void)
{
	int i;

	for (i = 1; i < 0xC0; ++i) {
		struct Unit *leader = GetUnit(i);
		struct Unit *support;
		int x, y, sms;
		u16 oam2;

		if (!leader || !UNIT_IS_VALID(leader) || !(leader->state & US_RESCUING))
			continue;

		if (leader->state & (US_HIDDEN | US_BIT9))
			continue;

		support = PairUp_GetSupport(leader);
		if (!support || !(support->state & US_HIDDEN))
			continue;

		x = leader->xPos * 16 - gBmSt.camera.x - 6;
		y = leader->yPos * 16 - gBmSt.camera.y - 6;

		if (x < -16 || x > DISPLAY_WIDTH || y < -32 || y > DISPLAY_HEIGHT)
			continue;

		sms = GetUnitSMSId(support);
		oam2 = UseUnitSprite(sms) + 0x80 + (GetUnitDisplayedSpritePalette(leader) & 0xF) * 0x1000;

		switch (gpUnitIconWaitTable[sms & 0x7F].size & 0xF) {
		case 0:
			CallARM_PushToSecondaryOAM(OAM1_X(x + 0x200), OAM0_Y(0x100 + y),
				gObject_16x16, oam2 + OAM2_LAYER(3));
			break;
		case 1:
			CallARM_PushToSecondaryOAM(OAM1_X(x + 0x200), OAM0_Y(0x100 + y - 16),
				gObject_16x32, oam2 + OAM2_LAYER(3));
			break;
		case 2:
			CallARM_PushToSecondaryOAM(OAM1_X(x - 8 + 0x200), OAM0_Y(0x100 + y - 16),
				gObject_32x32, oam2 + OAM2_LAYER(3));
			break;
		default:
			break;
		}
	}
}

void PairUp_PutUnitSpritesOam(void)
{
	PairUp_PutSupportSpritesOam();
	PutUnitSpritesOam();
}

/* ------------------------------------------------------------------------------------------------------------------
 * Stat screen: vanilla's first page halves a rescuer's Skl and Spd and marks them with an arrow. Wraps its entry in the
 * page table (Installer.event) to hide a leader's US_RESCUING while it draws; the getters still add the bonus. Its Mov
 * has no getter, so the MOV bonus is added to the leader's movBonus for the draw.
 */

void PairUp_DisplayPage0(void)
{
	struct Unit *leader = gStatScreen.unit;
	struct Unit *support = PairUp_GetSupport(leader);
	int mov;

	if (!support) {
		DisplayPage0();
		return;
	}

	mov = PairUp_GetStatBonus(support, PAIR_UP_STAT_MOV);
	leader->movBonus += mov;

	PAIR_UP_SCREEN_LEADER_BYTE = leader->index;
	PAIR_UP_SCREEN_SUPPORT_BYTE = support->index;
	leader->state &= ~US_RESCUING;

	DisplayPage0();

	leader->state |= US_RESCUING;
	leader->movBonus -= mov;
	PAIR_UP_SCREEN_LEADER_BYTE = 0;
}

/*
 * The stat screen's per-frame routine that puts the red arrows on a rescuer's Skl and Spd (0x08088384, a
 * PROC_REPEAT of the stat screen's proc): wrapped (Installer.event) to hide a leader's US_RESCUING from it, as above.
 */
#define StatScreen_PutRescueArrows ((void (*)(ProcPtr))0x08088385)

void PairUp_StatScreen_PutRescueArrows(ProcPtr proc)
{
	struct Unit *leader = gStatScreen.unit;

	if (!PairUp_GetSupport(leader)) {
		StatScreen_PutRescueArrows(proc);
		return;
	}

	leader->state &= ~US_RESCUING;
	StatScreen_PutRescueArrows(proc);
	leader->state |= US_RESCUING;
}
