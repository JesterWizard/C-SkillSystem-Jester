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

/*
 * A halfbody's 256x64 sheet takes the backdrop's usual place and is shown on BG1 (the panel chrome's, free
 * here); its backdrop, stored as tiles and a map, goes after it. BG1's and BG3's tiles start at 0x8000.
 */
#define HALF_ART_VRAM 0xB000
#define HALF_ART_CHR ((HALF_ART_VRAM - 0x8000) / CHR_SIZE)
#define HALF_ART_PAL 0xF
#define HALF_BG_VRAM 0xD000
#define HALF_BG_CHR ((HALF_BG_VRAM - 0x8000) / CHR_SIZE)

/* How a style places the page and the panel */
enum stat_layout {
	LAYOUT_PLAIN,  /* where vanilla puts them: panel left, page right */
	LAYOUT_MIRROR, /* page left, panel right */
	LAYOUT_CENTRE, /* portrait in the middle, page on both sides, name in a bar below */
};

/*
 * The panel's rows 18-19 from column KEEP_X, which the pages' copy blanks: kept in gUiTmScratchB and put back
 * every frame.
 */
#define KEEP_X 12
#define KEEP_Y 18
#define KEEP_W 18

/* LAYOUT_CENTRE: the page's part left of the portrait waits in these columns of gUiTmScratchA and C */
#define SIDE_X 18
#define SIDE_W 12
#define SIDE_H 16

extern const u8 Img_StatStyleGlass[], Img_StatStyleGlassHalf[];
extern const u8 Img_StatStyleSlash[], Img_StatStyleSlashHalf[];
extern const u8 Img_StatStyleStone[], Img_StatStyleStoneHalf[];
extern const u8 Img_StatStyleMirror[], Img_StatStyleMirrorHalf[];
extern const u8 Img_StatStyleMural[], Img_StatStyleMuralHalf[];
extern const u8 Img_StatStyleArch[];
extern const u8 Img_StatStyleArchSide[], Img_StatStyleArchSideHalf[];

struct Backdrop {
	const u8 *img;
	const u16 *map; /* halfbody only */
	const u16 (*pal)[16];
};

#define ORDINARY(name) { Img_StatStyle##name, NULL, sStatStylePal_##name }
#define HALFBODY(name) { Img_StatStyle##name##Half, sStatStyleMap_##name##Half, sStatStylePal_##name##Half }
#define BACKDROPS(name) { ORDINARY(name), HALFBODY(name) }

struct StyleDef {
	u16 name, desc;
	u8 layout;
	u8 faction_pals; /* the palettes are one per faction */
	struct Backdrop bg[2]; /* ordinary, halfbody */
};

static const struct StyleDef sStyles[STAT_STYLE_COUNT] = {
	[STAT_STYLE_CLASSIC] = { MSG_STAT_STYLE_CLASSIC, MSG_STAT_STYLE_DESC_CLASSIC },
	[STAT_STYLE_GLASS] = {
		MSG_STAT_STYLE_GLASS, MSG_STAT_STYLE_DESC_GLASS, LAYOUT_PLAIN, false, BACKDROPS(Glass) },
	[STAT_STYLE_SLASH] = {
		MSG_STAT_STYLE_SLASH, MSG_STAT_STYLE_DESC_SLASH, LAYOUT_PLAIN, true, BACKDROPS(Slash) },
	[STAT_STYLE_STONE] = {
		MSG_STAT_STYLE_STONE, MSG_STAT_STYLE_DESC_STONE, LAYOUT_PLAIN, false, BACKDROPS(Stone) },
	[STAT_STYLE_MIRROR] = {
		MSG_STAT_STYLE_MIRROR, MSG_STAT_STYLE_DESC_MIRROR, LAYOUT_MIRROR, false, BACKDROPS(Mirror) },
	[STAT_STYLE_ARCH] = {
		MSG_STAT_STYLE_ARCH, MSG_STAT_STYLE_DESC_ARCH, LAYOUT_CENTRE, true,
		{ ORDINARY(Arch), HALFBODY(ArchSide) } },
	[STAT_STYLE_MURAL] = {
		MSG_STAT_STYLE_MURAL, MSG_STAT_STYLE_DESC_MURAL, LAYOUT_MIRROR, false, BACKDROPS(Mural) },
};

