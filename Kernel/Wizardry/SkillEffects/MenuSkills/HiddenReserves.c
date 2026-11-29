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
 * bar (how much of the store to spend, all of it at first), then the weapon select like Attack; that fight's Atk is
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

/*
 * ---- The bar: how much of the store to spend ----
 *
 * A window in the middle of the screen: "Hidden Reserves" on the left, "spend/store" on the right, and under them a
 * bar filled in proportion (12/12 full, 6/12 half). LEFT/RIGHT take 1 off or add 1; held, the change repeats faster
 * and faster. A goes on to the weapon select, B back to the unit menu. Like a menu, it locks the game (the player
 * phase waits) until it ends.
 *
 * The bar is drawn into the tiles of a Text (two 8x8 tiles per 8-pixel column, top then bottom), built in RAM and
 * copied to VRAM 16 bits at a time.
 */

enum {
	HRBAR_X = 6, HRBAR_Y = 6, HRBAR_W = 18, HRBAR_H = 6,  /* window, in tiles */
	HRBAR_TILES = HRBAR_W - 2,                           /* bar width, in tiles */
	HRBAR_NUM_TILES = 5,
	HRBAR_DELAY = 16,                                    /* frames held before it repeats */

	/* BG palette 0 indices (the text palette): outline, filled, empty */
	HRBAR_COL_EDGE = 3, HRBAR_COL_FILL = 7, HRBAR_COL_EMPTY = 5,
};

struct HiddenReservesBarProc {
	PROC_HEADER;
	struct Text title;
	struct Text num;
	struct Text bar;
	s16 held;
	s16 next;
};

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

static void HiddenReserves_DrawBar(struct HiddenReservesBarProc *proc)
{
	int stored = HiddenReserves_Get(gActiveUnit);
	int spend = gHiddenReserves[HIDDEN_RESERVES_SPEND];
	int inner = HRBAR_TILES * 8 - 2;
	int fill = stored > 0 ? Div(spend * inner, stored) : 0;
	char buf[12], *it;
	u32 tiles[16];
	u8 *dst;
	int c, row, x;

	/* "spend/store", right-aligned */
	HiddenReserves_PutNumber(buf, spend);
	for (it = buf; *it; it++)
		;
	*it++ = '/';
	HiddenReserves_PutNumber(it, stored);
	ClearText(&proc->num);
	Text_InsertDrawString(&proc->num, HRBAR_NUM_TILES * 8 - GetStringTextLen(buf), TEXT_COLOR_SYSTEM_BLUE, buf);
	PutText(&proc->num, gBG0TilemapBuffer + TILEMAP_INDEX(HRBAR_X + HRBAR_W - 1 - HRBAR_NUM_TILES, HRBAR_Y + 1));

	/* The bar: rows 4 and 11 are its edge, 5 to 10 its inside; columns 0 and inner + 1 its ends */
	Text_SetCursor(&proc->bar, 0);
	dst = GetTextDrawDest(&proc->bar);

	for (c = 0; c < HRBAR_TILES; c++) {
		CpuFill32(0, tiles, sizeof(tiles));

		for (row = 4; row < 12; row++) {
			u32 *line = &tiles[(row >> 3) * 8 + (row & 7)];

			for (x = 0; x < 8; x++) {
				int px = c * 8 + x, color;

				if (row == 4 || row == 11 || px == 0 || px == inner + 1)
					color = HRBAR_COL_EDGE;
				else if (px <= fill)
					color = HRBAR_COL_FILL;
				else
					color = HRBAR_COL_EMPTY;

				*line |= color << (x * 4);
			}
		}
		CpuCopy16(tiles, dst + c * 0x40, sizeof(tiles));
	}
	PutText(&proc->bar, gBG0TilemapBuffer + TILEMAP_INDEX(HRBAR_X + 1, HRBAR_Y + 3));

	BG_EnableSyncByMask(BG0_SYNC_BIT);
}

