#include "C_Code.h"
#include "kernel/kernel-lib.h"
#include "common-chax.h"
#include "types.h"
#include "kernel/realtime-battle.h"
#include "skill-system.h"
#include "battle-system.h"
#include "constants/skills.h"

extern struct KeyStatusBuffer sKeyStatusBuffer;
extern u16 HeldButton_AnimOff;
extern u16 PlayerPhaseOnlyFlag;
extern u16 HeldButton_FastForwardAnims;
extern u16 SpeedupAnimsFlag;
extern struct TimedHitsDifficultyStruct * TimedHitsDifficultyRam_Link;
extern const struct ProcCmd gProcScr_Talk[];
struct TimedHitsDifficultyStruct // 1 byte
{
    u8 difficulty : 5;
    u8 alwaysA : 1;
    u8 off : 1;
    u8 cheats : 1;
};

int ShouldNotShowAnim(void)
{
    /* Only the hold-to-skip / flag overrides apply when this feature is enabled.
     * Do not force map anims when the designer gate is off — respect Options. */
    if (gpKernelDesignerConfig->vesly_fast_forward_battle_animations != true)
        return false;

    u16 keys = sKeyStatusBuffer.newKeys | sKeyStatusBuffer.heldKeys;
    if (keys & HeldButton_AnimOff)
        return true;

    if (CheckFlag(PlayerPhaseOnlyFlag) && (!gPlaySt.faction))
        return true;

    return false;
}

int ShouldSpeedupAnims(void)
{
    u16 keys = sKeyStatusBuffer.newKeys | sKeyStatusBuffer.heldKeys;
    if (TimedHitsDifficultyRam_Link)
    {
        if (TimedHitsDifficultyRam_Link->difficulty > 1)
            keys &= L_BUTTON | START_BUTTON | R_BUTTON | SELECT_BUTTON; // if timed hits are on, only these buttons are valid
    }

    /* A and B advance dialogue (battle and death quotes): don't also speed up the anim */
    if ((keys & (A_BUTTON | B_BUTTON)) && Proc_Find(gProcScr_Talk))
        keys &= ~(A_BUTTON | B_BUTTON);

    if (keys & HeldButton_FastForwardAnims)
        return true;

    if (CheckFlag(SpeedupAnimsFlag))
        return true;

    return false;
}

static bool IsUnarmedCombatActive(struct BattleUnit *bu)
{
#if defined(SID_UnarmedCombat) && (COMMON_SKILL_VALID(SID_UnarmedCombat))
    return BattleFastSkillTester(bu, SID_UnarmedCombat)
        && !bu->weapon
        && !bu->weaponBefore
        && bu->canCounter;
#else
    return false;
#endif
}

LYN_REPLACE_CHECK(GetSoloAnimPreconfType);
int GetSoloAnimPreconfType(struct Unit * unit)
{
    // TODO: battle anim type constants
    int result = PLAY_ANIMCONF_OFF;

    if (unit->state & US_SOLOANIM_1)
        result = PLAY_ANIMCONF_ON;

    if (unit->state & US_SOLOANIM_2)
        result = PLAY_ANIMCONF_ON_UNIQUE_BG;

    if (ShouldNotShowAnim())
        result = PLAY_ANIMCONF_OFF;

    return result;
}

LYN_REPLACE_CHECK(GetBattleAnimPreconfType);
int GetBattleAnimPreconfType(void)
{
    if (IsUnarmedCombatActive(&gBattleActor) ||
        IsUnarmedCombatActive(&gBattleTarget))
        return PLAY_ANIMCONF_OFF;

    if (RealtimeBattle_ForceMapAnims())
        return PLAY_ANIMCONF_OFF;

    if (ShouldNotShowAnim())
        return PLAY_ANIMCONF_OFF;

    // If not solo anim, return global type
    if (gPlaySt.config.animationType != PLAY_ANIMCONF_SOLO_ANIM)
        return gPlaySt.config.animationType;

    // If both units are players, use actor solo anim type
    if (UNIT_FACTION(&gBattleActor.unit) == FACTION_BLUE)
        if (UNIT_FACTION(&gBattleTarget.unit) == FACTION_BLUE)
            return GetSoloAnimPreconfType(&gBattleActor.unit);

    // If neither are players, return 1
    if (UNIT_FACTION(&gBattleActor.unit) != FACTION_BLUE)
        if (UNIT_FACTION(&gBattleTarget.unit) != FACTION_BLUE)
            return PLAY_ANIMCONF_OFF;

    // Return solo anim type for the one that is a player unit
    if (UNIT_FACTION(&gBattleActor.unit) == FACTION_BLUE)
        return GetSoloAnimPreconfType(&gBattleActor.unit);
    else
        return GetSoloAnimPreconfType(&gBattleTarget.unit);
}

extern void IncrementGameClock(void);
#define INTR_CHECK (*(u16 *)0x3007FF8)
extern void VBlankIntrWait(void);
void FastForwardBattles(void)
{
    gBmSt.main_loop_ended = true; // main_loop_ended
    gBmSt.prevVCount = REG_VCOUNT;
    if (!ShouldSpeedupAnims())
    {
        VBlankIntrWait();
        return;
    }
    INTR_CHECK = 1;
    IncrementGameClock();
    Proc_Run(*gProcTreeRootArray);
    SyncLoOam();
    if (!gBmSt.main_loop_ended)
        return;

    gBmSt.main_loop_ended = false;
    FlushLCDControl();
    FlushBackgrounds();
    FlushTiles();
    SyncHiOam();
}