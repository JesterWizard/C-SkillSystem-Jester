#pragma once

#include "common-chax.h"

/* Hidden Reserves (Kernel/Wizardry/SkillEffects/MenuSkills/HiddenReserves.c): damage stored per ally slot */
#define HIDDEN_RESERVES_SLOTS CONFIG_UNIT_AMT_ALLY
/* The byte after the slots: how much of the store the next Hidden Reserves attack spends (the slider), RAM only */
#define HIDDEN_RESERVES_SPEND HIDDEN_RESERVES_SLOTS
#define HIDDEN_RESERVES_RAM   0x2C

extern u8 gHiddenReserves[HIDDEN_RESERVES_RAM];

u8 *HiddenReserves_Slot(struct Unit *unit);
int HiddenReserves_Get(struct Unit *unit);
void HiddenReserves_NewGame(void);
void HiddenReserves_SaveTail(u8 *dst, const u32 size);
void HiddenReserves_LoadTail(u8 *src, const u32 size);
void PreBattleCalc_HiddenReserves(struct BattleUnit *attacker, struct BattleUnit *defender);
int HiddenReserves_OnBattleToUnit(struct BattleUnit *bu, struct Unit *unit);
