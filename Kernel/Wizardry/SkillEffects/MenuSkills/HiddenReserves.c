#include "common-chax.h"
#include "kernel-lib.h"
#include "skill-system.h"
#include "battle-system.h"
#include "save-data.h"
#include "hidden-reserves.h"
#include "constants/skills.h"
#include "constants/texts.h"

/*
 * Hidden Reserves: every point of damage a player unit with the skill takes in battle is stored, one byte per ally
 * slot (gHiddenReserves, units 1 to CONFIG_UNIT_AMT_ALLY, capped at 255). The Skills menu's Hidden Reserves opens a
 * slider (how much of the store to spend, all of it at first), then the weapon select like Attack; that fight's Atk is
 * raised by the amount chosen (1 for 1), and that much of the store is spent.
 *
 * The store lasts across maps: it is kept in the save tail of the game save and of the suspend save
 * (SaveTail.c, HiddenReserves_SaveTail), behind a magic word, so it changes neither the save layout nor its signature.
 * A new game clears it, and a unit that dies loses its store (its slot may be given to another unit later).
 *
 * The storage, the save and the battle hooks are built whatever the SID: SaveTail.c and the hook lists name them.
 */

#define HIDDEN_RESERVES_MAGIC 0x5248 /* "HR" */

struct HiddenReservesSave {
	u16 magic;
	u8 stored[HIDDEN_RESERVES_SLOTS];
};


/* The unit's byte in gHiddenReserves, or NULL for a unit that is not an ally */
u8 *HiddenReserves_Slot(struct Unit *unit)
{
	int index;

	if (!unit)
		return NULL;

	index = (u8)unit->index;
	if (index <= FACTION_BLUE || index > FACTION_BLUE + CONFIG_UNIT_AMT_ALLY)
		return NULL;

	return &gHiddenReserves[index - FACTION_BLUE - 1];
}

int HiddenReserves_Get(struct Unit *unit)
{
	u8 *slot = HiddenReserves_Slot(unit);

	return slot ? *slot : 0;
}

/* How much of the unit's store the Hidden Reserves attack spends: the slider's amount, at most the store */
static int HiddenReserves_Spend(struct Unit *unit)
{
	int stored = HiddenReserves_Get(unit);
	int spend = gHiddenReserves[HIDDEN_RESERVES_SPEND];

	return spend < stored ? spend : stored;
}

void HiddenReserves_NewGame(void)
{
	memset(gHiddenReserves, 0, HIDDEN_RESERVES_RAM);
}

void HiddenReserves_SaveTail(u8 *dst, const u32 size)
{
	struct HiddenReservesSave buf;

	if (size < sizeof(buf))
		return;

	buf.magic = HIDDEN_RESERVES_MAGIC;
	memcpy(buf.stored, gHiddenReserves, sizeof(buf.stored));
	WriteAndVerifySramFast(&buf, dst, sizeof(buf));
}

void HiddenReserves_LoadTail(u8 *src, const u32 size)
{
	struct HiddenReservesSave buf;

	HiddenReserves_NewGame();
	if (src == NULL || size < sizeof(buf))
		return;

	ReadSramFast(src, &buf, sizeof(buf));
	if (buf.magic == HIDDEN_RESERVES_MAGIC)
		memcpy(gHiddenReserves, buf.stored, sizeof(buf.stored));
}

/* The fight started from the Skills menu's Hidden Reserves (the weapon select keeps the SID in gActionData.unk08) */
static bool HiddenReserves_Spending(struct BattleUnit *bu)
{
#if defined(SID_HiddenReserves) && (COMMON_SKILL_VALID(SID_HiddenReserves))
	return gActionData.unk08 == SID_HiddenReserves && bu == &gBattleActor;
#else
	return false;
#endif
}

/* PreBattleCalcFuncs: the store as Atk, in the forecast and in the fight */
void PreBattleCalc_HiddenReserves(struct BattleUnit *attacker, struct BattleUnit *defender)
{
#if defined(SID_HiddenReserves) && (COMMON_SKILL_VALID(SID_HiddenReserves))
	if (!HiddenReserves_Spending(attacker))
		return;

	if (BattleFastSkillTester(attacker, SID_HiddenReserves))
		attacker->battleAttack += HiddenReserves_Spend(GetUnit(attacker->unit.index));
#endif
}

/* gExternalBattleToUnitHook: spend the store after a Hidden Reserves fight, then store the damage this fight dealt */
int HiddenReserves_OnBattleToUnit(struct BattleUnit *bu, struct Unit *unit)
{
#if defined(SID_HiddenReserves) && (COMMON_SKILL_VALID(SID_HiddenReserves))
	u8 *slot = HiddenReserves_Slot(unit);
	int stored, taken;

	if (!slot)
		return 0;

	if (unit->curHP == 0) {
		*slot = 0;
		return 0;
	}

	if (!SkillTester(unit, SID_HiddenReserves))
		return 0;

	stored = *slot;
	if (HiddenReserves_Spending(bu)) {
		stored -= HiddenReserves_Spend(unit);
		gHiddenReserves[HIDDEN_RESERVES_SPEND] = 0;
		gActionData.unk08 = 0;
	}

	taken = bu->hpInitial - bu->unit.curHP;
	if (taken > 0)
		stored += taken;

	*slot = stored > 0xFF ? 0xFF : stored;
#endif
	return 0;
}

