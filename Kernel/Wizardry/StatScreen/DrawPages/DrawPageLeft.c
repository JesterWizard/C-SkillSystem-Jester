#include "common-chax.h"
#include "stat-screen.h"
#include "stat-style.h"
#include "kernel-lib.h"
#include "lvup.h"
#include "bwl.h"
#include "skill-system.h"
#include "constants/skills.h"

/*
 * Row and label column of the panel's HP line: beside a halfbody it shares the bottom row with LV and E, and
 * under a centred portrait it ends the name bar
 */
static int HpRow(void)
{
	return StatStyle_HidesPlatform() ? 18 : 17;
}

static int HpX(void)
{
	if (StatStyle_IsCentred())
		return 21;

	if (!StatStyle_IsHalfBody())
		return 1;

	/* a panel moved to the right has no room past its last column: HP goes one tile left */
	return StatStyle_PanelShiftX() ? 7 : 8;
}

STATIC_DECLAR void DisplayHpStr(void)
{
	FORCE_DECLARE int bank, color;
	struct Unit *unit = gStatScreen.unit;

	color = (UNIT_FACTION(unit) == FACTION_BLUE && !KernelLvupHidesGrowthDisplay())
		  ? GetTextColorFromGrowth(GetUnitHpGrowth(unit))
		  : TEXT_COLOR_SYSTEM_GOLD;

	PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 4, HpRow()), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_SLASH);

#ifdef CONFIG_GROWTHS_AS_LETTERS
    PutTwoSpecialChar(
        gBG0TilemapBuffer + TILEMAP_INDEX(HpX(), HpRow()),
        TEXT_COLOR_SYSTEM_GOLD,
        0x22, 0x23);
#else 
    ModifyTextPal(bank, color);
    gActiveFont->tileref = TILEREF(gActiveFont->tileref & 0xFFF, bank);

    PutTwoSpecialChar(
        gBG0TilemapBuffer + TILEMAP_INDEX(HpX(), HpRow()),
        color,
        0x22, 0x23);
#endif

	ResetActiveFontPal();
}

STATIC_DECLAR void DisplayHpGrowthValue(void)
{
    int growth = GetUnitHpGrowth(gStatScreen.unit);

#ifdef CONFIG_GROWTHS_AS_LETTERS
    int character1 = 0;
    FORCE_DECLARE int character2 = 0;

    if (growth >= 100)
    {
        character1 = TEXT_SPECIAL_S;
    }
    else if (growth >= 90)
    {
        character1 = TEXT_SPECIAL_A;
        character2 = TEXT_SPECIAL_PLUS;
    }
    else if (growth >= 80)
    {
        character1 = TEXT_SPECIAL_A;
    }
    else if (growth >= 70)
    {
        character1 = TEXT_SPECIAL_B;
        character2 = TEXT_SPECIAL_PLUS;
    }
    else if (growth >= 60)
    {
        character1 = TEXT_SPECIAL_B;
    }
    else if (growth >= 50)
    {
        character1 = TEXT_SPECIAL_C;
        character2 = TEXT_SPECIAL_PLUS;
    }
    else if (growth >= 40)
    {
        character1 = TEXT_SPECIAL_C;
    }
    else if (growth >= 30)
    {
        character1 = TEXT_SPECIAL_D;
        character2 = TEXT_SPECIAL_PLUS;
    }
    else if (growth >= 20)
    {
        character1 = TEXT_SPECIAL_D;
    }
    else if (growth >= 10)
    {
        character1 = TEXT_SPECIAL_E;
        character2 = TEXT_SPECIAL_PLUS;
    }
    else if (growth > 0)
    {
        character1 = TEXT_SPECIAL_E;
    }
    else 
    {
        character1 = TEXT_SPECIAL_BIGNUM_0;
    }

    
    PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 4, HpRow()),
    TEXT_COLOR_SYSTEM_BLUE,
    character1);

    if (character2 > 0)
    {
        PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 5, HpRow()),
        TEXT_COLOR_SYSTEM_BLUE,
        character2);
    }
