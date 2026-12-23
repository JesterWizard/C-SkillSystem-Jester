#pragma once

#include "common-chax.h"
#include "save-data.h"

/*
 * Turnwheel (Kernel/Wizardry/Turnwheel, Documentation/Features/Turnwheel.md): the suspend save in SRAM is the state
 * before the action being saved, so the history is only the bytes each save changes, as they were before it.
 */

/* RAM only. 0x13 bytes are reserved for it, to keep the address word-aligned. */
struct TurnwheelState {
	u32 magic;
	u32 sum;	/* checksum of the last suspend block this history follows */
	u16 used;	/* journal bytes in use */
	u16 open;	/* offset of the entry still being recorded, or TURNWHEEL_NONE */
	u8 slot;	/* that block's SaveBlockInfo index */
	u8 spent;	/* rewinds used this chapter, also kept in the suspend save's tail */
	u8 flags;
	u8 pad;
};

#define TURNWHEEL_NONE 0xFFFF

#define TURNWHEEL_F_UNITS 1 /* the open entry changed a unit */
#define TURNWHEEL_F_SKIP  2 /* the open entry did not fit: record nothing until it ends */

extern struct TurnwheelState gTurnwheel;

/* The journal's RAM: a new allocation and two retired ones (include/link/config-memmap.s) */
extern u8 gTurnwheelJournal[];
extern u8 sReservedOldLearnedSkills[];
extern u8 sStatDebuffStatusAllyOldSlot[];

void Turnwheel_BeginSave(int slot);
void Turnwheel_SaveChunk(const struct EmsChunk *cur, u8 *dst, u32 offset);
void Turnwheel_EndSave(int slot);
void Turnwheel_SaveTail(u8 *dst, const u32 size);
void Turnwheel_LoadTail(u8 *src, const u32 size);
void Turnwheel_ChapterInit(void);
int Turnwheel_UsesLeft(void);
u8 MapMenu_TurnwheelAvailable(const struct MenuItemDef *def, int number);
u8 MapMenu_TurnwheelCommand(struct MenuProc *menu, struct MenuItemProc *menuItem);
int MapMenu_TurnwheelDraw(struct MenuProc *menu, struct MenuItemProc *menuItem);
u32 SaveTail_TurnwheelOffset(void);
