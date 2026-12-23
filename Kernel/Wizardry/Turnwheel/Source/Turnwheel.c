#include "common-chax.h"
#include "kernel-lib.h"
#include "save-data.h"
#include "turnwheel.h"
#include "utf8.h"
#include "constants/texts.h"
#include "kernel/realtime-battle.h"

#define TURNWHEEL_MAGIC 0x4C485754 /* "TWHL" */
#define ENTRY_HEADER    8          /* u16 size, turn, subject (0: ended the turn), action, target, spans a phase, pad */
#define OLD_COPY        (gGenericBuffer + 0x1000)
#define OLD_COPY_SIZE   0x1000
#define ROWS            7

/*
 * The journal is one byte array spread over four pieces of RAM. The retired learned-skill block is split around
 * FreeMovement's hardcoded gFreeMoveFlag and iFRAM (0x2028920-0x2028953).
 */
#define SEG0_SIZE 0x180
#define SEG1_SIZE 0x32C
#define SEG2_AT   0x360
#define SEG2_SIZE (51 * 0x20 - SEG2_AT)
#define SEG3_SIZE (40 * 16)
#define JOURNAL_SIZE (SEG0_SIZE + SEG1_SIZE + SEG2_SIZE + SEG3_SIZE)

static u8 *J(u32 i)
{
	if (i < SEG0_SIZE)
		return gTurnwheelJournal + i;
	i -= SEG0_SIZE;

	if (i < SEG1_SIZE)
		return sReservedOldLearnedSkills + i;
	i -= SEG1_SIZE;

	if (i < SEG2_SIZE)
		return sReservedOldLearnedSkills + SEG2_AT + i;
	i -= SEG2_SIZE;

	return sStatDebuffStatusAllyOldSlot + i;
}

static u32 J16(u32 i)
{
	return *J(i) | (*J(i + 1) << 8);
}

static void SetJ16(u32 i, u32 value)
{
	*J(i) = value;
	*J(i + 1) = value >> 8;
}

static void Turnwheel_Clear(void)
{
	gTurnwheel.used = 0;
	gTurnwheel.open = TURNWHEEL_NONE;
	gTurnwheel.flags = 0;
}

static bool Turnwheel_Enabled(void)
{
	return gpKernelDesignerConfig->turnwheel_uses != 0 && !(gPlaySt.chapterStateBits & PLAY_FLAG_TUTORIAL);
}

static u32 BlockSum(int slot)
{
	struct SaveBlockInfo info;

	ReadSramFast(&gSram->saveBlockInfo[slot], &info, sizeof(info));
	return info.checksum32;
}

/* The history follows on only if the suspend block is still the one it last saw */
static bool Turnwheel_Follows(void)
{
	return gTurnwheel.magic == TURNWHEEL_MAGIC && gTurnwheel.sum == BlockSum(gTurnwheel.slot);
}

int Turnwheel_UsesLeft(void)
{
	int left = gpKernelDesignerConfig->turnwheel_uses - gTurnwheel.spent;

	return left > 0 ? left : 0;
}

void Turnwheel_ChapterInit(void)
{
	Turnwheel_Clear();
	gTurnwheel.magic = 0;
	gTurnwheel.spent = 0;
}

/* Drops the oldest entry, unless it is the one being recorded */
static bool Turnwheel_Evict(void)
{
	u32 i, size;

	if (gTurnwheel.used == 0 || gTurnwheel.open == 0)
		return false;

	size = J16(0);
	for (i = size; i < gTurnwheel.used; i++)
		*J(i - size) = *J(i);

	gTurnwheel.used -= size;
	if (gTurnwheel.open != TURNWHEEL_NONE)
		gTurnwheel.open -= size;

	return true;
}

static bool Turnwheel_Reserve(u32 bytes)
{
	while (gTurnwheel.used + bytes > JOURNAL_SIZE)
		if (!Turnwheel_Evict()) {
			Turnwheel_Clear();
			gTurnwheel.flags = TURNWHEEL_F_SKIP;
			return false;
		}

	return true;
}

/* Is this byte of the suspend block already in the open entry? Its older value is the one to keep. */
static bool Turnwheel_Holds(u32 offset)
{
	u32 i;

	if (gTurnwheel.open == TURNWHEEL_NONE)
		return false;

	for (i = gTurnwheel.open + ENTRY_HEADER; i < gTurnwheel.used; i += 3 + *J(i + 2)) {
		u32 at = J16(i);

		if (offset >= at && offset < at + *J(i + 2))
			return true;
	}

	return false;
}

