#pragma once

#include "common-chax.h"

/**
 * designer-config.c
 */
struct KernelDesigerConfig {
	u8 ai_dance_use; /* AI dancers refresh allies that already acted, refreshed allies act again */
	u8 ai_player_phase;
	u8 anima_weapon_triangle;
	u8 apply_dynamic_nosferatu_battle_anim;
	u8 arena_calculate_weapon_based_on_level;
	u8 arena_let_player_use_upgraded_weapons;
	u8 arena_limits;
	u8 arena_roster_menu;
	u8 arena_show_opponent_in_advance;
	u8 auto_narrow_font;
	u8 auto_repair_weapons;
	u8 banim_switcher_en; 	/* banim switcher */
	u8 base_chapters;
	u8 battle_max_damage;
	u8 battle_surrend_en;
	u8 biorhythm_mechanic;
	u8 c03_do_not_flush_efx_status;
	u8 calculate_map_range_faster;
	u8 casual_mode;
	u8 chatlog_enabled; /* SELECT opens a scrollback log of the chapter's dialogue */
	u8 collect_dead_units;
	u8 custom_battle_quotes;
	u8 custom_character_animations;
	u8 custom_defeat_quotes;
	u8 custom_droppable_item_icon;
	u8 custom_fog_sight;
	u8 custom_menu_options;
	u8 custom_staff_accuracy;
	u8 custom_staves;
	u8 custom_support_conversations;
	u8 custom_talk_icon;
	u8 death_dance;
	u8 debug_autoload_skills;
	u8 deny_stat_screen_access;
	u8 display_status_flash_on_hit;
	u8 display_terrain_bonuses_in_stat_screen;
	u8 dynamic_weapon_slots; /* class-driven weapon-type-to-rank-slot mapping */
	u8 enemy_can_combo_attack;
	u8 enemy_fog_vision; /* Restrict non-player AI to its faction's fog vision */
	u8 engage_combo_attack;
	u8 expanded_hp;
	u8 fast_map_animations;
	u8 fe8_rewritten_specific_changes;
	u8 flipped_enemy_sprites;
	u8 forge_mechanic;
	u8 free_movement;
	u8 gaiden_magic;
	u8 gaiden_magic_ai_use;
	u8 gaiden_magic_must_be_magic;
	u8 gaiden_magic_requires_wrank;
	u8 gaiden_magic_skill_extensions;
	u8 gameover_quotes;
	u8 gen_new_scroll;
	u8 goal_escape;
	u8 goal_timer;
	u8 guaranteed_lvup;
	u8 half_body_portraits; /* Use halfbody portraits in dialogue and UI */
	u8 hit_decrease_on_range;
	u8 ignore_stop_on_petrify_sleep;
	u8 infinite_durability;
	u8 item_effect_revamp;
	u8 kill_rewards;
	u8 konami_style_bonus_screen; // If you press ↑↑↓↓←→←→BA at titlescreen, then...
	u8 l_button_same_faction_cycling;
	u8 laguz_bars;
	u8 leadership;
	u8 limited_shop_items;
	u8 load_skills_through_feb_formatted_list;
	u8 lvup_mode_easy;
	u8 lvup_mode_hard;
	u8 lvup_mode_normal;
	u8 map_menu_character_biographies;
	u8 max_equipable_skill;
	u8 max_level;
	u8 max_level_record;
	u8 max_simultaneous_support_conversations;
	u8 menu_option_refuge;
	u8 menu_skill_ai_use;
	u8 modular_staff_exp;
	u8 mokha_aoe_enabled; /* Three Houses-style gambit AOE attacks */
	u8 mp_system;
	u8 multiple_fog_stages;
	u8 no_suspend_in_aiphase;
	u8 no_wait_after_trading;
	u8 pair_up_enabled; /* Pair Up, Shelter, Transfer, and Switch commands */
	u8 prep_menu_augury;
	u8 prep_menu_base_conversations;
	u8 prep_menu_bexp;
	u8 prep_menu_event_replay;
	u8 prep_menu_infuse;
	u8 prep_menu_skill_synth;
	u8 prep_menu_skills;
	u8 prestige;
	u8 promote_enemy_boost;
	u8 promote_enemy_on_kill;
	u8 promote_trainees_in_chapter;
	u8 promotion_on_max_level;
	u8 quality_of_life_fixes;