/* LAYOUT_CENTRE's backdrop for pages too wide to split, with the portrait at the left */
static const struct Backdrop sArchSide = ORDINARY(ArchSide);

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
	return GetStringFromIndex(sStyles[style].name);
}

const char *StatStyle_Desc(int style)
{
	return GetStringFromIndex(sStyles[style].desc);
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

static int Layout(void)
{
	int layout = sStyles[StatStyle_Current()].layout;

	/* a halfbody is too wide to stand between a page's two parts */
	if (layout == LAYOUT_CENTRE && StatStyle_IsHalfBody())
		return LAYOUT_PLAIN;

	return layout;
}

bool StatStyle_IsCentred(void)
{
	return Layout() == LAYOUT_CENTRE;
}

/* The art, or the name bar, is where the map sprite's platform and the prestige stars go */
bool StatStyle_HidesPlatform(void)
{
	return StatStyle_IsHalfBody() || Layout() == LAYOUT_CENTRE;
}

bool StatStyle_MovesPages(void)
{
	return Layout() != LAYOUT_PLAIN || StatStyle_IsHalfBody();
}

/* Pages LAYOUT_CENTRE splits around the portrait; the others stay whole, on the right */
static bool SplitsPage(int page)
{
	return page <= PAGE_GAIDEN_MAGIC;
}

/* BG0 and BG2's scroll: LAYOUT_MIRROR takes the page from tile 12 to the left edge */
static int PageScroll(void)
{
	if (Layout() != LAYOUT_MIRROR)
		return 0;

	/* 2 px short of a halfbody page's 15 tiles, so that its text clears the screen's edge */
	return StatStyle_IsHalfBody() ? 118 : 96;
}

int StatStyle_PageShiftX(void)
{
	return -PageScroll();
}

int StatStyle_PanelShiftX(void)
{
	if (Layout() != LAYOUT_MIRROR)
		return 0;

	return StatStyle_IsHalfBody() ? 122 : 144;
}

/* The page's name, returned, and the two arrows and page number around it */
int StatStyle_TitleShiftX(int *left, int *right, int *num)
{
	int title = 0;

	*left = *right = *num = 0;

	if (Layout() == LAYOUT_MIRROR) {
		title = *left = *right = *num = -PageScroll();

		/* 15 tiles are narrower than the title bar: bring the arrows in */
		if (StatStyle_IsHalfBody()) {
			title = -108;
			*left = -98;
			*right = -112;
			*num = -112;
		}
	} else if (Layout() == LAYOUT_CENTRE && SplitsPage(TranslateStatPageId(gStatScreen.page))) {
		title = *left = *right = -35;
	}

	return title;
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
	gLCDControlBuffer.wincnt.win0_enableBg0 = 1;
	gLCDControlBuffer.wincnt.win0_enableBg1 = 1;
	gLCDControlBuffer.wincnt.win0_enableBg2 = 1;
}

/* Where BG1 shows its art: LAYOUT_CENTRE moves it between the middle and the left with the page */
static void PlaceArt(int page)
{
	bool half = StatStyle_IsHalfBody();

	if (Layout() == LAYOUT_CENTRE) {
		bool side = !SplitsPage(page);

		if (half)
			BG_SetPosition(BG_1, side ? 4 : -56, 0);
		else
			/* the face box, drawn at tile (1,1), goes down onto the ledge */
			BG_SetPosition(BG_1, side ? 0 : -72, -59);
	} else if (half) {
		/* 128 wide in a 120 wide column, at the left or the right */
		BG_SetPosition(BG_1, Layout() == LAYOUT_MIRROR ? -116 : 4, 0);
	} else {
		BG_SetPosition(BG_1, 0, 0);
	}
}

static void DrawHalfBody(const struct FaceData *info)
{
	int i, x, y;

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
}

static int FactionIndex(struct Unit *unit)
{
	switch (UNIT_FACTION(unit)) {
	case FACTION_BLUE:
		return 0;
	case FACTION_RED:
		return 1;
	case FACTION_GREEN:
		return 2;
	default:
		return 3;
	}
}

static void DrawBackdrop(int page)
{
	const struct StyleDef *style = &sStyles[StatStyle_Current()];
	bool half = StatStyle_IsHalfBody();
	const struct Backdrop *bg = &style->bg[half];
	int x, y;

	if (Layout() == LAYOUT_CENTRE && !SplitsPage(page))
		bg = &sArchSide;

	Decompress(bg->img, (void *)(VRAM + (half ? HALF_BG_VRAM : STAT_STYLE_BG_VRAM)));

	for (y = 0; y < 20; y++)
		for (x = 0; x < 30; x++)
			gBG3TilemapBuffer[TILEMAP_INDEX(x, y)] =
				TILEREF(bg->map ? HALF_BG_CHR + bg->map[y * 30 + x] : STAT_STYLE_BG_CHR + y * 30 + x,
					STAT_STYLE_BG_PAL);

	ApplyPalette(bg->pal[style->faction_pals ? FactionIndex(gStatScreen.unit) : 0], STAT_STYLE_BG_PAL);
	BG_SetPosition(BG_3, 0, 0);
	BG_EnableSyncByMask(BG3_SYNC_BIT);
}

/* The backdrop and the art, for the unit on screen (start of DisplayLeftPanel) */
void StatStyle_DrawUnit(void)
{
	bool half;
	int page = TranslateStatPageId(gStatScreen.page);

	if (StatStyle_Current() == STAT_STYLE_CLASSIC)
		return;

	half = StatStyle_IsHalfBody();
	DrawBackdrop(page);
	BG_Fill(gBG1TilemapBuffer, 0);

	if (half || Layout() == LAYOUT_CENTRE) {
		SetBackgroundTileDataOffset(BG_1, 0x8000);

		if (half)
			DrawHalfBody(UnitFace(gStatScreen.unit));
		else
			/* the face box moves to BG1, which can be scrolled on its own */
			TileMap_CopyRect(gBG2TilemapBuffer, gBG1TilemapBuffer, 12, 11);

		TileMap_FillRect(gBG2TilemapBuffer, 12, 11, 0);
		BG_EnableSyncByMask(BG2_SYNC_BIT);

		/* the art takes the map sprite's place */
		if (gStatScreen.mu)
			HideMu(gStatScreen.mu);

		ShowArt();
	} else {
		SetBackgroundTileDataOffset(BG_1, 0);
	}

	PlaceArt(page);
	BG_EnableSyncByMask(BG1_SYNC_BIT);
}

/*
 * LAYOUT_MIRROR: the panel's columns move two to the left in the 32 wide map (0 and 1 to 30 and 31), so that
 * with the scroll they show at the right and stay clear of the page's columns, 12 to 29.
 */
static void RotatePanel(bool back)
{
	u16 *maps[2] = { gBG0TilemapBuffer, gBG2TilemapBuffer };
	int width = StatStyle_IsHalfBody() ? 15 : 12;
	int i, x, y;

	for (i = 0; i < 2; i++) {
		for (y = 0; y < 20; y++) {
			u16 *row = maps[i] + TILEMAP_INDEX(0, y);
			u16 tmp[15];

			for (x = 0; x < width; x++) {
				int from = back ? (x + 30) & 31 : x;

				tmp[x] = row[from];
				row[from] = 0;
			}

			for (x = 0; x < width; x++)
				row[back ? x : (x + 30) & 31] = tmp[x];
		}
	}
}

static bool OnSplitPage(void)
{
	return Layout() == LAYOUT_CENTRE && SplitsPage(TranslateStatPageId(gStatScreen.page));
}

/* The panel's cells on rows 18-19 that the pages' copy covers: the whole bar, or a halfbody's LV and HP */
static int KeepWidth(void)
{
	if (Layout() == LAYOUT_CENTRE)
		return KEEP_W;

	return StatStyle_IsHalfBody() ? 3 : 0;
}

/*
 * LAYOUT_MIRROR beside a halfbody: the panel's first column sits in the map's column 30, which vanilla's page
 * slide clears too (its fill takes one column more than the page's 18)
 */
static void CopyFirstColumn(u16 *from, u16 *to)
{
	if (Layout() == LAYOUT_MIRROR && StatStyle_IsHalfBody())
		TileMap_CopyRect(from + TILEMAP_INDEX(30, 16), to + TILEMAP_INDEX(30, 16), 1, 4);
}

static void SavePanel(void)
{
	CopyFirstColumn(gBG0TilemapBuffer, gUiTmScratchB);

	if (KeepWidth() == 0)
		return;

	TileMap_CopyRect(gBG0TilemapBuffer + TILEMAP_INDEX(KEEP_X, KEEP_Y),
			 gUiTmScratchB + TILEMAP_INDEX(KEEP_X, KEEP_Y), KeepWidth(), 2);
}

static void RestorePanel(void)
{
	CopyFirstColumn(gUiTmScratchB, gBG0TilemapBuffer);

	if (KeepWidth() == 0)
		return;

	TileMap_CopyRect(gUiTmScratchB + TILEMAP_INDEX(KEEP_X, KEEP_Y),
			 gBG0TilemapBuffer + TILEMAP_INDEX(KEEP_X, KEEP_Y), KeepWidth(), 2);
}

/*
 * LAYOUT_MIRROR: the map sprite goes with the panel. Vanilla's unit switch keeps moving it to its usual place,
 * so it is hidden for the switch.
 */
static void PlaceMapSprite(void)
{
	if (Layout() != LAYOUT_MIRROR || !gStatScreen.mu || StatStyle_IsHalfBody())
		return;

	if (gStatScreen.inTransition) {
		HideMu(gStatScreen.mu);
	} else {
		ShowMu(gStatScreen.mu);
		SetMuScreenPosition(gStatScreen.mu, 80 + StatStyle_PanelShiftX(), 138 + gStatScreen.yDispOff);
	}
}

/* Once the panel is drawn (end of DisplayLeftPanel) */
void StatStyle_FinishPanel(void)
{
	if (!StatStyle_MovesPages())
		return;

	if (Layout() == LAYOUT_MIRROR)
		RotatePanel(false);

	SavePanel();
	PlaceMapSprite();

	/* a page too wide to split has the bar's place */
	if (Layout() == LAYOUT_CENTRE && !OnSplitPage())
		TileMap_CopyRect(gUiTmScratchA + TILEMAP_INDEX(0, 16),
				 gBG0TilemapBuffer + TILEMAP_INDEX(KEEP_X, KEEP_Y), KEEP_W, 2);
}

/* Before drawing over a finished panel again */
void StatStyle_UnfinishPanel(void)
{
	if (!StatStyle_MovesPages())
		return;

	RestorePanel();

	if (Layout() == LAYOUT_MIRROR)
		RotatePanel(true);
}

/* Every frame (PageNumCtrl_DisplayMuPlatform): what vanilla's page copies and slides undo */
void StatStyle_HoldPanel(void)
{
	if (!StatStyle_MovesPages())
		return;

	if (Layout() != LAYOUT_CENTRE || OnSplitPage())
		RestorePanel();

	if (OnSplitPage()) {
		TileMap_CopyRect(gUiTmScratchA + TILEMAP_INDEX(SIDE_X, 0),
				 gBG0TilemapBuffer + TILEMAP_INDEX(0, 2), SIDE_W, SIDE_H);
		TileMap_CopyRect(gUiTmScratchC + TILEMAP_INDEX(SIDE_X, 0),
				 gBG2TilemapBuffer + TILEMAP_INDEX(0, 2), SIDE_W, SIDE_H);
		BG_EnableSyncByMask(BG2_SYNC_BIT);
	}

	BG_EnableSyncByMask(BG0_SYNC_BIT);

	PlaceMapSprite();

	if (!gStatScreen.inTransition)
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
	default:
		return sNarrowRight;
	}
}