static void Turnwheel_AddRun(u32 offset, const u8 *old, u32 len)
{
	u32 i;

	if (gTurnwheel.flags & TURNWHEEL_F_SKIP)
		return;

	if (gTurnwheel.open == TURNWHEEL_NONE) {
		if (!Turnwheel_Reserve(ENTRY_HEADER))
			return;

		gTurnwheel.open = gTurnwheel.used;
		SetJ16(gTurnwheel.used, ENTRY_HEADER);
		*J(gTurnwheel.used + 2) = gPlaySt.chapterTurnNumber;
		for (i = 3; i < ENTRY_HEADER; i++)
			*J(gTurnwheel.used + i) = 0;
		gTurnwheel.used += ENTRY_HEADER;
	}

	if (!Turnwheel_Reserve(3 + len))
		return;

	SetJ16(gTurnwheel.used, offset);
	*J(gTurnwheel.used + 2) = len;
	for (i = 0; i < len; i++)
		*J(gTurnwheel.used + 3 + i) = old[i];

	gTurnwheel.used += 3 + len;
	SetJ16(gTurnwheel.open, gTurnwheel.used - gTurnwheel.open);
}

void Turnwheel_BeginSave(int slot)
{
	(void)slot;

	if (Turnwheel_Enabled() && Turnwheel_Follows())
		return;

	/* A new history: this save is its starting point */
	Turnwheel_Clear();
	gTurnwheel.magic = 0;
}

void MSU_SaveBlueUnits(u8 *dst, const u32 size);
void MSU_SaveRedUnits(u8 *dst, const u32 size);
void MSU_SaveGreenUnits(u8 *dst, const u32 size);
void MSU_SavePurpleUnits(u8 *dst, const u32 size);

/* An entry is an action only if it changed a unit: timers and cursors change on every save */
static void Turnwheel_NoteChunk(const struct EmsChunk *cur)
{
	if (cur->save == MSU_SaveBlueUnits || cur->save == MSU_SaveRedUnits ||
	    cur->save == MSU_SaveGreenUnits || cur->save == MSU_SavePurpleUnits)
		gTurnwheel.flags |= TURNWHEEL_F_UNITS;
}

void Turnwheel_SaveChunk(const struct EmsChunk *cur, u8 *dst, u32 offset)
{
	u8 now[0x40];
	u32 size = cur->size;
	u32 i, at, len, start = 0, run = 0;

	if (gTurnwheel.magic != TURNWHEEL_MAGIC || size > OLD_COPY_SIZE) {
		cur->save(dst, size);
		return;
	}

	ReadSramFast(dst, OLD_COPY, size);
	cur->save(dst, size);

	for (at = 0; at < size; at += sizeof(now)) {
		len = size - at < sizeof(now) ? size - at : sizeof(now);
		ReadSramFast(dst + at, now, len);

		for (i = 0; i < len; i++) {
			if (now[i] != OLD_COPY[at + i] && !Turnwheel_Holds(offset + at + i)) {
				if (run == 0)
					start = at + i;
				run++;

				if (run < 0xFF)
					continue;
			} else if (run == 0) {
				continue;
			}

			Turnwheel_AddRun(offset + start, OLD_COPY + start, run);
			run = 0;

			Turnwheel_NoteChunk(cur);
		}
	}

	if (run != 0) {
		Turnwheel_AddRun(offset + start, OLD_COPY + start, run);
		Turnwheel_NoteChunk(cur);
	}
}

static bool Turnwheel_TurnWillEnd(void)
{
	return !gPlaySt.config.disableAutoEndTurns && GetPhaseAbleUnitCount(gPlaySt.faction) == 0;
}

