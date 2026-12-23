#pragma once

#include "common-chax.h"

/* Stat screen styles (Kernel/Wizardry/StatStyle), picked on the Options screen: gPlaySt.config2.stat_style */
enum stat_style_idx {
	STAT_STYLE_CLASSIC,
	STAT_STYLE_GLASS, /* the chapel behind glass windows */
	STAT_STYLE_SLASH, /* a faction colour wedge cut by a diagonal */

	STAT_STYLE_COUNT,
};

int StatStyle_Get(void);
void StatStyle_Set(int style);
const char *StatStyle_Name(int style);
const char *StatStyle_Desc(int style);

/* The style the stat screen is drawn in: Classic when the chosen one can't be */
int StatStyle_Current(void);
bool StatStyle_IsHalfBody(void);
void StatStyle_DrawUnit(void);
void StatStyle_KeepPanel(void);
void StatStyle_HoldPanel(void);
void StatStyle_MoveHelpCursor(int *x, int *y);
void StatStyle_NarrowPage(int page);
void StatStyle_ApplyPalette(struct Unit *unit);
