/*
 * A credits roll in the style of FE8's end credits: the reel's italic names,
 * small grey headings and flourished title scroll over backgrounds, CGs and
 * 256-colour pictures. It can also replace the end credits (see the installer).
 *
 * The text is sprites, so a picture can use all 256 background colours.
 * The roll itself is data: see Installer.event.
 *
 * Built into the C Skill System too (Kernel/Wizardry/VeslyCredits), so this
 * only uses vanilla functions.
 */
#include "global.h"
#include "bm.h"
#include "bmio.h"
#include "bmlib.h"
#include "ctc.h"
#include "hardware.h"
#include "proc.h"
#include "variables.h"

#include "StaffFont.h"

/* Commands in the roll data, each a byte followed by its argument */
enum {
	STAFF_END,
	STAFF_TITLE,      /* string */
	STAFF_HEADING,    /* string */
	STAFF_NAME,       /* string */
	STAFF_CENTER,     /* string */
	STAFF_SPACE,      /* byte: pixels */
	STAFF_BLACK,
	STAFF_BG,         /* byte: conversation background */
	STAFF_CG,         /* byte: CG */
	STAFF_PICTURE,    /* byte: index into StaffPictures */
	STAFF_HOLD,
};

extern const u8 StaffCreditsData[];
/* each a PNG file as png2picture.py writes it */
extern const u8 *const StaffPictures[];
extern const int StaffScrollSpeed;    /* pixels per frame, 1/256ths */
extern const int StaffFastSpeed;      /* the same, with A or B held */
extern const int StaffBrightness;     /* of the pictures, 0x100 is full */
extern const int StaffSkipWithStart;

struct StaffCg {
	const u8 *const *img; /* ten strips */
	const void *tsa;
	const u16 *pal;
};

/* Read from vanilla's literal pools, so repointed tables are followed */
#define STAFF_CG_TABLE (*(const struct StaffCg *const *)0x080B65F0)
#define STAFF_BG_TABLE (*(const struct gfx_set *const *)0x0800E894)

/*
 * Each line of text gets 16 pixel rows: 2 rows of 32 tiles of OBJ VRAM. 14
 * lines fill the 32 KB, and at most 12 are on screen. The title takes two.
 */
#define LINE_HEIGHT 16
#define LINE_COUNT  14
#define LINE_TILES  64
#define LINE_BYTES  (LINE_TILES * 0x20)
#define TEXT_PAL    4

#define NAME_X      88
#define HEADING_X   24
#define SPACE_WIDTH 4
#define FADE_STEP   8
#define HOLD_FRAMES 360

enum {
	FADE_NONE,
	FADE_OUT,
	FADE_LOAD,
	FADE_IN,
};

struct StaffLine {
	s16 y;     /* place on the reel */
	s8 used;
};

struct StaffCreditsProc {
	PROC_HEADER;

	/* 2C */ const u8 *script;
	/* 30 */ int scroll;     /* 1/256ths of a pixel */
	/* 34 */ int nextY;      /* where the next line goes on the reel */
	/* 38 */ int stopY;      /* scroll position to stop at, or -1 */
	/* 3C */ struct StaffLine lines[LINE_COUNT];
	/* 74 */ s16 level;      /* picture brightness now */
	/* 76 */ u16 timer;
	/* 78 */ u8 fade;
	/* 79 */ u8 pictureType; /* the picture to load */
	/* 7A */ u8 pictureId;
	/* 7B */ u8 ended;
};

static const u16 sStaffPalette[16] = {
	0,
	RGB(30, 30, 30), RGB(25, 25, 25), RGB(22, 22, 22),
	RGB(17, 17, 17), RGB(13, 13, 13), RGB(8, 8, 8),
};

/* Pixels go to a buffer laid out like 2D-mapped OBJ VRAM: 32 tiles a row */
static void PutPixel(u32 *buf, int x, int y, u32 color)
{
	u32 *row = buf + ((y >> 3) * 32 + (x >> 3)) * 8 + (y & 7);

	*row = (*row & ~(0xF << ((x & 7) * 4))) | (color << ((x & 7) * 4));
}

