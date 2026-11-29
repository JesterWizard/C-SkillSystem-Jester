#include "common-chax.h"
#include "combat-art.h"
#include "skill-system.h"
#include "playst-expa.h"
#include "hidden-reserves.h"
#include "constants/skills.h"

u8 UnitActionMenu_OnHelpBoxRe(struct MenuProc *menu, struct MenuItemProc *item)
{
	return MenuSkills_OnHelpBox(menu, item);
}

u8 UnitActionMenu_CancelRe(struct MenuProc* menu, struct MenuItemProc* item)
{
	ResetCombatArtStatus();
	ResetSkillLists();
	ResetCombatArtList();

    /*
    ** So we reset this value here after exiting the forge menu.
    ** This way, the left and right dPad buttons do not take effect in other menus
    */
    
    if (gpKernelDesignerConfig->forge_mechanic == true)
    {
        if (gActionData.unk08 == 10000)
        {
            gActionData.unk08 = 0;
        }
    }

    return MENU_ACT_SKIPCURSOR | MENU_ACT_CLEAR | MENU_ACT_END | MENU_ACT_SND6B;

	// return MenuCancelSelect(menu, item);
}

/*
 * gUnitActionMenuDef's onInit: every time the unit menu opens. A menu skill that attacks (Bide, Hidden Reserves,
 * Thrust...) marks the fight with its SID in gActionData.unk08 and opens the weapon select; backing out of it to this
 * menu left the mark, so the next Attack (or Arts) fought as the skill. Its marks are dropped here.
 */
void UnitActionMenu_OnInitRe(struct MenuProc *menu)
{
	switch (gActionData.unk08) {
#if defined(SID_Bide) && (COMMON_SKILL_VALID(SID_Bide))
	case SID_Bide:
#endif
#if defined(SID_Capture) && (COMMON_SKILL_VALID(SID_Capture))
	case SID_Capture:
#endif
#if defined(SID_Geomancy) && (COMMON_SKILL_VALID(SID_Geomancy))
	case SID_Geomancy:
#endif
#if defined(SID_GrimReaper) && (COMMON_SKILL_VALID(SID_GrimReaper))
	case SID_GrimReaper:
#endif
#if defined(SID_LethalityPlus) && (COMMON_SKILL_VALID(SID_LethalityPlus))
	case SID_LethalityPlus:
#endif
#if defined(SID_LoadstarRush) && (COMMON_SKILL_VALID(SID_LoadstarRush))
	case SID_LoadstarRush:
#endif
#if defined(SID_ResolvedHeart) && (COMMON_SKILL_VALID(SID_ResolvedHeart))
	case SID_ResolvedHeart:
#endif
#if defined(SID_WyvernCrash) && (COMMON_SKILL_VALID(SID_WyvernCrash))
	case SID_WyvernCrash:
#endif
#if defined(SID_HiddenReserves) && (COMMON_SKILL_VALID(SID_HiddenReserves))
	case SID_HiddenReserves:
#endif
#if defined(SID_Thrust) && (COMMON_SKILL_VALID(SID_Thrust))
	case SID_Thrust:
		PlayStExpa_ClearBit(PLAYSTEXPA_BIT_Thrust_InForce);
#endif
		gActionData.unk08 = 0;
		gHiddenReserves[HIDDEN_RESERVES_SPEND] = 0;
		break;

	default:
		break;
	}
}