	/* Real-time battle: enemies act on a timer during the player phase */
	u8 real_time_battle; /* 0 = disabled, 1 = enabled */
	u8 prep_menu_hex; /* in the padding byte before the u16: no other field moves. Hex card minigame prep row */
	u16 real_time_enemy_interval_frames; /* default delay between AI actions (60 ~= 1s) */
	u16 real_time_turn_frames; /* length of one turn (0 = default 30s) */
	u8 remove_move_path;
	u8 rescue_drop_ai_use;
	u8 rescue_drop_move_again;
	u8 reset_bwl_stats_each_chapter;
	u8 restore_hp_on_level_up;
	u8 s_rank_weapon_no_weight;
	u8 send_inventory_on_death;
	u8 shield_ext_equip_config_en;
	u8 shield_system;
	u8 show_heal_amount;
	u8 show_true_2rn; /* Allow Options menu to show true 2RN hit rates */
	u8 show_tutorial;
	u8 skill_shop;
	u8 skill_sub_menu_width;
	u8 skill_tree;
	u8 skip_intro;
	u8 start_map_effects;
	u8 stat_gain_frame_speed;
	u8 stat_page_gaiden_magic;
	u8 stat_page_personal_info;
	u8 stat_page_promotions;
	u8 stat_page_skill_style;
	u8 stat_page_skill_tree;
	u8 stat_screen_growths;
	u8 summons_gain_exp;
	u8 support_rewards;
	u8 talk_conversation_exp_reward;
	u8 talk_on_level_up;
	u8 tellius_skill_capacity_base;
	u8 tellius_skill_capacity_promoted;
	u8 tellius_skill_capacity_system;

	/**
	 * Help box overflow mode:
	 * 0 = vanilla (3-line cap, truncate)
	 * 1 = extended (up to 5 lines)
	 * 2 = paginated (3-line box, A cycles pages, gold n/m)
	 */
	u8 text_box_extension_layout;