/*
 * LAYOUT_CENTRE: a page is cut into blocks, placed by screen tile (the page's own tiles start at column 12,
 * row 2). Columns 10-19 are the portrait's. Later blocks overwrite only with what they hold.
 */
struct Block {
	u8 x, y, w, h; /* in the page */
	u8 to_x, to_y; /* screen column, row in the page */
};

static const struct Block sSplitUnit[] = {
	{ 0, 0, 9, 15, 0, 0 }, { 9, 0, 9, 14, 21, 0 },
	/* wins, losses, battles */
	{ 3, 15, 3, 2, 21, 13 }, { 7, 15, 3, 2, 24, 13 }, { 11, 15, 3, 2, 27, 13 },
};
static const struct Block sSplitItem[] = {
	{ 1, 0, 10, 11, 0, 0 }, { 12, 0, 1, 11, 8, 0 }, /* the uses left */
	/* the equipment box's two halves, one over the other */
	{ 9, 11, 8, 6, 21, 0 }, { 1, 13, 8, 4, 21, 7 },
};
static const struct Block sSplitSkill[] = {
	{ 1, 1, 5, 8, 0, 1 }, { 1, 9, 5, 8, 5, 1 }, { 8, 0, 10, 9, 20, 0 }, { 8, 11, 9, 6, 21, 9 },
};
static const struct Block sSplitSupport[] = { { 0, 0, 10, 16, 0, 0 } };
static const struct Block sSplitMagic[] = { { 0, 0, 9, 16, 0, 0 }, { 9, 0, 9, 16, 21, 0 } };