/* An entry ends at a save the player can act from, so those are the only points to rewind to */
void Turnwheel_EndSave(int slot)
{
	bool idle = gActionData.suspendPointType == SUSPEND_POINT_PLAYERIDLE;
	bool stop = gPlaySt.faction == FACTION_BLUE &&
		    (idle || gActionData.suspendPointType == SUSPEND_POINT_PHASECHANGE);

	if (!Turnwheel_Enabled())
		return;

	/* An entry with no action of its own that spans another army's phase is the player ending the turn */
	if (gTurnwheel.open != TURNWHEEL_NONE && gPlaySt.faction != FACTION_BLUE)
		*J(gTurnwheel.open + 6) = true;

	if (stop) {
		if (gTurnwheel.open != TURNWHEEL_NONE && (gTurnwheel.flags & TURNWHEEL_F_UNITS)) {
			/* The action, unless the entry already has the one the turn ended on by itself */
			if (idle && !*J(gTurnwheel.open + 6) && !*J(gTurnwheel.open + 3)) {
				*J(gTurnwheel.open + 3) = gActionData.subjectIndex;
				*J(gTurnwheel.open + 4) = gActionData.unitActionType;
				*J(gTurnwheel.open + 5) = gActionData.targetIndex;
			}

			/*
			 * With the turn about to end by itself this is no point to rewind to (it would only end again), so
			 * the entry goes on over the other armies' phases.
			 */
			if (!(idle && Turnwheel_TurnWillEnd())) {
				gTurnwheel.open = TURNWHEEL_NONE;
				gTurnwheel.flags = 0;
			}
		}
		gTurnwheel.flags &= ~TURNWHEEL_F_SKIP;
	}

	gTurnwheel.magic = TURNWHEEL_MAGIC;
	gTurnwheel.slot = slot;
	gTurnwheel.sum = BlockSum(slot);
}

struct TurnwheelSave {
	u16 magic;
	u8 spent;
	u8 pad;
};

void Turnwheel_SaveTail(u8 *dst, const u32 size)
{
	struct TurnwheelSave buf = { (u16)TURNWHEEL_MAGIC, gTurnwheel.spent, 0 };

	if (size >= sizeof(buf))
		WriteAndVerifySramFast(&buf, dst, sizeof(buf));
}

void Turnwheel_LoadTail(u8 *src, const u32 size)
{
	struct TurnwheelSave buf;

	gTurnwheel.spent = 0;
	if (src == NULL || size < sizeof(buf))
		return;

	ReadSramFast(src, &buf, sizeof(buf));
	if (buf.magic == (u16)TURNWHEEL_MAGIC)
		gTurnwheel.spent = buf.spent;
}

/* How many entries are complete; the open one, if any, is after them */
static int Turnwheel_Count(void)
{
	u32 i, end = gTurnwheel.open != TURNWHEEL_NONE ? gTurnwheel.open : gTurnwheel.used;
	int count = 0;

	for (i = 0; i < end; i += J16(i))
		count++;

	return count;
}

static u32 Turnwheel_Entry(int index)
{
	u32 i = 0;

	while (index-- > 0)
		i += J16(i);

	return i;
}

/* Undoes every entry from `from` on, newest first, and makes the suspend save valid again */
static void Turnwheel_Apply(u32 from)
{
	u8 bytes[0x100];
	int slot = SAVE_ID_SUSPEND + GetLastSuspendSaveId();
	u8 *block = GetSaveWriteAddr(slot);
	struct SaveBlockInfo info;
	u32 i, k, end, len;

	while (gTurnwheel.used > from) {
		/* the newest entry */
		for (i = from; i + J16(i) < gTurnwheel.used; i += J16(i))
			;
		end = gTurnwheel.used;
		gTurnwheel.used = i;

		for (i += ENTRY_HEADER; i < end; i += 3 + len) {
			len = *J(i + 2);
			for (k = 0; k < len; k++)
				bytes[k] = *J(i + 3 + k);
			WriteAndVerifySramFast(bytes, block + J16(i), len);
		}
	}

	gTurnwheel.open = TURNWHEEL_NONE;
	gTurnwheel.flags = 0;
	gTurnwheel.spent++;
	if (SaveTail_TurnwheelOffset() + sizeof(struct TurnwheelSave) <= EMS_SIZE_SUS)
		Turnwheel_SaveTail(block + SaveTail_TurnwheelOffset(), sizeof(struct TurnwheelSave));

	info.magic32 = SAVEMAGIC32;
	info.kind = SAVEBLOCK_KIND_SUSPEND;
	WriteSaveBlockInfo(&info, slot);
	gTurnwheel.slot = slot;
	gTurnwheel.sum = BlockSum(slot);
}

/* ---- The command: a list of past actions, then the suspend save reloaded from inside the map ---- */

#define PICK_NONE  0xFFFF
#define PICK_OLDER 0xFFFE