#else
    int bank, color = GetTextColorFromGrowth(growth);
    ModifyTextPal(bank, color);
    gActiveFont->tileref = TILEREF(gActiveFont->tileref & 0xFFF, bank);

    PutNumberOrBlank(
        gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 6, HpRow()),
        TEXT_COLOR_SYSTEM_GOLD,
        growth);
#endif

    ResetActiveFontPal();
}

STATIC_DECLAR void DisplayHpBmValue(void)
{
	struct Unit *unit = gStatScreen.unit;

	int hpcur = GetUnitCurrentHp(unit);
	int hpmax = GetUnitMaxHp(unit);

	int color = hpcur == hpmax
			  ? TEXT_COLOR_SYSTEM_GREEN
			  : TEXT_COLOR_SYSTEM_BLUE;

    bool expanded_hp = gpKernelDesignerConfig->expanded_hp;

	// Display '/' labels
    if (expanded_hp && hpmax > 99)
        PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 5, HpRow()), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_SLASH);
    else
        PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 4, HpRow()), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_SLASH);

    /* Display current hp */
    if (hpmax > 99)
    {
        if (expanded_hp)
            PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 4, HpRow()), color, hpcur);
        else
        {
            PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 2, HpRow()), TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_DASH);
            PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 3, HpRow()), TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_DASH);
        }
    }
    else
        PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 3, HpRow()), color, hpcur);

    /* Display max hp */
    if (hpmax > 99)
    {
        if (expanded_hp)
            PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 8, HpRow()), color, hpmax);
        else
        {
            PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 5, HpRow()), TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_DASH);
            PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 6, HpRow()), TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_DASH);
        }
    }
    else
        PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(HpX() + 6, HpRow()), color, hpmax);
}

void ToggleUnitLeftPage(bool toggle)
{
	StatStyle_UnfinishPanel();
	/* the fill takes a column and a row more than told: keep it to the HP field where a page is next to it */
	bool tight = StatStyle_MovesPages();

	TileMap_FillRect(TILEMAP_LOCATED(gBG0TilemapBuffer, HpX() + 2, HpRow()), tight ? 4 : 5, tight ? 1 : 2, 0);

	if (toggle == false)
		DisplayHpBmValue();
	else
		DisplayHpGrowthValue();

	StatStyle_FinishPanel();
}

STATIC_DECLAR void DisplayLeftPanelHp(void)
{
	DisplayHpStr();
	DisplayHpBmValue();
}

static char * fe8_characters[62] = {
    // Main Story Characters
    "Eirika", "Seth", "Franz", "Gilliam", "Moulder", "Vanessa", "Ross", "Garcia",
    "Neimi", "Colm", "Lute", "Artur", "Natasha", "Joshua", "Ephraim", "Forde",
    "Kyle", "Tana", "Amelia", "Duessel", "Cormag", "L'Arachel", "Dozla", "Ewan",
    "Marisa", "Tethys", "Gerik", "Rennac", "Saleh", "Knoll", "Innes", "Myrrh", "Syrene",

    // Bosses
    "O'Neill", "Berguet", "Bones", "Bazba", "Saar", "Novala", "Murray", "Tirado",
    "Binks", "Pablo", "Aias", "Carlyle", "Gheb", "Beran", "Zonta", "Vigarde",
    
    //Extras
    "Mansel", "Klimt", "Dara",

    // Post-Game Unlockable Characters
    "Caellach", "Orson", "Riev", "Ismaire", "Selena", "Hayden", "Glen", "Valter",
    "Fado", "Lyon"
};