static const struct Block *PageBlocks(int page, int *count)
{
#define BLOCKS(table) (*count = ARRAY_COUNT(table), table)
	switch (page) {
	case 0:
		return BLOCKS(sSplitUnit);
	case 1:
		return BLOCKS(sSplitItem);
	case 2:
		return BLOCKS(sSplitSkill);
	case 3:
		return BLOCKS(sSplitSupport);
	default:
		return BLOCKS(sSplitMagic);
	}
#undef BLOCKS
}

/* The buffer column of a screen column: from 12 on the page's own copy shows it, left of that SIDE_X's */
static int BlockColumn(int screen)
{
	return screen >= 12 ? screen - 12 : SIDE_X + screen;
}

static void SplitPage(u16 *map, int page)
{
	int count, i, x, y;
	const struct Block *blocks = PageBlocks(page, &count);

	/* gUiTmScratchB holds the page as drawn while the blocks move (its rows 18-19 are the panel's) */
	TileMap_CopyRect(map, gUiTmScratchB, 18, 18);
	TileMap_FillRect(map, 32, 18, 0);

	for (i = 0; i < count; i++) {
		const struct Block *block = &blocks[i];

		for (y = 0; y < block->h; y++) {
			for (x = 0; x < block->w && block->x + x < 18; x++) {
				u16 tile = gUiTmScratchB[TILEMAP_INDEX(block->x + x, block->y + y)];

				if (tile && block->y + y < 18)
					map[TILEMAP_INDEX(BlockColumn(block->to_x + x), block->to_y + y)] = tile;
			}
		}
	}
}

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
static int GrowthColumn(int x, int y)
{
	if (y >= 16)
		return x <= 7 ? x + 2 : x;
	if (y < 2 || y >= 14)
		return x + 1;
	return x < 7 ? x + 3 : x;
}