	/**
	 * Lex Talionis-style translucent pathfinding ghost:
	 * while drawing a move path, show a faded moving-map-sprite of the
	 * active unit at the cursor. Cleared when A/B ends pathfinding.
	 */
	u8 alpha_blend_movement_sprites;
	u8 two_random_number_growths;
	u8 unit_page_style;
	u8 unlock_all_supports;
	u8 use_chinese_character;
	u8 variable_unit_descriptions;
	u8 vesly_achievements;
	u8 vesly_credits_cgs;
	u8 vesly_custom_ui;
	u8 vesly_danger_bones;
	u8 vesly_debugger;
	u8 vesly_fast_forward_battle_animations;
	u8 vesly_notification_window;
	u8 vesly_support_after_battle;
	u8 vesly_support_after_battle_combat_rate;
	u8 vesly_support_after_battle_dance_rate;
	u8 vesly_support_after_battle_kill_rate;
	u8 vesly_support_after_battle_staff_rate;
	u8 voice_acted_dialogue;
	u8 world_map_thought_bubbles;
	u8 wrank_bonux_rtext_auto_gen; 	// auto generate rtext for weapon rank bonus in statscreen
	u8 portrait_32_color; /* pal1 overlay in the paired face VRAM/pal bank; max 2 */
	u8 stat_screen_allegiance_colors; /* allegiance-tinted stat screen BG palettes */
	u8 res_terrain_window; /* DEF/RES/AVO terrain window; off uses vanilla DEF/AVO */
	u8 show_cgs_like_fe7; /* event SHOWBG selects a 10-split ending CG by index */
	u8 max_color_backgrounds; /* 224/256-color conversation backgrounds */
	u8 custom_guide; /* custom Guide table; off hides the Guide command */
	u8 lights_out_game; /* Lights Out minigame; off skips start/reward */
	u8 fourth_allegiance; /* purple faction gameplay; layout stays expanded */
	u8 unit_selection_quotes; /* voiced unit-select clips; off skips playback */
	u8 chapter_names; /* FE7-style text chapter titles; off uses vanilla GFX */
	u8 fe7_mode_select; /* FE7 difficulty select; off uses FE8 NewNewGameDifficultySelect */
	u8 vesly_reclass; /* Heart Seal reclass via juna fruit; off uses vanilla juna fruit */
	u8 vesly_draw_animations; /* extra map-action animations; off keeps vanilla map anims */
	u8 last_weapon_hit_crit; /* remaining uses <= this hit's cost: guaranteed crit */
	u8 weapon_rank_skills; /* Three Houses-style skills learned from weapon ranks */
	u8 lvup_stat_points; /* points per level; 0 = off. >0 skips growths, shows spend menu after EXP bar, applies immediately, hides growth display. 1 point per stat */
	u8 lvup_stat_timing; /* 0 = off. >0 timing minigame after EXP bar (overrides allocate). green bars come from growths */
	u8 item_stack; /* unit-menu Stack command: merge duplicate inventory items if uses <= 255 */
	u8 language_select; /* flag-grid language selector after the boot logos, before the title */
	u8 gaiden_magic_three_houses; /* Three Houses-style gaiden magic: uses per chapter instead of HP/MP cost */
	u8 class_growths; /* 0 = off, 1 = personal + class growths, 2 = average of personal and class growths. Promotion and reclass menus preview the change */
	u8 crit_cutin; /* critical hits by units with their own portrait show a portrait cut-in over an electric band first */
	u8 dim_listener_portraits; /* in dialogue, portraits of characters who aren't speaking are dimmed */
	u8 popup_item_icon_shine; /* a glint sweeps across item icons in popups (item got, infused...) */
	u8 exceed_portrait_box; /* faces with FaceData byte 0x1A == 1 draw two extra 16x16 pieces outside the portrait box */
	u8 chapter_awards; /* after a cleared story chapter, an awards screen (MVP, most foes, unscathed) pays guild tokens */
	u8 valni_floors_once; /* each Tower of Valni floor once, in order, as the story unlocks them (WorldMap/ValniFloors.c); the postgame replays them */
	u8 chapter_intro_style; /* 0 = vanilla chapter intro; 1 slide, 2 curtain, 3 mosaic, 4 letterbox (Kernel/Wizardry/ChapterIntroStyles) (the new-game default of the Options row) */
	u8 chapter_intro_bg; /* behind the title of chapter_intro_style 1-4: 0 black, 1 vanilla runes, 2 the previous chapter's closing background (the new-game default of the Options row) */
	u8 chapter_intro_band; /* a see-through black bar behind the title on the Black and Last Scene backgrounds (the new-game default of the Options row) */
	u8 rescue_penalty_by_con; /* rescuing costs Skl/Spd relative to the two units' Con instead of halving them (Kernel/Wizardry/RescuePenalty) */
	u8 rescue_penalty_pct;    /* the penalty in percent when both have the same Con; it scales with carried Con / rescuer Con */
	u8 rescue_penalty_min_pct;
	u8 rescue_penalty_max_pct;
	u8 threat_arrows; /* while picking a move, flashing arrows from the enemies that could attack the cursor's tile (Kernel/Wizardry/ThreatArrows) */
	u8 pair_up_banim; /* in battle animations, a pair-up leader's support stands behind it in its standing pose (Kernel/Wizardry/PairUpBanim) */
	u8 weapon_traits; /* weapon traits replace the weapon triangle: sword follow-ups, spears vs cavalry, axe minimum, magic vs armour (WeaponTraits.md) */
	u8 min_damage_on_hit; /* every hit that lands deals at least 1 damage (MinimumDamage.md) */
	u8 gaiden_magic_learn_by_level; /* player units learn spells from their level lists, with a New Spell window (GaidenMagic.md) */
	u8 stat_page_growth_radar; /* stat screen page "Potential": a radar chart of growths and stats against caps (GrowthRadar.md) */
	u8 lvup_stat_bars; /* level-up screens: a bar under each stat against its cap, filling with each gain (LvupStatBars.md) */
	u8 chapter_results_screen; /* after a cleared story chapter, a results screen: numbers, MVP and a rank (ChapterResults.md) */
	u8 turnwheel_uses; /* rewinds per chapter from the map menu; 0 turns the Turnwheel off (Turnwheel.md) */
	u8 idle_battle_anims; /* Eirika as a Lord idles in battle: breathing, a crouch and a blink (IdleBattleAnims.md) */
};

struct KernelBattleDesignerConfig {
	// ATK percentage on CON calc in attack-speed calculation
	u8 as_calc_atk_perc;

	// HP drain item percentage
	u8 nosferatu_hpdrain_perc;

	// AVO decrease indoors for riders
	u8 rider_debuff_indoor;

	u8 _pad_03;

	// CRIT damage correction rate
	u16 crit_correction;