#if defined(SID_HiddenReserves) && (COMMON_SKILL_VALID(SID_HiddenReserves))

u8 HiddenReserves_Usability(const struct MenuItemDef *def, int number)
{
	if (gActiveUnit->state & US_CANTOING)
		return MENU_NOTSHOWN;

	if (AttackCommandUsability(def, number) != MENU_ENABLED)
		return MENU_NOTSHOWN;

	if (HiddenReserves_Get(gActiveUnit) == 0)
		return MENU_DISABLED;

	return MENU_ENABLED;
}

/* ---- The slider: how much of the store to spend (LEFT/RIGHT by 1, L/R by 10) ---- */

static void HiddenReserves_PutNumber(char *buf, int n)
{
	char digits[4];
	int count = 0;

	do {
		int tens = 0;

		while (n >= 10) {
			n -= 10;
			tens++;
		}
		digits[count++] = '0' + n;
		n = tens;
	} while (n > 0 && count < 3);

	while (count > 0)
		*buf++ = digits[--count];
	*buf = 0;
}

static int HiddenReserves_SliderDraw(struct MenuProc *menu, struct MenuItemProc *item)
{
	char num[4];

	ClearText(&item->text);
	Text_SetColor(&item->text, TEXT_COLOR_SYSTEM_WHITE);
	Text_DrawString(&item->text, "Spend ");
	Text_SetColor(&item->text, TEXT_COLOR_SYSTEM_BLUE);
	HiddenReserves_PutNumber(num, gHiddenReserves[HIDDEN_RESERVES_SPEND]);
	Text_DrawString(&item->text, num);
	Text_SetColor(&item->text, TEXT_COLOR_SYSTEM_WHITE);
	Text_DrawString(&item->text, " of ");
	HiddenReserves_PutNumber(num, HiddenReserves_Get(gActiveUnit));
	Text_DrawString(&item->text, num);
	PutText(&item->text, TILEMAP_LOCATED(gBG0TilemapBuffer, item->xTile + 1, item->yTile));
	BG_EnableSyncByMask(BG0_SYNC_BIT);
	return 0;
}

static u8 HiddenReserves_SliderIdle(struct MenuProc *menu, struct MenuItemProc *item)
{
	int stored = HiddenReserves_Get(gActiveUnit);
	int spend = gHiddenReserves[HIDDEN_RESERVES_SPEND];
	u16 keys = gKeyStatusPtr->repeatedKeys;

	if (keys & DPAD_RIGHT)
		spend++;
	else if (keys & DPAD_LEFT)
		spend--;
	else if (keys & R_BUTTON)
		spend += 10;
	else if (keys & L_BUTTON)
		spend -= 10;
	else
		return 0;

	if (spend > stored)
		spend = stored;
	if (spend < 1)
		spend = 1;

	if (spend != gHiddenReserves[HIDDEN_RESERVES_SPEND]) {
		gHiddenReserves[HIDDEN_RESERVES_SPEND] = spend;
		HiddenReserves_SliderDraw(menu, item);
		PlaySoundEffect(0x67);
	}
	return 0;
}

static u8 HiddenReserves_SliderUsability(const struct MenuItemDef *def, int number)
{
	return MENU_ENABLED;
}

static u8 HiddenReserves_SliderSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	ResetIconGraphics();
	LoadIconPalettes(4);

	gActionData.unk08 = SID_HiddenReserves;
	gActionData.unitActionType = CONFIG_UNIT_ACTION_EXPA_ExecSkill;

	if (gActiveUnit->state & US_IN_BALLISTA)
		return StartUnitBallistaSelect(menu, item);

	return StartUnitWeaponSelect(menu, item);
}

static const struct MenuItemDef sHiddenReservesSliderItems[] = {
	{
		.name = "",
		.color = TEXT_COLOR_SYSTEM_WHITE,
		.isAvailable = HiddenReserves_SliderUsability,
		.onDraw = HiddenReserves_SliderDraw,
		.onSelected = HiddenReserves_SliderSelected,
		.onIdle = HiddenReserves_SliderIdle,
	},
	{ 0 },
};

static const struct MenuDef sHiddenReservesSliderDef = {
	.rect = { 1, 2, 11, 0 },
	.menuItems = sHiddenReservesSliderItems,
	.onBPress = ItemMenu_ButtonBPressed,
};

u8 HiddenReserves_OnSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	struct MenuRect rect = sHiddenReservesSliderDef.rect;
	struct MenuProc *slider;

	if (item->availability == MENU_DISABLED) {
		MenuFrozenHelpBox(menu, MSG_SKILL_HiddenReserves_FRtext);
		return MENU_ACT_SND6B;
	}

	/* All of it at first */
	gHiddenReserves[HIDDEN_RESERVES_SPEND] = HiddenReserves_Get(gActiveUnit);

	if (item->xTile >= 12)
		rect.x = 22 + 7 - rect.w;

	slider = StartMenuAt(&sHiddenReservesSliderDef, rect, NULL);
	StartSubtitleHelp(slider, GetStringFromIndex(MSG_SKILL_HiddenReserves_Slider));

	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A | MENU_ACT_CLEAR;
}

/* The weapon select turns the action into a fight; this runs only if it did not */
bool Action_HiddenReserves(ProcPtr parent)
{
	return true;
}

#endif
