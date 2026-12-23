#include "common-chax.h"
#include "kernel-lib.h"
#include "stat-style.h"
#include "statscreen.h"
#include "stat-screen.h"
#include "face.h"
#include "mu.h"
#include "constants/texts.h"

#include "StatStyleData.h"

/*
 * The styles' backdrops take the place of the scrolling one: a still 240x160 image on BG3, its tiles where the
 * scrolling one's go and one palette bank of its two.
 */
#define STAT_STYLE_BG_VRAM 0xB000
#define STAT_STYLE_BG_CHR ((STAT_STYLE_BG_VRAM - 0x8000) / CHR_SIZE) /* BG3's tiles start at 0x8000 */
#define STAT_STYLE_BG_PAL 0xE

extern const u8 Img_StatStyleGlass[];
extern const u8 Img_StatStyleSlash[];
extern const u8 Img_StatStyleGlassHalf[];
extern const u8 Img_StatStyleSlashHalf[];

/*
 * A halfbody's 256x64 sheet takes the backdrop's usual place and is shown on BG1 (the panel chrome's, free
 * here); its backdrop, stored as tiles and a map, goes after it. BG1's and BG3's tiles start at 0x8000.
 */
#define HALF_ART_VRAM 0xB000
#define HALF_ART_CHR ((HALF_ART_VRAM - 0x8000) / CHR_SIZE)
#define HALF_ART_PAL 0xF
#define HALF_BG_VRAM 0xD000
#define HALF_BG_CHR ((HALF_BG_VRAM - 0x8000) / CHR_SIZE)

/* The panel's part under the pages' copy: BG0 columns 12-14 of rows 18-19, kept in gUiTmScratchB */
#define KEEP_X 12
#define KEEP_Y 18
#define KEEP_W 3

int StatStyle_Get(void)
{
	int style = gPlaySt.config2.stat_style;

	return style < STAT_STYLE_COUNT ? style : STAT_STYLE_CLASSIC;
}

void StatStyle_Set(int style)
{
	gPlaySt.config2.stat_style = style;
}

const char *StatStyle_Name(int style)
{
	static const u16 names[STAT_STYLE_COUNT] = {
		MSG_STAT_STYLE_CLASSIC, MSG_STAT_STYLE_GLASS, MSG_STAT_STYLE_SLASH,
	};

	return GetStringFromIndex(names[style]);
}

const char *StatStyle_Desc(int style)
{
	static const u16 descs[STAT_STYLE_COUNT] = {
		MSG_STAT_STYLE_DESC_CLASSIC, MSG_STAT_STYLE_DESC_GLASS, MSG_STAT_STYLE_DESC_SLASH,
	};

	return GetStringFromIndex(descs[style]);
}

int StatStyle_Current(void)
{
	return StatStyle_Get();
}

static const struct FaceData *UnitFace(struct Unit *unit)
{
	return GetPortraitData(GetUnitPortraitId(unit));
}

bool StatStyle_IsHalfBody(void)
{
	/* true only for a halfbody face with half_body_portraits on */
	return StatStyle_Current() != STAT_STYLE_CLASSIC && HalfBody_UsesTwoPalettes(UnitFace(gStatScreen.unit));
}

void StatStyle_ApplyPalette(struct Unit *unit)
{
	const u16 *pal;
	int faction;
	bool half = HalfBody_UsesTwoPalettes(UnitFace(unit));

	switch (UNIT_FACTION(unit)) {
	case FACTION_BLUE:
		faction = 0;
		break;
	case FACTION_RED:
		faction = 1;
		break;
	case FACTION_GREEN:
		faction = 2;
		break;
	default:
		faction = 3;
		break;
	}

	switch (StatStyle_Current()) {
	case STAT_STYLE_GLASS:
		pal = half ? sStatStylePal_GlassHalf[0] : sStatStylePal_Glass[0];
		break;

	case STAT_STYLE_SLASH:
		pal = half ? sStatStylePal_SlashHalf[faction] : sStatStylePal_Slash[faction];
		break;

	default:
		return;
	}

	ApplyPalette(pal, STAT_STYLE_BG_PAL);
}