static const struct StaffGlyph *FindGlyph(const char *chars, const struct StaffGlyph *font, char c)
{
	int i;

	for (i = 0; chars[i]; i++)
		if (chars[i] == c)
			return &font[i];

	return NULL;
}

static int TextWidth(const char *str, const char *chars, const struct StaffGlyph *font)
{
	int width = 0;

	for (; *str; str++) {
		const struct StaffGlyph *glyph = FindGlyph(chars, font, *str);

		width += glyph ? glyph->advance : SPACE_WIDTH;
	}

	return width;
}

static void DrawText(u32 *buf, int x, int y, const char *str, const char *chars, const struct StaffGlyph *font)
{
	for (; *str; str++) {
		const struct StaffGlyph *glyph = FindGlyph(chars, font, *str);
		int row, col;

		if (!glyph) {
			x += SPACE_WIDTH;
			continue;
		}

		if (x + glyph->advance > 240)
			return;

		for (row = 0; row < 16; row++) {
			for (col = 0; col < 24; col++) {
				u32 color = (glyph->rows[row][col >> 3] >> ((col & 7) * 4)) & 0xF;
				int px = x + col - 4;

				if (color && px >= 0 && px < 240)
					PutPixel(buf, px, y + row, color);
			}
		}

		x += glyph->advance;
	}
}

#define DrawName(buf, x, y, str) DrawText(buf, x, y, str, StaffNameFontChars, StaffNameFont)

static int FreeLine(struct StaffCreditsProc *proc)
{
	int i;

	for (i = 0; i < LINE_COUNT; i++)
		if (!proc->lines[i].used)
			return i;

	return -1;
}

static void ShowLine(struct StaffCreditsProc *proc, int line, int y, const u32 *buf)
{
	proc->lines[line].used = TRUE;
	proc->lines[line].y = y;
	CpuFastCopy(buf, (u8 *)OBJ_VRAM0 + line * LINE_BYTES, LINE_BYTES);
}

/* Draw one line of text at the end of the reel. FALSE: no free line yet. */
static bool AddText(struct StaffCreditsProc *proc, int type, const char *str)
{
	u32 *buf = (u32 *)gGenericBuffer;
	int line = FreeLine(proc);
	int x, width;

	if (line < 0)
		return FALSE;

	CpuFastFill(0, buf, LINE_BYTES);

	if (type == STAFF_HEADING) {
		DrawText(buf, HEADING_X, 0, str, StaffHeadingFontChars, StaffHeadingFont);
	} else {
		x = NAME_X;
		width = TextWidth(str, StaffNameFontChars, StaffNameFont);
		if (type == STAFF_CENTER)
			x = (240 - width) / 2;
		else if (x + width > 236)
			x = 236 - width; /* a long line starts further left */
		DrawName(buf, x < 0 ? 0 : x, 0, str);
	}

	ShowLine(proc, line, proc->nextY, buf);
	proc->nextY += LINE_HEIGHT;
	return TRUE;
}

/* The flourish with the title in it: 32 rows, so two lines */
static bool AddTitle(struct StaffCreditsProc *proc, const char *str)
{
	u32 *buf = (u32 *)gGenericBuffer;
	int first, second, row;
	int x = (240 - TextWidth(str, StaffNameFontChars, StaffNameFont)) / 2;

	first = FreeLine(proc);
	if (first < 0)
		return FALSE;
	proc->lines[first].used = TRUE;
	second = FreeLine(proc);
	proc->lines[first].used = FALSE;
	if (second < 0)
		return FALSE;

	CpuFastFill(0, buf, 2 * LINE_BYTES);
	for (row = 0; row < 4; row++)
		CpuFastCopy(StaffTitleArt + row * 30 * 8, buf + row * 32 * 8, 30 * 0x20);
	DrawName(buf, x < 0 ? 0 : x, 7, str);

	ShowLine(proc, first, proc->nextY, buf);
	ShowLine(proc, second, proc->nextY + LINE_HEIGHT, buf + LINE_BYTES / 4);
	proc->nextY += 2 * LINE_HEIGHT;
	return TRUE;
}