static void NarrowGrowthRow(u16 *text, u16 *chart, int y)
{
	u16 out[18] = { 0 };
	int x;

	for (x = 17; x >= 0; x--)
		if (GrowthColumn(x, y) < 18 && text[x])
			out[GrowthColumn(x, y)] = text[x];

	for (x = 0; x < 18; x++)
		text[x] = out[x];

	/* the legend's swatches are in the chart's layer, and move with their text */
	if (y >= 16) {
		for (x = 7; x >= 0; x--) {
			if (chart[x]) {
				chart[x + 2] = chart[x];
				chart[x] = 0;
			}
		}
		return;
	}

	for (x = 17; x > 0; x--)
		chart[x] = chart[x - 1];
	chart[0] = 0;
}

static void NarrowPage(int page)
{
	const struct NarrowBand *band = PageBands(page);
	int y;

	for (y = 0; y < 18; y++) {
		if (page == PAGE_GROWTH_RADAR) {
			NarrowGrowthRow(&gUiTmScratchA[TILEMAP_INDEX(0, y)], &gUiTmScratchC[TILEMAP_INDEX(0, y)], y);
			continue;
		}

		while (y >= band->end)
			band++;

		NarrowRow(&gUiTmScratchA[TILEMAP_INDEX(0, y)], band->drop);
		NarrowRow(&gUiTmScratchC[TILEMAP_INDEX(0, y)], band->drop);
	}
}

