#include "stat-style.h"
#include "common-chax.h"
#include "icon-rework.h"
#include "stat-screen.h"
#include "skill-system.h"
#include "bwl.h"
#include "jester_headers/custom-structs.h"
#include "jester_headers/custom-functions.h"

extern u16 const *const *const gpSprites_PageNameRework;
extern u16 const *const gpPageNameChrOffsetLutRe;
extern u16 const *const gpPageNamePaletteRe;

extern const u16 Pal_PresitgeStar[];
extern const u8 Gfx_PrestigeStar[];

STATIC_DECLAR void DisplayPrestigeStars(void)
{
    struct NewBwl *bwl = GetNewBwl(UNIT_CHAR_ID(gStatScreen.unit));
    int starCount;

    if (!bwl)
        return;

    if (bwl->prestigeAmt == 0)
        return;

    starCount = bwl->prestigeAmt;
    if (starCount > 3)
        starCount = 3;

    Decompress(Gfx_PrestigeStar, gGenericBuffer);
    Copy2dChr(gGenericBuffer, (void*)0x6016880, 2, 2);
    ApplyPalette(Pal_PresitgeStar, 1);

    for (int i = 0; i < starCount; i++) {
        PutSprite(4, 45 + StatStyle_PanelShiftX() + i * 16, 98, gObject_16x16, TILEREF(0x344, 0x0));
    }
}

LYN_REPLACE_CHECK(DisplayPageNameSprite);
void DisplayPageNameSprite(int pageid)
{
	int colorid;
	int realPageId = TranslateStatPageId(pageid);

	if (realPageId < 0)
		realPageId = 0;
	else if (realPageId > PAGE_GROWTH_RADAR)
		realPageId = PAGE_GROWTH_RADAR;

    /* Display the little arrows either side of the page name */
	int left, right, num;
	int shift = StatStyle_TitleShiftX(&left, &right, &num);

	PutSprite(4,
		111 + shift + gStatScreen.xDispOff, 1 + gStatScreen.yDispOff,
		sSprite_PageNameBack, TILEREF(0x293, 4) + 0xC00);

    /* Display stat screen title */
	PutSprite(4,
		114 + shift + gStatScreen.xDispOff, 0 + gStatScreen.yDispOff,
		gpSprites_PageNameRework[realPageId],
		TILEREF(0x240 + gpPageNameChrOffsetLutRe[realPageId], 3) + 0xC00);

	colorid = (GetGameClock()/4) % 16;

	CpuCopy16(
		gpPageNamePaletteRe + colorid,
		PAL_OBJ(3) + 0xE,
		sizeof(u16));

	EnablePaletteSync();
}