/* Read the roll as far as the bottom of the screen */
static void ReadScript(struct StaffCreditsProc *proc)
{
	int pos = proc->scroll >> 8;

	while (!proc->ended && proc->nextY - pos <= DISPLAY_HEIGHT) {
		const u8 *p = proc->script;
		int type = *p++;

		switch (type) {
		case STAFF_TITLE:
		case STAFF_HEADING:
		case STAFF_NAME:
		case STAFF_CENTER:
			if (type == STAFF_TITLE ? !AddTitle(proc, (const char *)p)
			    : !AddText(proc, type, (const char *)p))
				return;
			while (*p++)
				;
			break;

		case STAFF_SPACE:
			proc->nextY += *p++;
			break;

		case STAFF_BLACK:
		case STAFF_BG:
		case STAFF_CG:
		case STAFF_PICTURE:
			if (proc->fade != FADE_NONE)
				return;
			proc->pictureType = type;
			proc->pictureId = type == STAFF_BLACK ? 0 : *p++;
			proc->fade = FADE_OUT;
			break;

		case STAFF_HOLD:
			/* stop with the line above in the middle */
			proc->stopY = proc->nextY - LINE_HEIGHT - (DISPLAY_HEIGHT - LINE_HEIGHT) / 2;
			if (proc->stopY < 0)
				proc->stopY = 0;
			proc->ended = TRUE;
			return;

		default:
		case STAFF_END:
			/* stop when the last line has left the screen */
			proc->stopY = proc->nextY;
			proc->ended = TRUE;
			return;
		}

		proc->script = p;
	}
}

/*
 * The pictures are PNG files, read in place: 240x160, 256 colours, one row after another and not compressed. That makes
 * the palette and the pixels sit at fixed offsets. A PNG saved any other way shows as black.
 */
#define PNG_PALETTE 41
#define PNG_PIXELS  829 /* the first row's, after its filter byte */
#define PNG_ROW     241

static int PictureIsReadable(const u8 *png)
{
	/* width 240, height 160, 8 bits, indexed, not interlaced */
	static const u8 header[] = { 0, 0, 0, 240, 0, 0, 0, 160, 8, 3, 0, 0, 0 };
	/* a single stored block of 160 * 241 = 0x96A0 bytes */
	static const u8 block[] = { 0x78, 0x01, 0x01, 0xA0, 0x96, 0x5F, 0x69 };
	unsigned i;

	for (i = 0; i < sizeof(header); i++)
		if (png[16 + i] != header[i])
			return FALSE;

	for (i = 0; i < sizeof(block); i++)
		if (png[PNG_PIXELS - 8 + i] != block[i])
			return FALSE;

	return TRUE;
}

/* Into 600 8bpp tiles at 0x4000, below the BG3 map. VRAM takes 16-bit writes only. */
static void LoadPngPicture(const u8 *png)
{
	u16 *colors = (u16 *)gGenericBuffer;
	u16 *vram = (u16 *)(VRAM + 0x4000);
	int i, tx, ty, x, y;

	for (i = 0; i < 256; i++) {
		const u8 *rgb = png + PNG_PALETTE + i * 3;

		colors[i] = (rgb[0] >> 3) | ((rgb[1] >> 3) << 5) | ((rgb[2] >> 3) << 10);
	}
	ApplyPalettes(colors, 0, 16);

	for (ty = 0; ty < 20; ty++)
		for (tx = 0; tx < 30; tx++)
			for (y = 0; y < 8; y++) {
				const u8 *row = png + PNG_PIXELS + (ty * 8 + y) * PNG_ROW + tx * 8;

				for (x = 0; x < 8; x += 2)
					*vram++ = row[x] | (row[x + 1] << 8);
			}

	for (ty = 0; ty < 20; ty++)
		for (tx = 0; tx < 30; tx++)
			gBG3TilemapBuffer[ty * 32 + tx] = ty * 30 + tx;
}