LYN_REPLACE_CHECK(DisplayLeftPanel);
void DisplayLeftPanel(void)
{
    int unitNameIndex = UNIT_NAME_ID(gStatScreen.unit);

    /* the style's backdrop and art follow the unit */
    StatStyle_DrawUnit();

    if (!gpKernelDesignerConfig->prestige)
        return;

    char * namestr = GetStringFromIndex(unitNameIndex);

#if (defined(SID_IdentityProblems) && (COMMON_SKILL_VALID(SID_IdentityProblems)))
    if (SkillTester(gStatScreen.unit, SID_IdentityProblems))
        namestr = fe8_characters[NextRN_N(sizeof(fe8_characters) / sizeof((fe8_characters)[0]))];
#endif

    unsigned namexoff = GetStringTextCenteredPos(0x30, (const char*)namestr);

	InstallExpandedTextPal();
	BG_Fill(gBG0TilemapBuffer, 0);

	// Generate battle stats for unit for display later
	BattleGenerateUiStats(
		gStatScreen.unit,
		GetUnitEquippedWeaponSlot(gStatScreen.unit));

	/*
	 * Beside a halfbody, the name and class share a row under the art, and LV and E the row below. Under a
	 * centred portrait, name, class, LV and HP share the bar at the bottom, with no room for E.
	 */
	bool half = StatStyle_IsHalfBody();
	bool bar = StatStyle_IsCentred();
	int lvX = bar ? 14 : half ? 0 : 1;
	int lvY = bar || half ? 18 : 15;
	int nameAt = TILEMAP_INDEX(3, 10), classAt = TILEMAP_INDEX(1, 13);

	if (bar) {
		nameAt = TILEMAP_INDEX(0, 18);
		classAt = TILEMAP_INDEX(5, 18);
	} else if (half) {
		nameAt = TILEMAP_INDEX(0, 16);
		classAt = TILEMAP_INDEX(7, 16);
	}

	// Display character name
	PutDrawText(
		&gStatScreen.text[STATSCREEN_TEXT_CHARANAME],
		gBG0TilemapBuffer + nameAt,
		TEXT_COLOR_SYSTEM_WHITE, bar || half ? 4 : namexoff, 0, namestr);

	// Display class name
	PutDrawText(
		&gStatScreen.text[STATSCREEN_TEXT_CLASSNAME],
		gBG0TilemapBuffer + classAt,
		TEXT_COLOR_SYSTEM_WHITE, 0, 0,
		GetStringFromIndex(gStatScreen.unit->pClassData->nameTextId));

	// Display Lv/E labels
	PutTwoSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(lvX, lvY), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_LV_A, TEXT_SPECIAL_LV_B);
	if (!bar)
		PutSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(lvX + 4, lvY), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_E);

	// Display level
	PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(lvX + 3, lvY), TEXT_COLOR_SYSTEM_BLUE,
		gStatScreen.unit->level);

	// Display exp
	if (!bar)
		PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(lvX + 6, lvY), TEXT_COLOR_SYSTEM_BLUE,
			gStatScreen.unit->exp);

#if CHAX
	DisplayLeftPanelHp();
#else
	// Display Hp label
	PutTwoSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(1, 17), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_A, TEXT_SPECIAL_HP_B);

	// Display current hp
	if (GetUnitCurrentHp(gStatScreen.unit) > 99) {
		// Display '--' if current hp > 99
		PutTwoSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(3, 17), TEXT_COLOR_SYSTEM_BLUE,
			TEXT_SPECIAL_DASH, TEXT_SPECIAL_DASH);
	} else {
		// Display current hp
		PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(4, 17), TEXT_COLOR_SYSTEM_BLUE,
			GetUnitCurrentHp(gStatScreen.unit));
	}

	// Display max hp
	if (GetUnitMaxHp(gStatScreen.unit) > 99) {
		// Display '--' if max hp > 99
		PutTwoSpecialChar(gBG0TilemapBuffer + TILEMAP_INDEX(6, 17), TEXT_COLOR_SYSTEM_BLUE,
			TEXT_SPECIAL_DASH, TEXT_SPECIAL_DASH);
	} else {
		// Display max hp
		PutNumberOrBlank(gBG0TilemapBuffer + TILEMAP_INDEX(7, 17), TEXT_COLOR_SYSTEM_BLUE,
			GetUnitMaxHp(gStatScreen.unit));
	}
#endif

	StatStyle_FinishPanel();
}