	// Critical rate bonus for cavalry
	s8 critical_rate_bonus_cavalry;

	// Critical rate bonus on attributes bit
	s8 critical_rate_bonus_attr;

	u8 combo_base_damage;
	u8 combo_additional_damage_en;
	u8 combo_additional_damage_perc;

	u8 battle_followup_speed_threshold;

	// Weapon traits (KernelDesigerConfig::weapon_traits): sword follow-up damage in percent, axe minimum damage on a hit
	u8 weapon_trait_sword_followup_perc;
	u8 weapon_trait_axe_min_damage;
};

extern const struct KernelDesigerConfig *const gpKernelDesignerConfig;
extern const struct KernelBattleDesignerConfig *const gpKernelBattleDesignerConfig;

static inline bool KernelLvupReplacesGrowths(void)
{
	return gpKernelDesignerConfig->lvup_stat_points || gpKernelDesignerConfig->lvup_stat_timing;
}

static inline bool KernelLvupHidesGrowthDisplay(void)
{
	return gpKernelDesignerConfig->lvup_stat_points && !gpKernelDesignerConfig->lvup_stat_timing;
}

extern u16 sPathfindingGhostObjBuf[];

void Portrait32_BindFace(int faceSlot, const struct FaceData *info, int palIndex);
void Portrait32_UnbindFace(int faceSlot);
void Portrait32_OnFadeIn(struct FaceProc *proc);
void Portrait32_LoadOverlayGfx(struct FaceProc *proc);
s32 Portrait32_GetOverlayOam2(struct FaceProc *proc);
bool HalfBody_UsesTwoPalettes(const struct FaceData *info);
s16 TextEngine_GetStaticOffsetAtY(int y);
s16 TextEngine_GetFxOffsetY(void);
int TextEngine_ApplyStaticOam1(int xOam1, int screenY);
int TextEngine_ApplyFxOam0(int yOam0);
void TextEngine_PutFaceSprite(int layer, int xOam1, int yOam0, const u16 *object, int oam2);
bool ExceedPortrait_IsExceedFace(const struct FaceData *info);
void ExceedPortrait_PutFaceSprites(struct FaceProc *proc, int oam0);

#define EXCEED_PORTRAIT_MAX_PIECES 2

struct ExceedPortraitPiece {
	s16 x; /* left edge, from the face's xPos */
	s16 y; /* top edge, from the face's yPos */
	u16 chr; /* first tile, from the face's oam2 */
	u8 hflip;
};

int ExceedPortrait_GetFacePieces(struct FaceProc *proc, struct ExceedPortraitPiece *pieces);

bool ArenaRosterMenuEnabled(void);
bool ArenaRosterStartSelection(ProcPtr proc);
bool ArenaRosterHandleConfirmation(ProcPtr proc);
bool ArenaRosterHasConfiguredOpponent(void);
bool ArenaRosterGenerateOpponentUnit(struct Unit *unit);
bool ArenaRosterHandleResultsDialogue(ProcPtr proc);
void ArenaRosterFlushDeferredPopup(ProcPtr proc);
u16 ArenaRosterGetSelectedWeapon(void);
void ArenaRosterClearSelection(void);
void SaveArenaRosterProgress(u8 *dst, const u32 size);
void LoadArenaRosterProgress(u8 *src, const u32 size);

bool StartMapEffects_IsUnlocked(int effectId);
void StartMapEffects_UnlockEffect(int effectId);
void StartMapEffects_ResetAll(void);
bool StartMapEffects_PrePhaseHook(ProcPtr proc);
void SaveStartMapEffectsUnlockMask(u8 *dst, const u32 size);
void LoadStartMapEffectsUnlockMask(u8 *src, const u32 size);
void SaveStartMapEffectsSuspendState(u8 *dst, const u32 size);
void LoadStartMapEffectsSuspendState(u8 *src, const u32 size);

/**
 * map.c
 */
bool IsPositionValid(s8 x, s8 y);
struct Unit *GetUnitAtPosition(s8 x, s8 y);
bool CheckOutdoorTerrain(int terrain);

/**
 * mapanim.c
 */
void MapAnim_CommonInit(void);
void MapAnim_CommonEnd(void);

/**
 * math.c
 */
u32 k_udiv(u32 a, u32 b);
u32 k_umod(u32 a, u32 b);
u64 k_udiv64(u64 a, u64 b);
u64 k_umod64(u64 a, u64 b);