#define L_LIST 1

struct TurnwheelProc {
	PROC_HEADER;
	u16 pick; /* PICK_NONE, PICK_OLDER or the journal offset to rewind to */
};

static const struct MenuDef sTurnwheelMenuDef;

static void Turnwheel_Start(struct TurnwheelProc *proc)
{
	LockGame();
	gTurnwheel.pad = 0; /* the list's page */
	proc->pick = PICK_NONE;
}

static void Turnwheel_OpenList(struct TurnwheelProc *proc)
{
	proc->pick = PICK_NONE;
	ResetTextFont();
	StartMenu(&sTurnwheelMenuDef, proc);
}

static void Turnwheel_Picked(struct TurnwheelProc *proc)
{
	if (proc->pick == PICK_OLDER)
		Proc_Goto(proc, L_LIST);
	else if (proc->pick == PICK_NONE) {
		/* cancelled. Proc_Goto can't reach a label after PROC_END, so the script ends here */
		UnlockGame();
		Proc_End(proc);
	}
}

static void Turnwheel_Reload(struct TurnwheelProc *proc)
{
	ProcPtr gameCtrl = Proc_Find(gProcScr_GameControl);
	u8 spent;

	if (!gameCtrl)
		return;

	Turnwheel_Apply(proc->pick);
	spent = gTurnwheel.spent;

	UnlockGame();
	EndAllMus();
	EndBMapMain();

	if (IsValidSuspendSave(SAVE_ID_SUSPEND))
		ReadSuspendSave(SAVE_ID_SUSPEND);
	gTurnwheel.spent = spent;

	Proc_Goto(gameCtrl, 8); /* the resume label of gProcScr_GameControl */
	Proc_End(proc);
}

static const struct ProcCmd ProcScr_Turnwheel[] = {
	PROC_CALL(Turnwheel_Start),
PROC_LABEL(L_LIST),
	PROC_SLEEP(1),
	PROC_CALL(Turnwheel_OpenList),
	PROC_YIELD,
	PROC_CALL(Turnwheel_Picked),
	PROC_CALL(StartMidFadeToBlack),
	PROC_REPEAT(WaitForFade),
	PROC_CALL(Turnwheel_Reload),
	PROC_END,
};

static int Turnwheel_ActionText(int action)
{
	switch (action) {
	case UNIT_ACTION_WAIT:
		return MSG_TURNWHEEL_WAIT;
	case UNIT_ACTION_COMBAT:
		return MSG_TURNWHEEL_ATTACK;
	case UNIT_ACTION_STAFF:
		return MSG_TURNWHEEL_STAFF;
	case UNIT_ACTION_USE_ITEM:
		return MSG_TURNWHEEL_ITEM;
	default:
		return MSG_TURNWHEEL_ACT;
	}
}

/* The entry the list's row shows (negative: none) */
static int Turnwheel_RowEntry(int row)
{
	return Turnwheel_Count() - 1 - (gTurnwheel.pad * ROWS + row);
}

static void Turnwheel_PutString(struct Text *text, int x, int msg)
{
	Text_SetCursor(text, x);
	Text_DrawString(text, Utf8ToNarrowFonts(GetStringFromIndex(msg)));
}

static u8 Turnwheel_RowAvailable(const struct MenuItemDef *def, int number)
{
	(void)def;

	return Turnwheel_RowEntry(number) >= 0 ? MENU_ENABLED : MENU_NOTSHOWN;
}

/* "T2 Eirika Attack", or "T2 End turn" */
static int Turnwheel_RowDraw(struct MenuProc *menu, struct MenuItemProc *item)
{
	u32 at = Turnwheel_Entry(Turnwheel_RowEntry(item->itemNumber));
	struct Unit *unit = GetUnit(*J(at + 3));
	struct Text *text = &item->text;

	Text_SetColor(text, TEXT_COLOR_SYSTEM_WHITE);
	Text_SetCursor(text, 0);
	Text_DrawString(text, "T");
	Text_SetCursor(text, 8);
	Text_DrawNumber(text, *J(at + 2));

	if (!*J(at + 3) || !UNIT_IS_VALID(unit)) {
		Turnwheel_PutString(text, 28, MSG_TURNWHEEL_END_TURN);
	} else {
		Turnwheel_PutString(text, 28, unit->pCharacterData->nameTextId);
		Turnwheel_PutString(text, 76, Turnwheel_ActionText(*J(at + 4)));
	}

	PutText(text, BG_GetMapBuffer(menu->frontBg) + TILEMAP_INDEX(item->xTile, item->yTile));
	return 0;
}