static void HiddenReserves_BarInit(struct HiddenReservesBarProc *proc)
{
	ResetTextFont();
	ResetText();
	ClearBg0Bg1();

	DrawUiFrame(BG_GetMapBuffer(1), HRBAR_X, HRBAR_Y, HRBAR_W, HRBAR_H, TILEREF(0, 0), 0);

	InitText(&proc->title, 9);
	InitText(&proc->num, HRBAR_NUM_TILES);
	InitText(&proc->bar, HRBAR_TILES);

	Text_InsertDrawString(&proc->title, 0, TEXT_COLOR_SYSTEM_WHITE, GetStringFromIndex(MSG_SKILL_HiddenReserves_NAME));
	PutText(&proc->title, gBG0TilemapBuffer + TILEMAP_INDEX(HRBAR_X + 1, HRBAR_Y + 1));

	proc->held = 0;
	proc->next = 0;

	HiddenReserves_DrawBar(proc);
	BG_EnableSyncByMask(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

static void HiddenReserves_BarClose(void)
{
	ClearBg0Bg1();
	BG_EnableSyncByMask(BG0_SYNC_BIT | BG1_SYNC_BIT);
	UnlockGame();
}

/* One step, or none: pressed, one at once; held, again after HRBAR_DELAY frames, then sooner and sooner */
static int HiddenReserves_BarStep(struct HiddenReservesBarProc *proc, u16 held, u16 pressed)
{
	int dir = (held & DPAD_RIGHT) ? 1 : (held & DPAD_LEFT) ? -1 : 0;
	int gap;

	if (dir == 0) {
		proc->held = 0;
		return 0;
	}

	if (pressed & (DPAD_RIGHT | DPAD_LEFT)) {
		proc->held = 0;
		proc->next = HRBAR_DELAY;
		return dir;
	}

	proc->held++;
	if (proc->held < proc->next)
		return 0;

	/* 8 frames between steps at first, one fewer every 12 frames held, down to every frame */
	gap = 8 - Div(proc->held - HRBAR_DELAY, 12);
	proc->next = proc->held + (gap < 1 ? 1 : gap);
	return dir;
}

static void HiddenReserves_BarIdle(struct HiddenReservesBarProc *proc)
{
	int stored = HiddenReserves_Get(gActiveUnit);
	int spend = gHiddenReserves[HIDDEN_RESERVES_SPEND];

	if (gKeyStatusPtr->newKeys & A_BUTTON) {
		HiddenReserves_BarClose();
		PlaySoundEffect(0x6A);

		ResetIconGraphics();
		LoadIconPalettes(4);

		gActionData.unk08 = SID_HiddenReserves;
		gActionData.unitActionType = CONFIG_UNIT_ACTION_EXPA_ExecSkill;

		if (gActiveUnit->state & US_IN_BALLISTA)
			StartUnitBallistaSelect(NULL, NULL);
		else
			StartUnitWeaponSelect(NULL, NULL);

		Proc_Break(proc);
		return;
	}

	if (gKeyStatusPtr->newKeys & B_BUTTON) {
		HiddenReserves_BarClose();
		gHiddenReserves[HIDDEN_RESERVES_SPEND] = 0;
		ItemMenu_ButtonBPressed(NULL, NULL);
		PlaySoundEffect(0x6B);
		Proc_Break(proc);
		return;
	}

	spend += HiddenReserves_BarStep(proc, gKeyStatusPtr->heldKeys, gKeyStatusPtr->newKeys);
	if (spend > stored)
		spend = stored;
	if (spend < 1)
		spend = 1;

	if (spend != gHiddenReserves[HIDDEN_RESERVES_SPEND]) {
		gHiddenReserves[HIDDEN_RESERVES_SPEND] = spend;
		HiddenReserves_DrawBar(proc);
		PlaySoundEffect(0x67);
	}
}

static const struct ProcCmd ProcScr_HiddenReservesBar[] = {
	PROC_NAME("HiddenReservesBar"),
	PROC_YIELD,
	PROC_CALL(HiddenReserves_BarInit),
	PROC_REPEAT(HiddenReserves_BarIdle),
	PROC_END,
};

u8 HiddenReserves_OnSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	if (item->availability == MENU_DISABLED) {
		MenuFrozenHelpBox(menu, MSG_SKILL_HiddenReserves_FRtext);
		return MENU_ACT_SND6B;
	}

	/* All of it at first */
	gHiddenReserves[HIDDEN_RESERVES_SPEND] = HiddenReserves_Get(gActiveUnit);

	/* Locked now, not a frame later: the menu's end unlocks the game, and the player phase must keep waiting */
	LockGame();
	Proc_Start(ProcScr_HiddenReservesBar, PROC_TREE_3);

	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A | MENU_ACT_CLEAR;
}

/* The weapon select turns the action into a fight; this runs only if it did not */
bool Action_HiddenReserves(ProcPtr parent)
{
	return true;
}

#endif