/* Called by DisplayPage once a page is in gUiTmScratchA (text) and gUiTmScratchC (bars) */
void StatStyle_LayoutPage(int page)
{
	if (Layout() == LAYOUT_CENTRE) {
		/* the bar's row, under a page too wide to split */
		DrawBackdrop(page);
		PlaceArt(page);

		if (SplitsPage(page)) {
			SplitPage(gUiTmScratchA, page);
			SplitPage(gUiTmScratchC, page);
		} else {
			/* the page stays: clear what a split one left beside it */
			/* this fills one row more than it is told to: stop short of the name's */
			TileMap_FillRect(gBG0TilemapBuffer + TILEMAP_INDEX(0, 2), SIDE_W, SIDE_H - 1, 0);
			TileMap_FillRect(gBG2TilemapBuffer + TILEMAP_INDEX(0, 2), SIDE_W, SIDE_H - 1, 0);
		}
		return;
	}

	if (StatStyle_IsHalfBody())
		NarrowPage(page);
}

/* Moves a point on the usual stat screen, such as a help box's cursor, to where its subject went */
void StatStyle_MovePoint(int *x, int *y)
{
	bool half = StatStyle_IsHalfBody();
	int page, col, row, i, to;

	if (!Proc_Find(gProcScr_StatScreen) || !StatStyle_MovesPages())
		return;

	page = TranslateStatPageId(gStatScreen.page);

	/* the panel: name, class, LV and HP, which move together or into rows under the art */
	if (*x < 96) {
		int name = *y < 96, class = !name && *y < 112, lv = !name && !class && *y < 128;

		if (*y < 72)
			return;

		if (Layout() == LAYOUT_CENTRE) {
			*x = name ? 4 : class ? 40 : lv ? 112 : 168;
			*y = 144;
			return;
		}

		if (half) {
			*x = name ? 4 : class ? 56 : lv ? 4 : 64;
			*y = name || class ? 128 : 144;
		}

		*x += StatStyle_PanelShiftX();
		return;
	}

	col = (*x - 96) / 8;
	row = (*y - 16) / 8;

	if (row < 0 || row >= 18 || col >= 18) {
		*x += StatStyle_PageShiftX();
		return;
	}

	if (Layout() == LAYOUT_CENTRE) {
		int count;
		const struct Block *block;

		if (!SplitsPage(page))
			return;

		block = PageBlocks(page, &count);
		for (i = 0; i < count; i++, block++) {
			if (col >= block->x && col < block->x + block->w &&
			    row >= block->y && row < block->y + block->h) {
				*x = (block->to_x + col - block->x) * 8 + (*x & 7);
				*y += (block->to_y - block->y) * 8;
				return;
			}
		}
		return;
	}

	if (half) {
		if (page == PAGE_GROWTH_RADAR) {
			to = GrowthColumn(col, row);
		} else {
			const struct NarrowBand *band = PageBands(page);

			while (row >= band->end)
				band++;

			to = 3 + col;
			for (i = 0; i < 3; i++)
				if (band->drop[i] < col)
					to--;
		}

		*x += (to - col) * 8;
	}

	*x += StatStyle_PageShiftX();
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