/*
 * The halfbody's sprite pieces (RightMugOAM, HalfBodyPortraits_Installer.event) as BG tiles. Every piece sits
 * on the 8x8 grid of a 128x128 face, so each one is a block of the sheet's tiles.
 */
struct HalfPiece {
	u8 x, y, w, h; /* in tiles */
	u8 tile;
};

static const struct HalfPiece sHalfPieces[] = {
	{  4,  0, 8, 4, 0x00 }, {  4,  4, 8, 4, 0x08 }, {  2,  0, 2, 2, 0x9A }, { 12,  0, 2, 2, 0xDA },
	{  4,  8, 4, 2, 0x10 }, {  8,  8, 4, 2, 0x50 },
	{  2,  6, 2, 4, 0x14 }, { 12,  6, 2, 4, 0x16 }, { 14,  6, 2, 4, 0x96 }, {  0,  6, 2, 4, 0x98 },
	{  2,  2, 2, 4, 0x92 }, { 12,  2, 2, 4, 0x94 },
	{  0, 10, 2, 4, 0x80 }, {  2, 10, 4, 4, 0x82 }, {  6, 10, 4, 4, 0x86 }, { 10, 10, 4, 4, 0x8A },
	{ 14, 10, 2, 4, 0x8E },
	{  0, 14, 2, 2, 0x90 }, {  2, 14, 4, 2, 0x5C }, {  6, 14, 4, 2, 0x9C }, { 10, 14, 4, 2, 0xDC },
	{ 14, 14, 2, 2, 0xD0 },
};

/* The stat screen blends BG1 away (its chrome's effect): take it out of the blend while it holds the art */
static void ShowArt(void)
{
	gLCDControlBuffer.bldcnt.target1_bg1_on = 0;
	/* vanilla's window over x 96-97, its panel divider, shows only BG3 and sprites: it cut through the art */
	gLCDControlBuffer.wincnt.win0_enableBg1 = 1;
}

static void DrawHalfBody(const struct FaceData *info)
{
	int i, x, y;

	SetBackgroundTileDataOffset(BG_1, 0x8000);
	Decompress(info->img, (void *)(VRAM + HALF_ART_VRAM));
	ApplyPalette(info->pal, HALF_ART_PAL);

	/* last piece first, so that the earlier one wins where two meet, as with sprites */
	for (i = ARRAY_COUNT(sHalfPieces) - 1; i >= 0; i--) {
		const struct HalfPiece *piece = &sHalfPieces[i];

		for (y = 0; y < piece->h; y++)
			for (x = 0; x < piece->w; x++)
				gBG1TilemapBuffer[TILEMAP_INDEX(piece->x + x, piece->y + y)] =
					TILEREF(HALF_ART_CHR + piece->tile + y * 32 + x, HALF_ART_PAL);
	}

	/* 128 wide in a 120 wide column */
	BG_SetPosition(BG_1, 4, 0);
}