static u8 Turnwheel_RowSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	struct TurnwheelProc *proc = (void *)menu->proc_parent;

	proc->pick = Turnwheel_Entry(Turnwheel_RowEntry(item->itemNumber));
	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A | MENU_ACT_CLEAR;
}

/* The last row: the rewinds left, and with more than a page of actions, the way to the older ones */
static int Turnwheel_LeftDraw(struct MenuProc *menu, struct MenuItemProc *item)
{
	Text_SetColor(&item->text, TEXT_COLOR_SYSTEM_BLUE);
	if (Turnwheel_Count() > ROWS)
		Turnwheel_PutString(&item->text, 0, MSG_TURNWHEEL_OLDER);
	Text_SetCursor(&item->text, 80);
	Text_DrawNumber(&item->text, Turnwheel_UsesLeft());
	Turnwheel_PutString(&item->text, 88, MSG_TURNWHEEL_LEFT);
	PutText(&item->text, BG_GetMapBuffer(menu->frontBg) + TILEMAP_INDEX(item->xTile, item->yTile));
	return 0;
}

/* The older actions; after the last page, the newest again */
static u8 Turnwheel_OlderSelected(struct MenuProc *menu, struct MenuItemProc *item)
{
	struct TurnwheelProc *proc = (void *)menu->proc_parent;

	(void)item;

	if (Turnwheel_Count() <= ROWS)
		return MENU_ACT_SND6B;

	gTurnwheel.pad++;
	if (gTurnwheel.pad * ROWS >= Turnwheel_Count())
		gTurnwheel.pad = 0;

	proc->pick = PICK_OLDER;
	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A | MENU_ACT_CLEAR;
}

#define TURNWHEEL_ROW(n) \
	{"", 0, 0, 0, (n) + 1, Turnwheel_RowAvailable, Turnwheel_RowDraw, Turnwheel_RowSelected, 0, 0, 0}

static const struct MenuItemDef sTurnwheelMenuItems[] = {
	TURNWHEEL_ROW(0),
	TURNWHEEL_ROW(1),
	TURNWHEEL_ROW(2),
	TURNWHEEL_ROW(3),
	TURNWHEEL_ROW(4),
	TURNWHEEL_ROW(5),
	TURNWHEEL_ROW(6),
	{"", 0, 0, 0, ROWS + 1, MenuAlwaysEnabled, Turnwheel_LeftDraw, Turnwheel_OlderSelected, 0, 0, 0},
	MenuItemsEnd
};

static const struct MenuDef sTurnwheelMenuDef = {
	{7, 1, 16, 0},
	0,
	sTurnwheelMenuItems,
	0, 0, 0,
	MenuCancelSelect,
	0, 0
};

u8 MapMenu_TurnwheelAvailable(const struct MenuItemDef *def, int number)
{
	(void)def;
	(void)number;

	if (!Turnwheel_Enabled() || IsRealtimeBattleActive() || !Turnwheel_Follows() || Turnwheel_Count() == 0)
		return MENU_NOTSHOWN;

	return Turnwheel_UsesLeft() ? MENU_ENABLED : MENU_DISABLED;
}

int MapMenu_TurnwheelDraw(struct MenuProc *menu, struct MenuItemProc *item)
{
	if (item->availability == MENU_DISABLED)
		Text_SetColor(&item->text, TEXT_COLOR_SYSTEM_GRAY);

	Turnwheel_PutString(&item->text, 0, item->def->nameMsgId);
	PutText(&item->text, BG_GetMapBuffer(menu->frontBg) + TILEMAP_INDEX(item->xTile, item->yTile));
	return 0;
}

u8 MapMenu_TurnwheelCommand(struct MenuProc *menu, struct MenuItemProc *menuItem)
{
	(void)menu;

	if (menuItem->availability == MENU_DISABLED)
		return MENU_ACT_SND6B;

	Proc_Start(ProcScr_Turnwheel, PROC_TREE_3);
	return MENU_ACT_SKIPCURSOR | MENU_ACT_END | MENU_ACT_SND6A | MENU_ACT_CLEAR;
}
