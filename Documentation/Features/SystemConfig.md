# System Config

C-SkillSys includes designer-facing configuration patches that let you change important gameplay behavior without editing source code. This page summarizes the main config groups and explains what each option controls.

## Designer config

![image](../Images/SystemConfig1.png)

Use this config table for high-level gameplay toggles, UI behavior, and progression rules.

| Field | Description |
| :---- | :---------- |
| `prep_menu_skills` | Enables Three Houses style skill equipment in the prep screen. If disabled, the skill equip option is removed. |
| `prep_menu_skill_synth` | Enables the skill scroll synthesis menu in prep and on the world map node menu. See [SkillSynthesis](./SkillSynthesis.md). |
| `gen_new_scroll` | Controls what happens when a unit uses a skill scroll while all equipable skill slots are full. |
| `max_equipable_skill` | Maximum number of dynamically equipable skills per unit, from `0` to `7`. |
| `remove_move_path` | Disables move-path calculation and display. This is useful because vanilla move-path display only supports up to 20 steps and can overflow with high-move units. |
| `threat_arrows` | On (the feature is available). While a unit's move is picked, a flashing red arrow from each enemy that could attack the cursor's tile. The Options screen's Threat Arrows row is OFF in a new game; the player turns it on per save. See [ThreatArrows](./ThreatArrows.md). |
| `stat_page_growth_radar` | On. The stat screen's last page, Growths: a radar chart of the unit's growth rates and of its stats against their caps. The Options screen's Growths Page row is ON in a new game; the player can turn the page off per save. Off, there is no page and no row. See [GrowthRadar](./GrowthRadar.md). |
| `pair_up_banim` | On. In battle animations, a pair-up leader's support stands behind the leader in its standing pose. See [PairUpBanim](./PairUpBanim.md). |
| `weapon_traits` | Off. On, weapon traits replace the weapon triangle: sword follow-ups deal 1.2x, spears are effective against cavalry, axe hits deal at least 5, magic is effective against heavy armour. See [WeaponTraits](./WeaponTraits.md). |
| `min_damage_on_hit` | Off. On, every hit that lands deals at least 1 damage, unless a skill nullifies it (Great Shield, Levitate). See [MinimumDamage](./MinimumDamage.md). |
| `alpha_blend_movement_sprites` | While pathfinding (and `remove_move_path` is off), shows a Lex Talionis-style faded MU ghost at the cursor tip. See [TranslucentUnitSprite](./TranslucentUnitSprite.md). |
| `text_box_extension_layout` | Help-box overflow mode: `0` vanilla truncate, `1` extended 5-line, `2` paginated 3-line with A to cycle pages. See [PaginatedHelpBoxes](./PaginatedHelpBoxes.md). |
| `chapter_results_screen` | Off (set to `true` to use it). After a cleared story chapter, before the awards and the save menu, a results screen counts up the chapter's turns, units fielded and lost, foes defeated, damage dealt and taken and funds, names the MVP and stamps a rank (S-D). The Options screen's Chapter Results row (`gPlaySt.config2.chapter_results_off`) is ON in a new game; the player can turn it off per save. Off, there is no screen and no row. Needs `CONFIG_DISTRICT_GUILD` (its counts are the chapter awards'). See [ChapterResults](./ChapterResults.md). |
| `chapter_awards` | Off by default. After a cleared story chapter, an awards screen (MVP, most foes, unscathed) pays guild tokens before the save menu ([Guild Board](./GuildBoard.md#chapter-awards)). |
| `hit_decrease_on_range` | Enables Three Houses style hit loss for long-range attacks. |
| `infinite_durability` | On by default. Weapons never lose uses in battle (`GetWeaponCost` is 0 for them), and their uses are hidden in every item list, forgeable weapons included. Staves and other items keep their uses. |
| `debug_autoload_skills` | Debug option that fills a unit's learned skill list so skills can be freely equipped in the prep screen. |
| `guaranteed_lvup` | If a level-up would grant no stat gains, the kernel retries up to 10 times with a 10% growth bonus. |
| `idle_battle_anims` | On (set to `false` to turn it off). Eirika's Lord battle sprite breathes, crouches and blinks while she stands in battle. Players can also turn it off in Options. See [IdleBattleAnims](./IdleBattleAnims.md). |
| `lvup_stat_bars` | Off (set to `true` to use it). Both level-up windows (the map's and the battle animation's) draw a bar under each stat against its cap; a gain fills it from the old value to the new one with a tick per point, and a stat at its cap is grey (bar and label). The Options screen's Level-Up Bars row (`gPlaySt.config2.lvup_stat_bars_off`) is ON in a new game; the player can turn the bars off per save. Off, there are no bars and no row. See [LvupStatBars](./LvupStatBars.md). |
| `lvup_stat_points` | Points granted per level-up. After the EXP bar, a spend list replaces the level-up screen and the chosen stats apply immediately. `0` keeps vanilla growths and the level-up screen. Any other value replaces both, hides stat-screen growth rates, and limits spending to one point per stat. See [AllocateStatPoints](./AllocateStatPoints.md). |
| `lvup_stat_timing` | Timing minigame after the EXP bar. Each stat lights green bars from the left based on its growth (`10%` per bar; `1–10%` still fills one bar). Press A on a green bar to grant `+1`. Growths of `100%` or more grant extra attempts (`160%` = a guaranteed all-green pass, then 6 bars). `0` is off. Any other value enables it. Overrides `lvup_stat_points` when both are set. See [TimingStatLevelUp](./TimingStatLevelUp.md). |
| `item_stack` | Enables the Stack unit-menu command, which merges duplicate inventory items into one slot if total uses are at most 255. |
| `language_select` | Shows a flag-grid language selector after the boot logos, before the title screen. The choice is saved in SRAM. See [LanguageSelect](./LanguageSelect.md). |
| `unit_page_style` | Controls the display style for stat screen page 1. |
| `skill_page_style` | Controls the display style for stat screen page 3. |
| `gaiden_magic` | Enables Gaiden-style black and white magic. |
| `gaiden_magic_must_be_magic` | Allows non-magic items to appear in Gaiden black/white magic selection. |
| `gaiden_magic_requires_wrank` | If enabled, units that can use a spell may ignore its weapon-rank requirement. |
| `gaiden_magic_ai_use` | Allows enemies to use Gaiden magic during AI phase. |
| `gaiden_magic_three_houses` | Three Houses-style magic: tomes and staves stop being items, player units learn spells from weapon ranks, enemies cast the tomes they carry, and each spell has uses per chapter instead of an HP/MP cost. See [GaidenMagic](./GaidenMagic.md#three-houses-style-magic). |
| `gaiden_magic_learn_by_level` | On. Player units learn spells from their own level lists (`gGaidenPinfoConfigList`) instead of weapon ranks, and each spell a battle teaches shows the New Spell window once the action is over. See [GaidenMagic](./GaidenMagic.md#learning-spells-by-level). |
| `menu_skill_ai_use` | Allows enemies to use menu skills during AI phase after combat and healing logic finishes. |
| `real_time_battle` | Replaces the enemy phase with a real-time clock: AI units act one at a time during the player phase and turns last a fixed time. See [RealTimeBattle](./RealTimeBattle.md). |
| `real_time_enemy_interval_frames` | Default delay between real-time AI actions, in frames. |
| `real_time_turn_frames` | Length of a real-time turn, in frames (`0` = 30 seconds). |
| `rescue_drop_ai_use` | Allows enemies to use rescue and drop as a retreat tool when an adjacent ally is below half HP. |
| `start_map_effects` | Enables the pre-phase Start Map Effects menu and its related hooks. |
| `prestige` | Enables the Prestige system's unit-menu command, the +10% growth bonus per prestige, and the Prestige stars on the left stat-screen page. |
| `class_growths` | Merges each unit's class growths into its personal growths: `0` off, `1` personal + class, `2` average of the two. The promotion screen and Vesly reclass screen preview the growth change for each class (R toggles it). See [ClassGrowths](./ClassGrowths.md). |
| `dim_listener_portraits` | In dialogue, the portraits of characters who aren't speaking dim slightly, and light up again when they speak. See [Listener dimming](./TextEngineRework.md#listener-dimming). |
| `popup_item_icon_shine` | A white glint sweeps across item icons in popups (item got, stolen, infused...) about once a second. See [PopupItemIconShine](./PopupItemIconShine.md). |
| `exceed_portrait_box` | Portraits whose portrait data sets byte `0x1A` to 1 draw two extra 16×16 pieces outside the portrait box. See [ExceedPortraitBox](./ExceedPortraitBox.md). |
| `crit_cutin` | Before a critical hit by a unit with its own portrait, its portrait appears over an electric band in the battle animation, in the style of Lex Talionis' FE7 remake. Off plays critical hits as vanilla. See [CritCutin](./CritCutin.md). |
| `gaiden_magic_skill_extensions` | Wizardry option that enables `gGaidenChaxConfigs` checks. |
| `auto_narrow_font` | Converts ASCII text to narrow font when displaying skill descriptions, skill names, and menu items. |
| `skill_sub_menu_width` | Sets the width of the action menu's Skills submenu. |
| `wrank_bonux_rtext_auto_gen` | Automatically shows weapon-rank battle bonus information in the stat screen when available. |
| `enemy_can_combo_attack` | Allows enemies to participate in combo attacks. |
| `banim_switcher_en` | Enables the Custom Banim Switcher patch. See [BanimFeatures](./BanimFeatures.md). |
| `max_level` | Maximum displayed unit level, from `0` to `25`. |
| `max_level_record` | Maximum total level, including current and hidden level, from `0` to `80`. See [SkillSys.md](./SkillSys.md). |
| `dynamic_weapon_slots` | Enables per-class weapon-type-to-rank-slot mapping so custom types (knives, guns, etc.) can use unused `Unit::ranks` slots. See [DynamicWeaponSlots.md](./DynamicWeaponSlots.md). |
| `stat_screen_allegiance_colors` | Tints the stat screen background blue/red/green/gold from the unit's allegiance. Off uses the vanilla palette. |
| `res_terrain_window` | Shows DEF, RES, and AVO on the map terrain window. Off uses the vanilla DEF/AVO layout. |
| `show_cgs_like_fe7` | Lets `SHOWBG` events pick a 10-split ending CG by index. Off uses the `DisplayCGfx` idx argument only. |
| `max_color_backgrounds` | Enables 224/256-color conversation backgrounds (IDs from `0x38`). Off loads BGs through the vanilla 16-color path. |
| `custom_guide` | Shows the custom Guide command and table. Off hides Guide. |
| `lights_out_game` | Enables the Lights Out minigame. Off skips start and its event reward. |
| `fourth_allegiance` | Enables purple-faction gameplay. Off skips the purple phase; unit RAM/save layout stays expanded. Up to 10 purple units (`CONFIG_UNIT_AMT_FOURTH`); see `Kernel/Wizardry/FourthAllegiance/README.md`. |
| `unit_selection_quotes` | Plays a random voiced clip when a unit is selected. Off skips playback; song-table assets stay installed. |
| `chapter_names` | Draws FE7-style text chapter titles. Off uses vanilla chapter-title graphics. |
| `fe7_mode_select` | Uses the FE7 difficulty-select screen. Off uses vanilla FE8 `NewNewGameDifficultySelect`. |
| `vesly_reclass` | Makes the juna fruit a Heart Seal reclass item. Off uses vanilla juna fruit (name/icon stay Heart Seal). |
| `vesly_notification_window` | Shows map notification toasts. Off skips them; flag hooks stay installed. |
| `vesly_draw_animations` | Plays extra map-action animations. Off keeps vanilla map anims; animation assets stay installed. |
| `last_weapon_hit_crit` | Guarantees a critical on any combat strike whose remaining weapon uses are less than or equal to that hit's durability cost. Covers starting a fight on 1 use and dropping to 1 use mid-battle. Unbreakable, 0xFF-use, and special-slot weapons are excluded. |
| `weapon_rank_skills` | Teaches table skills when a weapon letter rank is reached. Prowess uses this path (Lv1 at D through Lv5 at S). See [WeaponRankSkills](./WeaponRankSkills.md). |

### Skill Scroll Behavior

`gen_new_scroll` uses the following modes.

- `0`: Three Houses style. The new skill is added to the unit's learned skill list and can be equipped later in the prep screen.
- `1`: Older style. The player may remove an existing skill from the unit and generate a new skill scroll.

### Unit Page Style

- `0`: ![image](../Images/SystemConfig1_UnitPage1.png)
- `1`: ![image](../Images/SystemConfig1_UnitPage2.png)

### Skill Page Style

- `0`: ![image](../Images/SystemConfig1_SkillPage1.png)
- `1`: ![image](../Images/SystemConfig1_SkillPage2.png)

## Player options storage (`gPlaySt.config`, `gPlaySt.config2`)

A designer toggle with a player-facing Options row stores the row's value in `gPlaySt` (saved and suspended with it).
`gPlaySt.config` (`struct PlaySt_OptionBits`, `PLAYST + 0x40`) has no spare bit left. `gPlaySt.config2`
(`struct PlaySt_OptionBits2`, `Tools/FE-CLib-Mokha/include/types.h`) is the ten bytes `PLAYST + 0x21`..`0x2A`, after the
first byte of FE7's tactician name, which this build never uses past its first byte:

| Bits | Field | Meaning |
|---|---|---|
| `0x21` bit 0 | `lvup_stat_bars_off` | Level-Up Bars row ([LvupStatBars](./LvupStatBars.md)): 0 = ON |
| `0x21` bit 1 | `chapter_results_off` | Chapter Results row ([ChapterResults](./ChapterResults.md)): 0 = ON |
| `0x21` bits 2-4 | `stat_style` | Stat Screen row |
| `0x21` bit 5 | `idle_battle_anims_off` | Idle Anims row ([IdleBattleAnims](./IdleBattleAnims.md)): 0 = ON |
| `0x21` bits 6-7, `0x22`-`0x2A` | `unused_21_6`, `unused_22[9]` | Free: 2 + 72 = 74 bits |

0 is every `config2` option's default: a new game zeroes the ten bytes (`WriteNewGameSave`, `ModularSaveCore.c`), and
older saves hold 0 there. How to add a row there: [MenuOptions](./MenuOptions.md#config2-more-options-bits).

## Designer config battle

![image](../Images/SystemConfig2.png)

This table controls combat formula tuning.

| Field | Description |
| :---- | :---------- |
| `ATK percentage in AS calc` | Changes attack speed decay from `weight - con` to `weight - (con + atk * percentage)`. |
| `HP drain percentgae for nosferatu` | Sets the default HP drain percentage for Nosferatu-style effects. This has lower priority than the [kernel item config table](../Data/BattleSys/WeaponHpDrain.c). |
| `AVO deacy for riders indorr` | Applies an avoid penalty to mounted units indoors. |
| `CRIT damage correction rate` | Sets critical hit damage percentage. |
| `Critical rate bonus for cavalry` | Applies a crit rate adjustment to cavalry classes. |
| `Critical rate bonus on attributes bit` | Grants a crit bonus if the Myrmidon/Swordmaster bit in `Ability3` is set. |
| `combo_base_damage` | Base damage used in combo-attack calculations. |
| `combo_additional_damage_en` | Enables the additive combo damage term. |
| `combo_additional_damage_perc` | Percentage multiplier used for the additive combo damage term. |
| `battle_followup_speed_threshold` | Configurable value for vanilla `BATTLE_FOLLOWUP_SPEED_THRESHOLD`. |
| `weapon_trait_sword_followup_perc` | With `weapon_traits` on: a sword follow-up's damage in percent (120). See [WeaponTraits](./WeaponTraits.md). |
| `weapon_trait_axe_min_damage` | With `weapon_traits` on: the least damage an axe hit deals (5). See [WeaponTraits](./WeaponTraits.md). |

### Combo Attack Formula

If combo bonus damage is enabled, combo attack damage is calculated as:

`combo_base_damage + [atk - def] * combo_additional_damage_perc% * !!combo_additional_damage_en`

## Skill misc infos

![image](../Images/SystemConfig3.png)

This table lets designers tune skill-specific numeric values. The meaning of each entry depends on the skill that reads it.

Be careful when changing these values. They are lower-level balance and behavior controls, and incorrect values can introduce bugs.