static inline u32 perc_of(u32 num, u32 perc)
{
	return k_udiv(num * perc, 100);
}

#define DIV_ROUND_CLOSEST(x, divisor)( \
{ \
	typeof(x) __x = x; \
	typeof(divisor) __d = divisor; \
	(((typeof(x))-1) > 0 || \
	((typeof(divisor))-1) > 0 || (__x) > 0) ? \
		(k_udiv(((__x) + ((__d) / 2)), (__d))) : \
		(k_udiv(((__x) - ((__d) / 2)), (__d))); \
} \
)

#define MAX(_a_, _b_) (((_a_) > (_b_)) ? (_a_) : (_b_))
#define MIN(_a_, _b_) (((_a_) < (_b_)) ? (_a_) : (_b_))

/**
 * banim.c
 */
bool IsAttackerAnim(struct Anim *anim);
bool IsActorAnim(struct Anim *anim);

/**
 * event-call.c
 */
ProcPtr KernelCallEvent(const EventScr *eventscr, u8 execType, ProcPtr parent);

/**
 * hook-proc.c
 */
bool CheckKernelHookSkippingFlag(void);
void KernelStartBlockingHookProc(HookProcFunc_t const *hook_list, ProcPtr parent);

/**
 * ranges.c
 */
#define ARRAY_COUNT_RANGE1x1 4
#define ARRAY_COUNT_RANGE2x2 12
#define ARRAY_COUNT_RANGE3x3 24
#define ARRAY_COUNT_RANGE4x4 40
#define ARRAY_COUNT_RANGE5x5 60
#define ARRAY_COUNT_RANGE10x10 220

extern const struct Vec1 gVecs_1x1[ARRAY_COUNT_RANGE1x1];
extern const struct Vec1 gVecs_2x2[ARRAY_COUNT_RANGE2x2];
extern const struct Vec1 gVecs_3x3[ARRAY_COUNT_RANGE3x3];
extern const struct Vec1 gVecs_4x4[ARRAY_COUNT_RANGE4x4];
extern const struct Vec1 gVecs_5x5[ARRAY_COUNT_RANGE5x5];

extern const u8 gRange1_In2x2[ARRAY_COUNT_RANGE2x2];
extern const u8 gRange1_In3x3[ARRAY_COUNT_RANGE3x3];
extern const u8 gRange2_In3x3[ARRAY_COUNT_RANGE3x3];

/**
 * unit-validation.c
 */
bool UnitAvaliable(struct Unit *unit);
bool UnitOnMapAvaliable(struct Unit *unit);
bool IsUnitStruct(struct Unit *maybe_unit);

/**
 * faction
 */
#ifdef CONFIG_FOURTH_ALLEGIANCE
	#define GetFactionUnitAmount(faction)                       \
	(                                                           \
		(faction) == FACTION_BLUE   ? CONFIG_UNIT_AMT_ALLY    : \
		(faction) == FACTION_RED    ? CONFIG_UNIT_AMT_ENEMY   : \
		(faction) == FACTION_GREEN  ? CONFIG_UNIT_AMT_NPC     : \
		((faction) == FACTION_PURPLE && gpKernelDesignerConfig->fourth_allegiance) ? CONFIG_UNIT_AMT_FOURTH : \
		0                                                       \
	)
#else
	#define GetFactionUnitAmount(faction)                       \
	(                                                           \
		(faction) == FACTION_BLUE   ? CONFIG_UNIT_AMT_ALLY    : \
		(faction) == FACTION_RED    ? CONFIG_UNIT_AMT_ENEMY   : \
		(faction) == FACTION_GREEN  ? CONFIG_UNIT_AMT_NPC     : \
		0                                                       \
	)
#endif

// Maybe there could be an external "FOR_UNITS" macro
#undef FOR_UNITS

#define FOR_UNITS_VALID(begin, end, var_name, body) \
{ \
	int ___uid; \
	struct Unit *var_name; \
	for (___uid = (begin); ___uid < (end); ++___uid) { \
		var_name = GetUnit(___uid); \
		if (!var_name) \
			continue; \
		if (!UNIT_IS_VALID(var_name)) \
			continue; \
		body \
	} \
}