struct TextInitInfo const sSSMasterTextInitInfo_NEW[] =
{
    { gStatScreen.text + STATSCREEN_TEXT_CHARANAME,  7  }, // 0
    { gStatScreen.text + STATSCREEN_TEXT_CLASSNAME,  8  }, // 1
    { gStatScreen.text + STATSCREEN_TEXT_UNUSUED,    16 }, // 2
    { gStatScreen.text + STATSCREEN_TEXT_POWLABEL,   3  }, // 3
    { gStatScreen.text + STATSCREEN_TEXT_SKLLABEL,   3  }, // 4
    { gStatScreen.text + STATSCREEN_TEXT_SPDLABEL,   3  }, // 5
    { gStatScreen.text + STATSCREEN_TEXT_LCKLABEL,   3  }, // 6
    { gStatScreen.text + STATSCREEN_TEXT_DEFLABEL,   3  }, // 7
    { gStatScreen.text + STATSCREEN_TEXT_RESLABEL,   3  }, // 8
    { gStatScreen.text + STATSCREEN_TEXT_MOVLABEL,   3  }, // 9
    { gStatScreen.text + STATSCREEN_TEXT_CONLABEL,   3  }, // 10
    { gStatScreen.text + STATSCREEN_TEXT_AIDLABEL,   3  }, // 11
    { gStatScreen.text + STATSCREEN_TEXT_RESCUENAME, 9  }, // 12
    { gStatScreen.text + STATSCREEN_TEXT_AFFINLABEL, 7  }, // 13 
    { gStatScreen.text + STATSCREEN_TEXT_STATUS,     9  }, // 14
    { gStatScreen.text + STATSCREEN_TEXT_ITEM0,      8  }, // 15 
    { gStatScreen.text + STATSCREEN_TEXT_ITEM1,      8  }, // 16
    { gStatScreen.text + STATSCREEN_TEXT_ITEM2,      8  }, // 17
    { gStatScreen.text + STATSCREEN_TEXT_ITEM3,      8  }, // 18
    { gStatScreen.text + STATSCREEN_TEXT_ITEM4,      8  }, // 19
    { gStatScreen.text + STATSCREEN_TEXT_BSRANGE,    7  }, // 20
    { gStatScreen.text + STATSCREEN_TEXT_BSATKLABEL, 3  }, // 21
    { gStatScreen.text + STATSCREEN_TEXT_BSHITLABEL, 3  }, // 22
    { gStatScreen.text + STATSCREEN_TEXT_BSCRTLABEL, 3  }, // 23
    { gStatScreen.text + STATSCREEN_TEXT_BSAVOLABEL, 4  }, // 24
    { gStatScreen.text + STATSCREEN_TEXT_WEXP0,      2  }, // 25
    { gStatScreen.text + STATSCREEN_TEXT_WEXP1,      2  }, // 26
    { gStatScreen.text + STATSCREEN_TEXT_WEXP2,      2  }, // 27
    { gStatScreen.text + STATSCREEN_TEXT_WEXP3,      2  }, // 28
    { gStatScreen.text + STATSCREEN_TEXT_SUPPORT0,   7  }, // 29
    { gStatScreen.text + STATSCREEN_TEXT_SUPPORT1,   7  }, // 30
    { gStatScreen.text + STATSCREEN_TEXT_SUPPORT2,   7  }, // 31
    { gStatScreen.text + STATSCREEN_TEXT_SUPPORT3,   7  }, // 32
    { gStatScreen.text + STATSCREEN_TEXT_SUPPORT4,   7  }, // 33
    { gStatScreen.text + STATSCREEN_TEXT_BWL,        16 }, // 34

    { }, // end
};

LYN_REPLACE_CHECK(InitTexts);
void InitTexts(void)
{
    InitTextInitInfo(sSSMasterTextInitInfo_NEW);
}