/* The backdrop and, for a halfbody, the large art, for the unit on screen (DisplayLeftPanel) */
void StatStyle_DrawUnit(void)
{
	bool half = StatStyle_IsHalfBody();
	const u8 *img;
	const u16 *map = NULL;
	int x, y;

	if (StatStyle_Current() == STAT_STYLE_CLASSIC)
		return;

	if (StatStyle_Current() == STAT_STYLE_GLASS) {
		img = half ? Img_StatStyleGlassHalf : Img_StatStyleGlass;
		map = half ? sStatStyleMap_GlassHalf : NULL;
	} else {
		img = half ? Img_StatStyleSlashHalf : Img_StatStyleSlash;
		map = half ? sStatStyleMap_SlashHalf : NULL;
	}

	Decompress(img, (void *)(VRAM + (half ? HALF_BG_VRAM : STAT_STYLE_BG_VRAM)));

	for (y = 0; y < 20; y++)
		for (x = 0; x < 30; x++)
			gBG3TilemapBuffer[TILEMAP_INDEX(x, y)] =
				TILEREF(map ? HALF_BG_CHR + map[y * 30 + x] : STAT_STYLE_BG_CHR + y * 30 + x,
					STAT_STYLE_BG_PAL);

	StatStyle_ApplyPalette(gStatScreen.unit);
	BG_Fill(gBG1TilemapBuffer, 0);

	if (half) {
		DrawHalfBody(UnitFace(gStatScreen.unit));

		/* the large art takes the face box's and the map sprite's place */
		TileMap_FillRect(gBG2TilemapBuffer, 12, 11, 0);
		BG_EnableSyncByMask(BG2_SYNC_BIT);
		if (gStatScreen.mu)
			HideMu(gStatScreen.mu);
	} else {
		SetBackgroundTileDataOffset(BG_1, 0);
		BG_SetPosition(BG_1, 0, 0);
	}

	BG_SetPosition(BG_3, 0, 0);
	BG_EnableSyncByMask(BG1_SYNC_BIT | BG3_SYNC_BIT);
	if (half)
		ShowArt();
}

/*
 * Beside a halfbody a page has 15 tiles, not 18. Each page gives up three columns that are blank or inside a
 * long bar or a gap, by band of rows: {first row past the band, the three columns}.
 */
struct NarrowBand {
	u8 end;
	u8 drop[3];
};

static const struct NarrowBand sNarrowUnit[] = { { 7, { 0, 7, 15 } }, { 15, { 0, 7, 16 } }, { 18, { 0, 1, 2 } } };
static const struct NarrowBand sNarrowItem[] = {
	{ 10, { 0, 11, 14 } }, { 13, { 0, 12, 16 } }, { 18, { 0, 5, 16 } },
};
static const struct NarrowBand sNarrowSkill[] = { { 18, { 0, 3, 17 } } };
static const struct NarrowBand sNarrowSupport[] = { { 18, { 15, 16, 17 } } };
static const struct NarrowBand sNarrowRight[] = { { 18, { 0, 16, 17 } } };
static const struct NarrowBand sNarrowPromo[] = { { 18, { 0, 1, 2 } } };

static void NarrowRow(u16 *row, const u8 *drop)
{
	u16 out[18] = { 0 };
	int x, k = 3;

	for (x = 0; x < 18; x++)
		if (x != drop[0] && x != drop[1] && x != drop[2])
			out[k++] = row[x];

	for (x = 0; x < 18; x++)
		row[x] = out[x];
}

/*
 * The growth chart keeps its width: the chart moves one tile right, the labels left of it three, the ones over
 * and under it one, and the legend (rows 16-17) two.
 */
static void NarrowGrowthRow(u16 *text, u16 *chart, int y)
{
	u16 out[18] = { 0 };
	int x;

	for (x = 17; x >= 0; x--) {
		int to;

		if (y >= 16)
			to = x <= 7 ? x + 2 : x;
		else if (y < 2 || y >= 14)
			to = x + 1;
		else
			to = x < 7 ? x + 3 : x;

		if (to < 18 && text[x])
			out[to] = text[x];
	}

	for (x = 0; x < 18; x++)
		text[x] = out[x];

	/* the legend's swatches are in the chart's layer, and move with their text */
	if (y >= 16) {
		for (x = 7; x >= 0; x--) {
			chart[x + 2] = chart[x];
			chart[x] = 0;
		}
		return;
	}

	for (x = 17; x > 0; x--)
		chart[x] = chart[x - 1];
	chart[0] = 0;
}

/* Saves the end of the panel's bottom row, which the pages' copy blanks */
void StatStyle_KeepPanel(void)
{
	TileMap_CopyRect(gBG0TilemapBuffer + TILEMAP_INDEX(KEEP_X, KEEP_Y),
			 gUiTmScratchB + TILEMAP_INDEX(KEEP_X, KEEP_Y), KEEP_W, 2);
}