#define FOR_UNITS_ONMAP(begin, end, var_name, body) \
{ \
	int ___uid; \
	struct Unit *var_name; \
	for (___uid = (begin); ___uid < (end); ++___uid) { \
		var_name = GetUnit(___uid); \
		if (!var_name) \
			continue; \
		if (!UnitOnMapAvaliable(var_name)) \
			continue; \
		body \
	} \
}

#define FOR_UNITS_ONMAP_FACTION(faction, var_name, body) \
	FOR_UNITS_ONMAP(faction + 1, faction + 0x40, var_name, body)

#define FOR_UNITS_VALID_FACTION(faction, var_name, body) \
	FOR_UNITS_VALID(faction + 1, faction + 0x40, var_name, body)

#ifdef CONFIG_FOURTH_ALLEGIANCE

	#define FOR_UNITS_ONMAP_ALL(var_name, body) \
		FOR_UNITS_ONMAP(1, (gpKernelDesignerConfig->fourth_allegiance ? 0xD0 : 0xC0), var_name, body)

	#define FOR_UNITS_VALID_ALL(var_name, body) \
		FOR_UNITS_VALID(1, (gpKernelDesignerConfig->fourth_allegiance ? 0xD0 : 0xC0), var_name, body)

#else

	#define FOR_UNITS_ONMAP_ALL(var_name, body) \
		FOR_UNITS_ONMAP(1, 0xC0, var_name, body)

	#define FOR_UNITS_VALID_ALL(var_name, body) \
		FOR_UNITS_VALID(1, 0xC0, var_name, body)

#endif

int GetUidFaction(u8 uid);
int GetUnitFaction(struct Unit *unit);

/**
 * Bits
 */
static inline void _BIT_SET(void *bits, int idx)
{
	u8 *_bits = bits;

	_bits[idx >> 3] |= 1 << (idx & 0x7);
}

static inline void _BIT_CLR(void *bits, int idx)
{
	u8 *_bits = bits;

	_bits[idx >> 3] &= ~(1 << (idx & 0x7));
}

static inline bool _BIT_CHK(void *bits, int idx)
{
	u8 *_bits = bits;

	return !!(_bits[idx >> 3] & (1 << (idx & 0x7)));
}

/**
 * pad.c
 */
void KernelPad1(void);
int KernelPad2(int val);
bool KernelPad3(void);
bool KernelPad4(void);

/**
 * wexp.c
 */
int WRankToWExp(int wrank);

/**
 * Misc
 */
enum UnitStatusIdxRef {
	UNIT_STATUS_POW,
	UNIT_STATUS_MAG,
	UNIT_STATUS_SKL,
	UNIT_STATUS_SPD,
	UNIT_STATUS_LCK,
	UNIT_STATUS_DEF,
	UNIT_STATUS_RES,
	UNIT_STATUS_MOV,
	UNIT_STATUS_CON,

	UNIT_STATUS_MAX
};

enum BattleStatusIdxRef {
	BATTLE_STATUS_ATK,
	BATTLE_STATUS_DEF,
	BATTLE_STATUS_AS,
	BATTLE_STATUS_HIT,
	BATTLE_STATUS_AVO,
	BATTLE_STATUS_CRIT,
	BATTLE_STATUS_DODGE,
	BATTLE_STATUS_SILENCER,

	BATTLE_STATUS_MAX
};

/**
 * unit.c / weapon-slots.c
 *
 * UNIT_WRANK is read-only. Use SetUnitWeaponExp for writes so weapon-type
 * indices are remapped through the class slot table.
 */
int GetUnitWeaponExp(struct Unit *unit, int wtype);
void SetUnitWeaponExp(struct Unit *unit, int wtype, int exp);
#define UNIT_WRANK(unit, wtype) GetUnitWeaponExp((unit), (wtype))

/**
 * cache.c
 */
void GameInit_InitCache(void);

/**
 * U.c
 */
bool IsPointer(uintptr_t a);
bool IsPointerOrNULL(uintptr_t a);

#define read16(addr) *((volatile u16 *)&(addr))
#define write16(addr, val) (*((volatile u16 *)&(ptr)) = (val))

/* The class's HP cap (its maxHP, 60 if 0); enemies 120; Expanded HP 254 */
#define UNIT_MHP_MAX(aUnit) (gpKernelDesignerConfig->expanded_hp ? 254 : (UNIT_FACTION(aUnit) == FACTION_RED ? 120 : ((aUnit)->pClassData->maxHP ? (aUnit)->pClassData->maxHP : 60)))