LYN_REPLACE_CHECK(StatScreen_Display);
void StatScreen_Display(struct Proc* proc)
{
    int pageAmt = GetStatPageCount();

    int fid = GetUnitPortraitId(gStatScreen.unit);

    if (gStatScreen.unit->state & US_BIT23)
        fid++;

    // Set page amount (in FE6, this was dependant on whether this is ally or enemy)
    gStatScreen.pageAmt = pageAmt;

    if (gStatScreen.pageAmt <= 0)
        gStatScreen.pageAmt = 1;

    if (gStatScreen.page >= gStatScreen.pageAmt)
        gStatScreen.page = gStatScreen.pageAmt - 1;

    // Init text and icons
    ResetText();
    ResetIconGraphics_();
    InitTexts();

    // Display portrait
    PutFace80x72(
        proc,
        gBG2TilemapBuffer + TILEMAP_INDEX(1, 1),
        fid,
        0x4E0,
        STATSCREEN_BGPAL_FACE
    );

    if (GetPortraitData(fid)->img)
        ApplyPalette(gUnknown_08A01EE4, STATSCREEN_BGPAL_2);
    else
        ApplyPalette(gUnknown_08A01F04, STATSCREEN_BGPAL_2);

    // Display Map Sprite
    EndAllMus();
    gStatScreen.mu = StartUiMu(gStatScreen.unit, 80, 138);

    // Draw left panel labels and info
    DisplayLeftPanel();

    // Draw page content
    DisplayPage(gStatScreen.page);

    TileMap_CopyRect(gUiTmScratchA, gBG0TilemapBuffer + TILEMAP_INDEX(12, 2), 18, 18);
    TileMap_CopyRect(gUiTmScratchC, gBG2TilemapBuffer + TILEMAP_INDEX(12, 2), 18, 18);

    BG_EnableSyncByMask(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

enum
{
    // Magical constants

    // Neutral left arrow position
    PAGENUM_LEFTARROW_X = 103,
    PAGENUM_LEFTARROW_Y = 3,

    // Neutral right arrow position
    PAGENUM_RIGHTARROW_X = 217,
    PAGENUM_RIGHTARROW_Y = 3,

    // initial arrow offset on select
    PAGENUM_SELECT_XOFF = 6,

    // arrow animation speeds
    PAGENUM_ANIMSPEED = 4,
    PAGENUM_SELECT_ANIMSPEED = 31,

    PAGENUM_DISPLAY_X = 215,
    PAGENUM_DISPLAY_Y = 17,

    // name animation scaling time
    PAGENAME_SCALE_TIME = 6,
};

int GetStatPageCount(void)
{
    int count = 4;

    if (IsStatScreenPageAvailable(PAGE_GAIDEN_MAGIC))
        count++;

    if (IsStatScreenPageAvailable(PAGE_PERSONAL_DATA))
        count++;

    if (IsStatScreenPageAvailable(PAGE_PROMOTIONS))
        count++;

    if (IsStatScreenPageAvailable(PAGE_SKILL_TREE))
        count++;

    if (IsStatScreenPageAvailable(PAGE_GROWTH_RADAR))
        count++;

    return count;
}


/* Vanilla's, which puts BG0 and BG2 back every frame, keeping a style's sideways scroll */
LYN_REPLACE_CHECK(BgOffCtrl_OnLoop);
void BgOffCtrl_OnLoop(void)
{
    int yBg = 0xFF & -gStatScreen.yDispOff;
    int xBg = 0x1FF & -StatStyle_PageShiftX();

    BG_SetPosition(BG_0, xBg, yBg);
    BG_SetPosition(BG_2, xBg, yBg);
}

/* Vanilla's, with the arrows moved along with a moved page name */
LYN_REPLACE_CHECK(PageNumCtrl_UpdateArrows);
void PageNumCtrl_UpdateArrows(struct StatScreenPageNameProc *proc)
{
    int baseref = TILEREF(0x240, STATSCREEN_OBJPAL_4) + OAM2_LAYER(1);
    int left, right, num;

    StatStyle_TitleShiftX(&left, &right, &num);

    proc->animTimerLeft += proc->animSpeedLeft;
    proc->animTimerRight += proc->animSpeedRight;

    if (proc->animSpeedLeft > PAGENUM_ANIMSPEED)
        proc->animSpeedLeft--;

    if (proc->animSpeedRight > PAGENUM_ANIMSPEED)
        proc->animSpeedRight--;

    if ((GetGameClock() % 4) == 0)
    {
        if (proc->xLeftCursor < PAGENUM_LEFTARROW_X)
            proc->xLeftCursor++;

        if (proc->xRightCursor > PAGENUM_RIGHTARROW_X)
            proc->xRightCursor--;
    }

    PutSprite(0,
        gStatScreen.xDispOff + proc->xLeftCursor + left,
        gStatScreen.yDispOff + PAGENUM_LEFTARROW_Y,
        gObject_8x16, baseref + 0x5A + (proc->animTimerLeft >> 5) % 6);

    PutSprite(0,
        gStatScreen.xDispOff + proc->xRightCursor + right,
        gStatScreen.yDispOff + PAGENUM_RIGHTARROW_Y,
        gObject_8x16_HFlipped, baseref + 0x5A + (proc->animTimerRight >> 5) % 6);
}

LYN_REPLACE_CHECK(PageNumCtrl_UpdatePageNum);
void PageNumCtrl_UpdatePageNum(struct StatScreenPageNameProc* proc)
{
    int chr = 0x289;
    int pageAmt = gStatScreen.pageAmt;
    int page = gStatScreen.page;

    /* Standard page number calculations up to page 6 starting at 0x6015100 in the OBJ tile view in NoCashGBA */
    int pageAmtShift;
    int pageNumShift;

    if (pageAmt <= 0)
        pageAmt = 1;

    if (page >= pageAmt) {
        page = pageAmt - 1;
        gStatScreen.page = page;
    }

    pageAmtShift = pageAmt - 1;
    pageNumShift = page;

    /*
     * Pages 7, 8 and 9 are listed below that starting at 0x6015500 in the OBJ tile view in NoCashGBA: digit 7 is
     * 0x1F after digit 1, 8 is 0x20 and 9 is 0x21
     */
    if (pageAmt > 6)
        pageAmtShift = (pageAmt - 7) + 0x1F;

    if (page > 5)
        pageNumShift = (page - 7) + 0x20;

    int left, right, numShift;

    StatStyle_TitleShiftX(&left, &right, &numShift);

    // page amt
    PutSprite(2,
        gStatScreen.xDispOff + numShift + PAGENUM_DISPLAY_X + 13,
        gStatScreen.yDispOff + PAGENUM_DISPLAY_Y,
        gObject_8x8, TILEREF(chr, STATSCREEN_OBJPAL_4) + OAM2_LAYER(3) + pageAmtShift);

    // '/'
    PutSprite(2,
        gStatScreen.xDispOff + numShift + PAGENUM_DISPLAY_X + 7,
        gStatScreen.yDispOff + PAGENUM_DISPLAY_Y,
        gObject_8x8, TILEREF(chr, STATSCREEN_OBJPAL_4) + OAM2_LAYER(3) - 1);

    // page num
    PutSprite(2,
        gStatScreen.xDispOff + numShift + PAGENUM_DISPLAY_X,
        gStatScreen.yDispOff + PAGENUM_DISPLAY_Y,
        gObject_8x8, TILEREF(chr, STATSCREEN_OBJPAL_4) + OAM2_LAYER(3) + pageNumShift);
}

bool GetStatScreenPromotions(struct Unit *unit, UnitPromotions *out); /* DrawPage7.c */

void GetPromotedUnitDescId(struct HelpBoxProc* proc)
{
    struct Unit *unit = gStatScreen.unit;
    UnitPromotions promos;
    const UnitPromotions *promo_data = GetStatScreenPromotions(unit, &promos) ? &promos : NULL;

    if (promo_data != NULL)
    {
        if (proc->info->yDisplay == 0x20)
        {
            if (promo_data->promotions[0].classId)
                proc->mid = GetClassData(promo_data->promotions[0].classId)->descTextId;
        }
        else if (proc->info->yDisplay == 0x48)
        {
            if (promo_data->promotions[1].classId)
                proc->mid = GetClassData(promo_data->promotions[1].classId)->descTextId;
        }
        else if (proc->info->yDisplay == 0x70)
        {
            if (promo_data->promotions[2].classId)
                proc->mid = GetClassData(promo_data->promotions[2].classId)->descTextId;
        }
        else
            gKeyStatusPtr->newKeys = B_BUTTON; // Prevent empty text boxes
            // proc->mid = 0;
    }
}

void GetPromotedUnitSkillId(struct HelpBoxProc* proc)
{
    struct Unit *unit = gStatScreen.unit;
    UnitPromotions promos;
    const UnitPromotions *promo_data = GetStatScreenPromotions(unit, &promos) ? &promos : NULL;

    if (promo_data != NULL)
    {
        if (proc->info->xDisplay == (0x12 * 0x8) && proc->info->yDisplay == (0x5 * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[0].skills[0]);
        else if (proc->info->xDisplay == (0x14 * 0x8) && proc->info->yDisplay == (0x5 * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[0].skills[1]);
        else if (proc->info->xDisplay == (0x16 * 0x8) && proc->info->yDisplay == (0x5 * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[0].skills[2]);

        else if (proc->info->xDisplay == (0x12 * 0x8) && proc->info->yDisplay == (0xA * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[1].skills[0]);
        else if (proc->info->xDisplay == (0x14 * 0x8) && proc->info->yDisplay == (0xA * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[1].skills[1]);
        else if (proc->info->xDisplay == (0x16 * 0x8) && proc->info->yDisplay == (0xA * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[1].skills[2]);

        else if (proc->info->xDisplay == (0x12 * 0x8) && proc->info->yDisplay == (0xF * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[2].skills[0]);
        else if (proc->info->xDisplay == (0x14 * 0x8) && proc->info->yDisplay == (0xF * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[2].skills[1]);
        else if (proc->info->xDisplay == (0x16 * 0x8) && proc->info->yDisplay == (0xF * 0x8))
            proc->mid = GetSkillDescMsg(promo_data->promotions[2].skills[2]);
    }

    if (proc->mid == 0)
        CloseHelpBox();
}

// Select graphic
static const void* capacityGfx[9] = {
    Gfx_Skill_Capacity_Circle_0_8,
    Gfx_Skill_Capacity_Circle_1_8,
    Gfx_Skill_Capacity_Circle_2_8,
    Gfx_Skill_Capacity_Circle_3_8,
    Gfx_Skill_Capacity_Circle_4_8,
    Gfx_Skill_Capacity_Circle_5_8,
    Gfx_Skill_Capacity_Circle_6_8,
    Gfx_Skill_Capacity_Circle_7_8,
    Gfx_Skill_Capacity_Circle_8_8,
};

LYN_REPLACE_CHECK(PageNumCtrl_DisplayMuPlatform);
void PageNumCtrl_DisplayMuPlatform(struct StatScreenPageNameProc *proc)
{
    bool half = StatStyle_IsHalfBody();
    int pageShift = StatStyle_PageShiftX();

    StatStyle_HoldPanel();

    /* no map sprite or stars beside a halfbody or under a centred portrait */
    if (!StatStyle_HidesPlatform()) {
        /* Display unit platform on left side of screen */
        PutSprite(11,
            gStatScreen.xDispOff + 64 + StatStyle_PanelShiftX(),
            gStatScreen.yDispOff + 131,
            gObject_32x16, TILEREF(0x28F, STATSCREEN_OBJPAL_4) + OAM2_LAYER(3));

        // Display pretiget stars
        DisplayPrestigeStars();
    }

    if (gpKernelDesignerConfig->tellius_skill_capacity_system == true) // (gPlaySt.config.skill_capacity == 0)
    {
        if (gStatScreen.page == 2)
        {
            int usedCapacity = GetUnitBattleAmt(gStatScreen.unit);
            int maxCapacity = gpKernelDesignerConfig->tellius_skill_capacity_base;

            if (UNIT_CATTRIBUTES(gStatScreen.unit) & CA_PROMOTED)
                maxCapacity += gpKernelDesignerConfig->tellius_skill_capacity_promoted;

            // Compute which 1/8th we're in (0–8)
            int bucket = (usedCapacity * 8) / maxCapacity;

            // Safety clamp
            if (bucket < 0)
                bucket = 0;
            else if (bucket > 8)
                bucket = 8;

            if (usedCapacity > 0 && bucket == 0)
                bucket = 1;

            Decompress(capacityGfx[bucket], gGenericBuffer);

            Copy2dChr(gGenericBuffer, (void*)0x6013760, 4, 4);
            int x = 164, y = 120;

            if (half)
                x = 172 + pageShift;
            else
                StatStyle_MovePoint(&x, &y);

            PutSprite(4, x, y, gObject_32x32, TILEREF(0x1BB, 0x0));
        }
    }

    if (TranslateStatPageId(gStatScreen.page) == PAGE_PROMOTIONS)
    {
        struct Unit *unit = gStatScreen.unit;
        // The unit's promotions: its own row, or its class's (GetStatScreenPromotions), as the text shows them
        UnitPromotions promos;
        const UnitPromotions *promo_data = GetStatScreenPromotions(unit, &promos) ? &promos : NULL;

        if (promo_data != NULL)
        {
            int platform_y_positions[] = {41, 82, 122};
            int unit_sprite_y_positions[] = {35, 76, 116};
            
            // Iterate through promotions
            for (int i = 0; i < 3; i++)
            {
                // Check if this promotion exists (classId != 0)
                if (promo_data->promotions[i].classId)
                {
                    // Draw background sprite
                    PutSprite(11, (half ? 111 : 99) + pageShift, platform_y_positions[i], gObject_32x16, 
                            TILEREF(0x28F, STATSCREEN_OBJPAL_4) + OAM2_LAYER(3));
                    
                    // Draw unit sprite for this class
                    PutUnitSpriteForClassId(0, (half ? 120 : 108) + pageShift, unit_sprite_y_positions[i], 0xc800, 
                                        promo_data->promotions[i].classId);
                }
            }

            // SyncUnitSpriteSheet();
            RefreshUnitSprites();
        }
    }
}