/* Show the picture on BG3, its palette still black */
static void LoadPicture(int type, int id)
{
	int i;

	BG_Fill(gBG3TilemapBuffer, 0);
	CpuFastFill(0, gPaletteBuffer, 0x200);
	gLCDControlBuffer.bg3cnt.colorMode = 0;
	SetBackgroundTileDataOffset(BG_3, 0x8000);

	switch (type) {
	case STAFF_BG: {
		const struct gfx_set *bg = STAFF_BG_TABLE + id;

		Decompress(bg->gfx, (void *)(VRAM + 0x8000));
		CallARM_FillTileRect(gBG3TilemapBuffer, bg->tsa, 0);
		ApplyPalettes(bg->pal, 0, 8);
		break;
	}

	case STAFF_CG: {
		const struct StaffCg *cg = STAFF_CG_TABLE + id;

		for (i = 0; i < 10; i++)
			Decompress(cg->img[i], (void *)(VRAM + 0x8000 + i * 0x800));
		CallARM_FillTileRect(gBG3TilemapBuffer, cg->tsa, 0);
		ApplyPalettes(cg->pal, 0, 8);
		break;
	}

	case STAFF_PICTURE:
		if (!PictureIsReadable(StaffPictures[id])) {
			CpuFastFill(0, (void *)(VRAM + 0x8000), 0x20);
			break;
		}
		gLCDControlBuffer.bg3cnt.colorMode = 1;
		SetBackgroundTileDataOffset(BG_3, 0x4000);
		LoadPngPicture(StaffPictures[id]);
		break;

	default: /* black */
		CpuFastFill(0, (void *)(VRAM + 0x8000), 0x20);
		break;
	}

	gPaletteBuffer[0] = 0;
	ArchiveCurrentPalettes();
	WriteFadedPaletteFromArchive(0, 0, 0, 0x0000FFFF);
	BG_EnableSyncByMask(BG3_SYNC_BIT);
}

static void StepPicture(struct StaffCreditsProc *proc)
{
	switch (proc->fade) {
	case FADE_OUT:
		proc->level -= FADE_STEP;
		if (proc->level <= 0) {
			proc->level = 0;
			proc->fade = FADE_LOAD;
		}
		break;

	case FADE_LOAD:
		LoadPicture(proc->pictureType, proc->pictureId);
		proc->fade = FADE_IN;
		return;

	case FADE_IN:
		proc->level += FADE_STEP;
		if (proc->level >= StaffBrightness) {
			proc->level = StaffBrightness;
			proc->fade = FADE_NONE;
		}
		break;

	default:
		return;
	}

	WriteFadedPaletteFromArchive(proc->level, proc->level, proc->level, 0x0000FFFF);
}

static void PutLines(struct StaffCreditsProc *proc)
{
	int pos = proc->scroll >> 8;
	int i, x;

	for (i = 0; i < LINE_COUNT; i++) {
		int y = proc->lines[i].y - pos;

		if (!proc->lines[i].used)
			continue;

		if (y <= -LINE_HEIGHT) {
			proc->lines[i].used = FALSE;
			continue;
		}

		if (y >= DISPLAY_HEIGHT)
			continue;

		for (x = 0; x < 8; x++)
			PutSprite(4, x * 32, y & 0xFF, gObject_32x16,
				  i * LINE_TILES + x * 4 + OAM2_PAL(TEXT_PAL));
	}
}

