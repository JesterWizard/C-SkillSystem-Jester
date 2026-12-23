#pragma once

#include "common-chax.h"

/* Stat screen styles (Kernel/Wizardry/StatStyle), picked on the Options screen: gPlaySt.config2.stat_style */
enum stat_style_idx {
	STAT_STYLE_CLASSIC,
	STAT_STYLE_GLASS,  /* the chapel behind glass windows */
	STAT_STYLE_SLASH,  /* a faction colour wedge cut by a diagonal */
	STAT_STYLE_STONE,  /* a lit panel beside a flagged floor */
	STAT_STYLE_MIRROR, /* pages on the left, the portrait on the right */
	STAT_STYLE_ARCH,   /* the portrait in the middle, the page on both sides of it */
	STAT_STYLE_MURAL,  /* windows over the green wall, the portrait on the right */

	STAT_STYLE_COUNT, /* 8 at most: gPlaySt.config2.stat_style has 3 bits */
};

int StatStyle_Get(void);
void StatStyle_Set(int style);
const char *StatStyle_Name(int style);
const char *StatStyle_Desc(int style);

/* The style the stat screen is drawn in */
int StatStyle_Current(void);
bool StatStyle_IsHalfBody(void);
bool StatStyle_IsCentred(void);
bool StatStyle_HidesPlatform(void);
/* false when the pages are drawn where vanilla draws them */
bool StatStyle_MovesPages(void);

/* Draw hooks (DisplayLeftPanel, DisplayPage, the stat screen's per frame proc) */
void StatStyle_DrawUnit(void);
void StatStyle_FinishPanel(void);
void StatStyle_UnfinishPanel(void);
void StatStyle_HoldPanel(void);
void StatStyle_LayoutPage(int page);

/* Where things over a page, over the panel and in the title bar go: add to their usual x */
int StatStyle_PageShiftX(void);
int StatStyle_PanelShiftX(void);
int StatStyle_TitleShiftX(int *left, int *right, int *num);
void StatStyle_MovePoint(int *x, int *y);