/* Puts it back, every frame (PageNumCtrl_DisplayMuPlatform) */
void StatStyle_HoldPanel(void)
{
	TileMap_CopyRect(gUiTmScratchB + TILEMAP_INDEX(KEEP_X, KEEP_Y),
			 gBG0TilemapBuffer + TILEMAP_INDEX(KEEP_X, KEEP_Y), KEEP_W, 2);
	BG_EnableSyncByMask(BG0_SYNC_BIT);

	if (!gStatScreen.inTransition)
		ShowArt();
}

static const struct NarrowBand *PageBands(int page)
{
	switch (page) {
	case 0:
		return sNarrowUnit;
	case 1:
		return sNarrowItem;
	case 2:
		return sNarrowSkill;
	case 3:
		return sNarrowSupport;
	case PAGE_PROMOTIONS:
		return sNarrowPromo;
	case PAGE_GAIDEN_MAGIC:
	case PAGE_PERSONAL_DATA:
	case PAGE_SKILL_TREE:
		return sNarrowRight;
	default:
		return NULL;
	}
}

/* Called by DisplayPage once a page is in gUiTmScratchA (text) and gUiTmScratchC (bars) */
void StatStyle_NarrowPage(int page)
{
	const struct NarrowBand *band;
	int y;

	if (!StatStyle_IsHalfBody())
		return;

	if (page == PAGE_GROWTH_RADAR) {
		for (y = 0; y < 18; y++)
			NarrowGrowthRow(&gUiTmScratchA[TILEMAP_INDEX(0, y)], &gUiTmScratchC[TILEMAP_INDEX(0, y)],
					y);
		return;
	}

	band = PageBands(page);
	if (!band)
		return;

	for (y = 0; y < 18; y++) {
		while (y >= band->end)
			band++;

		NarrowRow(&gUiTmScratchA[TILEMAP_INDEX(0, y)], band->drop);
		NarrowRow(&gUiTmScratchC[TILEMAP_INDEX(0, y)], band->drop);
	}
}

/* Moves a help box cursor on a stat screen beside a halfbody to where its subject went */
void StatStyle_MoveHelpCursor(int *x, int *y)
{
	const struct NarrowBand *band;
	int page, col, row, i, to;

	if (!Proc_Find(gProcScr_StatScreen) || !StatStyle_IsHalfBody())
		return;

	/* the panel: name, class, LV and HP, in two rows under the art */
	if (*x < 96) {
		int name = *y < 96, class = !name && *y < 112, lv = !name && !class && *y < 128;

		if (*y < 72)
			return;

		*x = name ? 4 : class ? 56 : lv ? 4 : 64;
		*y = name || class ? 128 : 144;
		return;
	}

	col = (*x - 96) / 8;
	row = (*y - 16) / 8;
	if (row < 0 || row >= 18 || col >= 18)
		return;

	page = TranslateStatPageId(gStatScreen.page);
	if (page == PAGE_GROWTH_RADAR) {
		if (row >= 16)
			to = col <= 7 ? col + 2 : col;
		else if (row < 2 || row >= 14)
			to = col + 1;
		else
			to = col < 7 ? col + 3 : col;
	} else {
		band = PageBands(page);
		if (!band)
			return;

		while (row >= band->end)
			band++;

		to = 3 + col;
		for (i = 0; i < 3; i++)
			if (band->drop[i] < col)
				to--;
	}

	*x += (to - col) * 8;
}

/* Takes StatScreen_InitDisplay's place in gProcScr_StatScreen (StatStyle_Installer.event) */
void StatStyle_InitDisplay(struct Proc *proc)
{
	StatScreen_InitDisplay(proc);

	if (StatStyle_Current() == STAT_STYLE_CLASSIC)
		return;

	/* vanilla's display init started the mural, which would draw over the backdrop, and drew the chrome */
	EndMuralBackground();
	BG_Fill(gBG1TilemapBuffer, 0);
	BG_EnableSyncByMask(BG1_SYNC_BIT);
}