static void StaffCredits_Init(struct StaffCreditsProc *proc)
{
	int i;

	SetupBackgrounds(NULL);
	SetDefaultColorEffects();
	SetBackgroundMapDataOffset(BG_3, 0xF800);
	BG_SetPosition(BG_3, 0, 0);
	BG_Fill(gBG3TilemapBuffer, 0);
	CpuFastFill(0, (void *)(VRAM + 0x8000), 0x20);
	CpuFastFill(0, gPaletteBuffer, 0x200);
	gLCDControlBuffer.bg3cnt.colorMode = 0;
	SetBackgroundTileDataOffset(BG_3, 0x8000);
	ApplyPalette(sStaffPalette, 0x10 + TEXT_PAL);
	ArchiveCurrentPalettes();
	BG_EnableSyncByMask(BG3_SYNC_BIT);
	EnablePaletteSync();
	SetDispEnable(0, 0, 0, 1, 1);

	proc->script = StaffCreditsData;
	proc->scroll = 0;
	proc->nextY = DISPLAY_HEIGHT;
	proc->stopY = -1;
	for (i = 0; i < LINE_COUNT; i++)
		proc->lines[i].used = FALSE;
	proc->level = 0;
	proc->timer = 0;
	proc->fade = FADE_NONE;
	proc->ended = FALSE;
}

static void StaffCredits_Loop(struct StaffCreditsProc *proc)
{
	u16 keys = gKeyStatusPtr->heldKeys;
	int speed = (keys & (A_BUTTON | B_BUTTON)) ? StaffFastSpeed : StaffScrollSpeed;

	if (StaffSkipWithStart && (gKeyStatusPtr->newKeys & START_BUTTON)) {
		Proc_Break(proc);
		return;
	}

	ReadScript(proc);
	StepPicture(proc);
	PutLines(proc);

	if (proc->stopY >= 0 && (proc->scroll >> 8) >= proc->stopY) {
		/* arrived: wait a while, or for A */
		proc->timer++;
		if (proc->timer > HOLD_FRAMES || (gKeyStatusPtr->newKeys & A_BUTTON) ||
		    proc->script[0] != STAFF_HOLD)
			Proc_Break(proc);
		return;
	}

	proc->scroll += speed;
	if (proc->stopY >= 0 && (proc->scroll >> 8) > proc->stopY)
		proc->scroll = proc->stopY << 8;
}

/* The picture and the text together */
static void StaffCredits_FadeOut(struct StaffCreditsProc *proc)
{
	PutLines(proc);
	proc->level -= FADE_STEP;
	if (proc->level <= 0) {
		proc->level = 0;
		Proc_Break(proc);
	}
	WriteFadedPaletteFromArchive(proc->level, proc->level, proc->level, 0xFFFFFFFF);
}

static void StaffCredits_StartFadeOut(struct StaffCreditsProc *proc)
{
	proc->level = 0x100;
	ArchiveCurrentPalettes();
}

/* Leave a black screen with vanilla's background setup, like vanilla's end */
static void StaffCredits_OnEnd(void)
{
	SetDispEnable(0, 0, 0, 0, 0);
	BG_Fill(gBG3TilemapBuffer, 0);
	BG_EnableSyncByMask(BG3_SYNC_BIT);
	gLCDControlBuffer.bg3cnt.colorMode = 0;
	SetupBackgrounds(NULL);
}

static const struct ProcCmd sProcScr_StaffCredits[] = {
	PROC_CALL(BMapDispSuspend),
	PROC_YIELD,
	PROC_CALL(StaffCredits_Init),
	PROC_REPEAT(StaffCredits_Loop),
	PROC_CALL(StaffCredits_StartFadeOut),
	PROC_REPEAT(StaffCredits_FadeOut),
	PROC_CALL(StaffCredits_OnEnd),
	PROC_YIELD,
	PROC_CALL(BMapDispResume),
	PROC_END,
};

/* Takes vanilla's StartEndingCredits place; also fine as an ASMC */
void StartStaffCredits(ProcPtr parent)
{
	Proc_StartBlocking(sProcScr_StaffCredits, parent);
}
