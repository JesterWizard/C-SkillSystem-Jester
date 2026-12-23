#include "common-chax.h"
#include "kernel-lib.h"
#include "stat-style.h"
#include "statscreen.h"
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
	/*
	 * The styles are drawn for ordinary portraits only so far. Halfbodies are all or nothing
	 * (half_body_portraits), and their faces take the room the backdrop would need.
	 */
	if (gpKernelDesignerConfig->half_body_portraits)
		return STAT_STYLE_CLASSIC;

	return StatStyle_Get();
}

void StatStyle_ApplyPalette(struct Unit *unit)
{
	const u16 *pal;

	switch (StatStyle_Current()) {
	case STAT_STYLE_GLASS:
		pal = sStatStylePal_Glass[0];
		break;

	case STAT_STYLE_SLASH:
		switch (UNIT_FACTION(unit)) {
		case FACTION_BLUE:
			pal = sStatStylePal_Slash[0];
			break;
		case FACTION_RED:
			pal = sStatStylePal_Slash[1];
			break;
		case FACTION_GREEN:
			pal = sStatStylePal_Slash[2];
			break;
		default:
			pal = sStatStylePal_Slash[3];
			break;
		}
		break;

	default:
		return;
	}

	ApplyPalette(pal, STAT_STYLE_BG_PAL);
}

void StatStyle_LoadBackdrop(void)
{
	int x, y;
	const u8 *img = StatStyle_Current() == STAT_STYLE_GLASS ? Img_StatStyleGlass : Img_StatStyleSlash;

	/* vanilla's display init started the mural, which would draw over the backdrop */
	EndMuralBackground();
	BG_Fill(gBG1TilemapBuffer, 0);
	BG_EnableSyncByMask(BG1_SYNC_BIT);

	Decompress(img, (void *)(VRAM + STAT_STYLE_BG_VRAM));

	for (y = 0; y < 20; y++)
		for (x = 0; x < 30; x++)
			gBG3TilemapBuffer[TILEMAP_INDEX(x, y)] =
				TILEREF(STAT_STYLE_BG_CHR + y * 30 + x, STAT_STYLE_BG_PAL);

	StatStyle_ApplyPalette(gStatScreen.unit);
	BG_SetPosition(BG_3, 0, 0);
	BG_EnableSyncByMask(BG3_SYNC_BIT);
}

/* Takes StatScreen_InitDisplay's place in gProcScr_StatScreen (StatStyle_Installer.event) */
void StatStyle_InitDisplay(struct Proc *proc)
{
	StatScreen_InitDisplay(proc);

	if (StatStyle_Current() != STAT_STYLE_CLASSIC)
		StatStyle_LoadBackdrop();
}
