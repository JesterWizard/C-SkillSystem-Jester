MAKEFLAGS += --no-print-directory

include configs.mk

ifeq ($(CONFIG_KERNEL_ONLY), 1)
	MAIN := main-kernel.event
else
	MAIN := main.event
endif

FE8_CHX := fe8-kernel-$(CONFIG_VERSION).gba
FE8_GBA := fe8.gba

TOOL_DIR := Tools
LIB_DIR  := $(TOOL_DIR)/FE-CLib-Mokha
FE8_REF  := $(LIB_DIR)/reference/fireemblem8.ref.o
FE8_SYM  := $(LIB_DIR)/reference/fireemblem8.sym

LINK_DIR := include/link
EXT_REF  := $(LINK_DIR)/usr-defined.s
RAM_REF  := $(LINK_DIR)/config-memmap.s

WIZARDRY_DIR := Kernel
CONTENTS_DIR := Contents
GAMEDATA_DIR := Data
CAMPAIGN_DIR := CustomCampaign

HACK_DIRS := $(LINK_DIR) $(WIZARDRY_DIR) $(CONTENTS_DIR) $(GAMEDATA_DIR) $(CAMPAIGN_DIR)

SKILLS_ENUM_DIR  := include/constants
SKILLS_ENUM_SRC := $(SKILLS_ENUM_DIR)/skills-equip.enum.txt
SKILLS_ENUM_SRC += $(SKILLS_ENUM_DIR)/skills-class.enum.txt
SKILLS_ENUM_SRC += $(SKILLS_ENUM_DIR)/skills-person.enum.txt
SKILLS_ENUM_SRC += $(SKILLS_ENUM_DIR)/skills-item.enum.txt

# Committed build outputs (tracked .lyn.event files, grit outputs, Tools/cloud/protected-outputs.txt) stay as
# committed unless their source is modified (Tools/scripts/protected-outputs.py): another compiler makes different
# .lyn.event output, and rewriting them would block git pull. make PROTECT_OUTPUTS=0 rebuilds them all (e.g. after a
# header change).
PROTECT_OUTPUTS ?= 1

ifeq ($(PROTECT_OUTPUTS),1)
PROTECT_ARGS = $$(cat .cache_dir/protected-args.txt)
# -W main.event when a kept file is newer than the ROM; for the ROM's make only, or it is assembled twice
ROM_ARGS = $$(cat .cache_dir/rom-args.txt)
else
PROTECT_ARGS =
ROM_ARGS =
endif

# post_chax is skipped when it already ran on this ROM (each make reads the makefile, which takes seconds)
all:
ifeq ($(PROTECT_OUTPUTS),1)
	@mkdir -p .cache_dir
	@python3 Tools/scripts/protected-outputs.py --make-args --rom $(FE8_CHX) --rom-args .cache_dir/rom-args.txt > .cache_dir/protected-args.txt || exit 1
endif
	@$(MAKE) $(PROTECT_ARGS) pre_build	|| exit 1
	@$(MAKE) $(PROTECT_ARGS) $(ROM_ARGS) chax	|| exit 1
	@if [ ! $(POST_CHAX_DONE) -nt $(FE8_CHX) ]; then $(MAKE) $(PROTECT_ARGS) post_chax || exit 1; fi

CACHE_DIR := .cache_dir
$(shell mkdir -p $(CACHE_DIR) > /dev/null)

CLEAN_FILES :=
CLEAN_PNG_FILES :=
CLEAN_DIRS  := $(CACHE_DIR) .release_dir $(shell find -name __pycache__)
CLEAN_BUILD :=

# =========
# = Tools =
# =========

ifeq ($(OS),Windows_NT)
	$(error "need linux environment, abort)
endif

ifeq ($(strip $(DEVKITPRO)),)
	$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitpro)
endif

ifeq ($(strip $(DEVKITARM)),)
	$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM)
endif

TOOLCHAIN ?= $(DEVKITARM)
ifneq (,$(TOOLCHAIN))
	export PATH := $(TOOLCHAIN)/bin:$(PATH)
endif

ifeq ($(CONFIG_LONG_CALL), 1)
	LYN_LONG_CALL := -longcalls
	GCC_LONG_CALL := -mlong-calls
else
	LYN_LONG_CALL :=
	GCC_LONG_CALL :=
endif

PREFIX  ?= arm-none-eabi-
CC      := $(PREFIX)gcc
AS      := $(PREFIX)as
OBJCOPY := $(PREFIX)objcopy

EA_DIR            ?= $(TOOL_DIR)/EventAssembler
EA_WIN_DIR        := $(TOOL_DIR)/EventAssembler_win

ifeq ($(CONFIG_EA_WIN), 1)
	EA := wine "$(EA_WIN_DIR)/ColorzCore.exe"
else
	EA := $(EA_DIR)/ColorzCore
endif

PARSEFILE         := $(EA_DIR)/Tools/ParseFile
PNG2DMP           := $(EA_DIR)/Tools/Png2Dmp
COMPRESS          := $(EA_DIR)/Tools/compress
PORTRAITFORMATTER := $(EA_DIR)/Tools/PortraitFormatter
LYN               := $(EA_DIR)/Tools/lyn
EA_DEP            := $(EA_DIR)/ea-dep

LYN_PROTECTOR := $(TOOL_DIR)/scripts/lynjump-protector.sh
LYN_DETECTOR  := python3 $(TOOL_DIR)/scripts/lynjump-detector.py

GRIT := $(DEVKITPRO)/tools/bin/grit
LZSS := $(DEVKITPRO)/tools/bin/gbalzss

GRITLZ77ARGS      := -gu 16 -gzl -gB 4 -p! -m! -ft bin -fh!
GRIT4BPPARGS      := -gu 16 -gB 4 -p! -m! -ft bin -fh!
GRIT2BPPARGS      := -gu 16 -gb -gB 2 -p! -m! -ft bin -fh!
GRITPALETTEARGS	  := -g! -m! -p -ft bin -fh!
MAPPALETTEARGS    := -pn 160
BTLPALETTEARGS    := -pn 80

# ========
# = Main =
# ========

PRE_BUILD ?=
# The title screen's build date, included by BuildVersionTitleScreen_Installer.event. Written only when the date
# changes (a new file time would reassemble the ROM on every build); untracked, so a build leaves git clean.
BUILD_DATE_EVENT := Kernel/Wizardry/BuildVersionTitleScreen/BuildDate.event
BUILD_DATE_LINE := String("$(shell date +%d/%m/%Y)") ; BYTE 0 // BUILD_DATE

build_version_title_screen_date:
	@if [ "$$(cat $(BUILD_DATE_EVENT) 2>/dev/null)" != '$(BUILD_DATE_LINE)' ]; then \
		echo "[GEN]	$(BUILD_DATE_EVENT)"; echo '$(BUILD_DATE_LINE)' > $(BUILD_DATE_EVENT); fi

# A fresh clone: ea-dep lists it as a ROM dependency before pre_build has written it
$(BUILD_DATE_EVENT):
	@echo '$(BUILD_DATE_LINE)' > $@

PRE_BUILD += build_version_title_screen_date

.PHONY: build_version_title_screen_date

chax: $(PRE_BUILD) $(FE8_CHX)

EA_FLAG := A FE8

ifeq ($(CONFIG_EA_WERR), 1)
	EA_FLAG += -werr
endif

$(FE8_CHX): $(MAIN) $(FE8_GBA) $(FE8_SYM) $(shell $(EA_DEP) $(MAIN) -I $(EA_DIR) --add-missings)
	@echo "[GEN]	$@"
	@cp -f $(FE8_GBA) $(FE8_CHX)
	@$(EA) $(EA_FLAG) -input:$(MAIN) -output:$(FE8_CHX) --nocash-sym || { rm -f $(FE8_CHX); exit 1; }

CLEAN_FILES += $(FE8_CHX)

# ============
# = Wizardry =
# ============

INC_DIRS := include include/kernel $(LIB_DIR)/include
INC_FLAG := $(foreach dir, $(INC_DIRS), -I $(dir))

ARCH    := -mcpu=arm7tdmi -mthumb -mthumb-interwork
CFLAGS  := $(ARCH) $(INC_FLAG) -Wall -Wextra -Werror -Wno-unused-parameter -O2 -mtune=arm7tdmi
ASFLAGS := $(ARCH) $(INC_FLAG)

# For new version on DEVKITARM
CFLAGS += -std=gnu99
# CFLAGS += -fno-inline -finline-functions

# Use $@ so Kernel/%.o deps point at Kernel/.../foo.o (not Wizardry/.../foo.o).
# Use the full target path in the .d name so same-basename files cannot clobber each other.
CDEPFLAGS = -MMD -MT "$@" -MT "$(basename $@).asm" -MF "$(CACHE_DIR)/$(subst /,_,$@).d" -MP
SDEPFLAGS = --MD "$(CACHE_DIR)/$(subst /,_,$@).d"

LYN_REF := $(EXT_REF:.s=.o) $(RAM_REF:.s=.o) $(FE8_REF)

ifeq ($(CONFIG_STRIP_O),1)
define lyn_strip_o
	@rm -f $(1)
endef
else
define lyn_strip_o
endef
endif

# Kernel dir: in-bl range hack
Kernel/%.o: Kernel/%.c
	@echo "[CC ]	$@"
	@$(CC) $(CFLAGS) $(GCC_LONG_CALL) $(CDEPFLAGS) -g -c $< -o $@

Kernel/Wizardry/%.asm: Kernel/Wizardry/%.c
	@echo "[SKIP]	$@"

Kernel/%.asm: Kernel/%.c
	@echo "[CC ]	$@"
	@$(CC) $(CFLAGS) $(GCC_LONG_CALL) $(CDEPFLAGS) -S $< -o $@ -fverbose-asm

Kernel/%.lyn.event: Kernel/%.c $(LYN_REF) $(FE8_SYM)
	@echo "[CC ]	$<"
	@$(CC) $(CFLAGS) $(GCC_LONG_CALL) $(CDEPFLAGS) -g -c $< -o $(@:.lyn.event=.o)
	@echo "[LYN]	$@"
	@$(LYN) $(LYN_LONG_CALL) $(@:.lyn.event=.o) $(LYN_REF) > $@
	@$(LYN_PROTECTOR) $@ $(FE8_SYM) >> $@
	$(call lyn_strip_o,$(@:.lyn.event=.o))

# Custom campaign chapters: keep .o out of source folders
CAMPAIGN_OBJ = $(CACHE_DIR)/$(subst /,_,$(patsubst %.c,%,$<)).o

$(CAMPAIGN_DIR)/%.lyn.event: $(CAMPAIGN_DIR)/%.c $(LYN_REF) $(FE8_SYM)
	@echo "[CC ]	$<"
	@$(CC) $(CFLAGS) -mlong-calls $(CDEPFLAGS) -g -c $< -o $(CAMPAIGN_OBJ)
	@echo "[LYN]	$@"
	@$(LYN) -longcalls $(CAMPAIGN_OBJ) $(LYN_REF) > $@
	@$(LYN_PROTECTOR) $@ $(FE8_SYM) >> $@
	$(call lyn_strip_o,$(CAMPAIGN_OBJ))

# Rebuild chapter events when sibling data files change (also tracked via -MMD)
.SECONDEXPANSION:
$(CAMPAIGN_DIR)/Chapters/%/events/events.lyn.event: $$(wildcard $(CAMPAIGN_DIR)/Chapters/%/events/units.c) $$(wildcard $(CAMPAIGN_DIR)/Chapters/%/events/redas.c) $$(wildcard $(CAMPAIGN_DIR)/Chapters/%/events/traps.c)

# Others: long call
%.lyn.event: %.c $(LYN_REF) $(FE8_SYM)
	@echo "[CC ]	$<"
	@$(CC) $(CFLAGS) -mlong-calls $(CDEPFLAGS) -g -c $< -o $(@:.lyn.event=.o)
	@echo "[LYN]	$@"
	@$(LYN) -longcalls $(@:.lyn.event=.o) $(LYN_REF) > $@
	@$(LYN_PROTECTOR) $@ $(FE8_SYM) >> $@
	$(call lyn_strip_o,$(@:.lyn.event=.o))

# Assembly objects that still need lyn (do not strip: lyn.event depends on the .o)
%.lyn.event: %.o $(LYN_REF) $(FE8_SYM)
	@echo "[LYN]	$@"
	@$(LYN) -longcalls $< $(LYN_REF) > $@
	@$(LYN_PROTECTOR) $@ $(FE8_SYM) >> $@

%.o: %.c
	@echo "[CC ]	$@"
	@$(CC) $(CFLAGS) -mlong-calls $(CDEPFLAGS) -g -c $< -o $@

%.asm: %.c
	@echo "[CC ]	$@"
	@$(CC) $(CFLAGS) -mlong-calls $(CDEPFLAGS) -S $< -o $@ -fverbose-asm

# Common
%.dmp: %.o
	@echo "[GEN]	$@"
	@$(OBJCOPY) -S $< -O binary $@

%.o: %.s
	@echo "[AS ]	$@"
# @$(CC) $(CFLAGS) $(CDEPFLAGS) -g -c $< -o $@
	@$(AS) $(ASFLAGS) $(SDEPFLAGS) -I $(dir $<) $< -o $@

# Avoid make deleting objects it thinks it doesn't need anymore
# Without this make may fail to detect some files as being up to date
.PRECIOUS: %.o;

# Not for a plain make (all), which only runs the stages, nor for pre_build, which compiles nothing (it makes headers
# from text, graphics and enums): reading the dependency files takes about a second each time
ifneq ($(filter-out all pre_build,$(or $(MAKECMDGOALS),all)),)
-include $(wildcard $(CACHE_DIR)/*.d)
endif

CFILES := $(shell find $(HACK_DIRS) -type f -name '*.c')
CLEAN_FILES += $(CFILES:.c=.o) $(CFILES:.c=.asm) $(CFILES:.c=.dmp) $(CFILES:.c=.lyn.event)

SFILES := $(shell find $(HACK_DIRS) -type f -name '*.s')
CLEAN_FILES += $(SFILES:.s=.o) $(SFILES:.s=.dmp) $(SFILES:.s=.lyn.event)

# =========
# = Texts =
# =========
TEXTS_DIR   := $(CONTENTS_DIR)/Texts
# The rewritten game's text sources are included by Contents/Texts/Source/kernel.txt.
TEXT_SOURCE := $(shell find $(TEXTS_DIR) $(CAMPAIGN_DIR)/Text $(CAMPAIGN_DIR)/Chapters -type f -name '*.txt')

export TEXT_DEF := $(TEXTS_DIR)/build/msgs.h

text: $(TEXT_DEF)
PRE_BUILD += text

$(TEXT_DEF): $(TEXT_SOURCE) $(TEXTS_DIR)/Scripts/textprocess-chax.py
	@$(MAKE) -C $(TEXTS_DIR)

CLEAN_BUILD += $(TEXTS_DIR)

# ===========
# = Gallery =
# ===========
# The Gallery's thumbnails (Documentation/Features/Gallery.md), made from the clean ROM and the CG .dmp files.
# Build output: EA_DEP lists the .bin (Data/Gallery/Gallery.event), so the ROM depends on it.
GALLERY_THUMBS := $(GAMEDATA_DIR)/Gallery/GalleryThumbs.bin
GALLERY_BG_DIR := $(WIZARDRY_DIR)/Wizardry/Backgrounds_224_256_Colors/gfx/BG

$(GALLERY_THUMBS): $(GAMEDATA_DIR)/Gallery/Gallery.c $(GALLERY_BG_DIR)/BG.event $(TOOL_DIR)/gallery/thumbs.py $(FE8_GBA) $(shell find $(GALLERY_BG_DIR) -name '*.dmp')
	@echo "[GEN]	$@"
	@python3 $(TOOL_DIR)/gallery/thumbs.py $(FE8_GBA) $(GAMEDATA_DIR)/Gallery/Gallery.c $(GALLERY_BG_DIR)/BG.event $@

CLEAN_FILES += $(GALLERY_THUMBS)

# =====================
# = Idle battle anims =
# =====================
# Made from the clean ROM, and from the hand-painted frames in Tools/banim/idle_frames where an idle has them
# (Documentation/Features/IdleBattleAnims.md). The output is committed. The folders are listed too, so that removing
# a PNG rebuilds it.
IDLE_DATA := $(WIZARDRY_DIR)/Wizardry/IdleBattleAnims/Data/IdleBattleAnimData.event
IDLE_FRAMES := $(wildcard $(TOOL_DIR)/banim/idle_frames $(TOOL_DIR)/banim/idle_frames/* $(TOOL_DIR)/banim/idle_frames/*/*)

$(IDLE_DATA): $(TOOL_DIR)/banim/idle_anims.py $(IDLE_FRAMES) | $(FE8_GBA)
	@echo "[GEN]	$@"
	@python3 $(TOOL_DIR)/banim/idle_anims.py $(FE8_GBA)

PRE_BUILD += $(IDLE_DATA)

# ============
# = Spritans =
# ============

PNG_FILES := $(shell find $(HACK_DIRS) -type f -name '*.png')
TSA_FILES := $(shell find $(HACK_DIRS) -type f -name '*.tsa')

%.4bpp: %.png
	@echo "[GEN]	$@"
	@cd $(dir $<) && $(GRIT) $(notdir $<) $(GRIT4BPPARGS)
	@mv $(basename $<).img.bin $@

%.gbapal: %.png
	@echo "[GEN]	$@"
	@cd $(dir $<) && $(GRIT) $(notdir $<) $(GRITPALETTEARGS)
	@mv $(basename $<).pal.bin $@

%.lz: %
	@echo "[LZ ]	$@"
	@$(LZSS) e $< $@

%.lz77: %.png
	@echo "[LZ ]	$@"
	@cd $(dir $<) && $(GRIT) $(notdir $<) $(GRITLZ77ARGS)
	@mv $(basename $<).img.bin $@

CLEAN_PNG_FILES += $(PNG_FILES:.png=.gbapal) $(PNG_FILES:.png=.4bpp) $(PNG_FILES:.png=.4bpp.lz)
CLEAN_PNG_FILES += $(PNG_FILES:.png=.lz77)
CLEAN_PNG_FILES += $(TSA_FILES:.tsa=.tsa.lz)

%.img.bin %.map.bin %.pal.bin: %.png
	@echo "[GEN]	$@"
	@$(GRIT) $< -gB 4 -gzl -m -mLf -mR4 -mzl -pn 16 -ftb -fh! -o $@

CLEAN_PNG_FILES += $(PNG_FILES:.png=.img.bin) $(PNG_FILES:.png=.map.bin) $(PNG_FILES:.png=.pal.bin)

# ============
# = EfxAnims =
# ============

EFX_ANIM_DIR := Contents/EfxAnim
EFX_ANIMTOR  := python3 $(EFX_ANIM_DIR)/Scripts/efx-anim-creator.py

EFX_SCRIPTS  := $(shell find $(HACK_DIRS) -type f -name '*.efx.txt')
EFX_SCR_DEPS := $(EFX_SCRIPTS:.efx.txt=.efx.txt.d)
EFX_TARGET   := $(EFX_SCRIPTS:.efx.txt=.efx.event)

%.efx.event: %.efx.txt
	@echo "[GEN]	$@"
	@$(EFX_ANIMTOR) $< > $@

%.efx.txt.d: %.efx.txt
	@echo -n "$(patsubst %.efx.txt, %.efx.event, $<): " > $@
	@$(EFX_ANIMTOR) $< --list-files >> $@

-include $(EFX_SCR_DEPS)

efx: $(EFX_TARGET)
PRE_BUILD += efx

CLEAN_BUILD += $(EFX_ANIM_DIR)
# CLEAN_FILES += $(EFX_SCR_DEPS) $(EFX_TARGET)

# =======
# = GFX =
# =======

GFX_DIR     := Contents/Gfx
GFX_SOURCES := $(shell find $(GFX_DIR)/Sources -type f -name '*.png')

GFX_HEADER := $(GFX_DIR)/GfxDefs.h

gfx: $(GFX_HEADER)
PRE_BUILD += gfx

$(GFX_HEADER): $(GFX_SOURCES)
	@$(MAKE) -C $(GFX_DIR)

CLEAN_BUILD += $(GFX_DIR)
CLEAN_FILES += $(GFX_HEADER)

# ==========
# = Banims =
# ==========

BANIM_DIR := $(CONTENTS_DIR)/Banim

%.banim.event: %.banim.txt
	@$(MAKE) -f $(BANIM_DIR)/makefile $@

CLEAN_BUILD += $(BANIM_DIR)

# =========
# = Glyph =
# =========
FONT_DIR := Fonts

GLYPH_INSTALLER := $(FONT_DIR)/GlyphInstaller.event
GLYPH_DEPS := $(FONT_DIR)/FontList.txt
GLYPH_DEPS += include/configs/configs.h
GLYPH_DEPS += $(wildcard $(FONT_DIR)/Glyph/*/*.png $(FONT_DIR)/Glyph/*/*.txt)

font: $(GLYPH_INSTALLER)

$(GLYPH_INSTALLER): $(GLYPH_DEPS)
	@$(MAKE) -C $(FONT_DIR)

%_font.img.bin: %_font.png
	@echo "[GEN]	$@"
	@$(GRIT) $< -gB2 -p! -tw16 -th16 -ftb -fh! -o $@

PRE_BUILD   += font
CLEAN_BUILD += $(FONT_DIR)

# ========
# = ENUM =
# ========

ENUM2H := $(TOOL_DIR)/scripts/enum2h.py
ENUM2C := $(TOOL_DIR)/scripts/enum2combo.py

SKILLS_COMBO_DIR := Patches

SKILLS_ENUM_HEADER := $(SKILLS_ENUM_DIR)/skills.h
SKILLS_ENUM_EVENT  := $(SKILLS_ENUM_DIR)/skills.event

enum: $(SKILLS_ENUM_HEADER) $(SKILLS_ENUM_EVENT)

$(SKILLS_ENUM_HEADER): $(SKILLS_ENUM_SRC)
	@echo "[GEN]	$(SKILLS_ENUM_HEADER)"
	@echo "#pragma once" > $(SKILLS_ENUM_HEADER)
	@echo -n "\n// Auto generated, do NOT change this file!\n// see: https://github.com/FireEmblemUniverse/fe8u-cskillsys/blob/main/docs/SkillSys.md\n\n" >> $(SKILLS_ENUM_HEADER)
ifeq ($(CONFIG_CI_NO_SKILL_TEST), 0)
	@python3 $(ENUM2H) 0x000 $(SKILLS_ENUM_DIR)/skills-equip.enum.txt 	>> $(SKILLS_ENUM_HEADER)
	@python3 $(ENUM2C) 0x000 $(SKILLS_ENUM_DIR)/skills-equip.enum.txt 	>  $(SKILLS_COMBO_DIR)/combo.skills_equip.txt
	@python3 $(ENUM2C) 0x000 $(SKILLS_ENUM_DIR)/skills-equip.enum.txt 	>  $(SKILLS_COMBO_DIR)/combo.skills.txt
else
	@echo "[WARNNING] ======================================"
	@echo "[WARNNING] ======================================"
	@echo "[WARNNING] Build on removing all skills for debug"
	@echo "[WARNNING] ======================================"
	@echo "[WARNNING] ======================================"
endif

$(SKILLS_ENUM_EVENT): $(SKILLS_ENUM_HEADER)
	@echo "[GEN]	$(SKILLS_ENUM_EVENT)"
	@printf '%s\n' '#ifndef SKILLS_EVENT' '#define SKILLS_EVENT' '' '// Auto generated from skills.h for Event Assembler.' '' > $(SKILLS_ENUM_EVENT)
	@grep '^#define SID_' $(SKILLS_ENUM_HEADER) >> $(SKILLS_ENUM_EVENT)
	@printf '%s\n' '' '#endif /* SKILLS_EVENT */' >> $(SKILLS_ENUM_EVENT)

PRE_BUILD += enum
CLEAN_FILES += $(SKILLS_ENUM_HEADER)
CLEAN_FILES += $(SKILLS_ENUM_EVENT)
CLEAN_FILES += Patches/combo.skills.txt
CLEAN_FILES += Patches/combo.skills_equip.txt
CLEAN_FILES += Patches/combo.skills_class.txt
CLEAN_FILES += Patches/combo.skills_person.txt
CLEAN_FILES += Patches/combo.skills_item.txt

# =============
# = POST-CHAX =
# =============

CHAX_SYM := $(FE8_CHX:.gba=.sym)
CHAX_REFS := $(FE8_CHX:.gba=.ref.s)
CHAX_REFE := $(FE8_CHX:.gba=.ref.event)
CHAX_NUPS := $(FE8_CHX:.gba=.ups)

SKILL_INFO_DOC := ./docs/SkillInfo.md

# Its checks run once per ROM: in a release build the .ups marks that, otherwise a stamp file (all skips post_chax
# when it is newer than the ROM)
ifeq ($(CONFIG_RELEASE_COMPILATION), 1)
POST_CHAX_DONE := $(CHAX_NUPS)
else
POST_CHAX_DONE := $(CACHE_DIR)/post_chax.done
endif

post_chax: $(POST_CHAX_DONE) # $(SKILL_INFO_DOC)
skill_info: $(SKILL_INFO_DOC)

$(SKILL_INFO_DOC): $(SKILLS_ENUM_SRC) $(GFX_SOURCES) $(TEXT_SOURCE) Data/SkillSys/Source/SkillInfo.c
	@echo "[GEN]	$(SKILL_INFO_DOC)"
	@python3 $(TOOL_DIR)/scripts/dump_skill_info.py > $(SKILL_INFO_DOC)

$(POST_CHAX_DONE): $(FE8_CHX)
	@echo "[SEC]	Lyn-jump detection..."
	@$(LYN_DETECTOR) || exit 1
	@echo "[SEC]	Lyn-jump detection passed"

ifeq ($(CONFIG_RELEASE_COMPILATION), 1)

	@echo "[GEN]	$(CHAX_REFS)"
	@echo  '@ Auto generated at $(shell date "+%Y-%m-%d %H:%M:%S")' > $(CHAX_REFS)
	@cat $(TOOL_DIR)/scripts/refs-preload.txt >> $(CHAX_REFS)
	@nm $(EXT_REF:.s=.o) | python3 $(TOOL_DIR)/scripts/nm2refs.py >> $(CHAX_REFS)
	@nm $(RAM_REF:.s=.o) | python3 $(TOOL_DIR)/scripts/nm2refs.py >> $(CHAX_REFS)
	@python3 $(TOOL_DIR)/scripts/sym2refs.py $(CHAX_SYM) >> $(CHAX_REFS)

	@echo "[GEN]	$(CHAX_REFE)"
	@echo '// Auto generated at $(shell date "+%Y-%m-%d %H:%M:%S")' > $(CHAX_REFE)
	@nm $(EXT_REF:.s=.o) | python3 $(TOOL_DIR)/scripts/nm2refe.py >> $(CHAX_REFE)
	@nm $(RAM_REF:.s=.o) | python3 $(TOOL_DIR)/scripts/nm2refe.py >> $(CHAX_REFE)
	@echo "PUSH" >> $(CHAX_REFE)
	@python3 $(TOOL_DIR)/scripts/sym2refe.py $(CHAX_SYM) >> $(CHAX_REFE)
	@echo "POP" >> $(CHAX_REFE)

	@nm $(EXT_REF:.s=.o) | python3 $(TOOL_DIR)/scripts/nm2sym.py >> $(CHAX_SYM)
	@nm $(RAM_REF:.s=.o) | python3 $(TOOL_DIR)/scripts/nm2sym.py >> $(CHAX_SYM)

	@echo "[GEN]	$(CHAX_NUPS)"
	@python3 $(TOOL_DIR)/scripts/ups.py make $(FE8_GBA) $(FE8_CHX) $(CHAX_NUPS)
endif

	@cat $(FE8_SYM) >> $(CHAX_SYM)
	@cat $(CHAX_SYM) | python3 $(TOOL_DIR)/scripts/sym_modify.py | sponge $(CHAX_SYM)
	@echo "Done!"
	@touch $@

CLEAN_FILES += $(CHAX_SYM) $(CHAX_REFS) $(CHAX_REFE) $(CHAX_NUPS)

# =============
# = RAM USAGE =
# =============
COMMON_WIZARDRY_SAVE_DATA := ./Kernel/Wizardry/SaveData
CONFIGS_H := ./include/configs/configs.h

ramcheck:
	@python3 $(TOOL_DIR)/FE-PyTools/ram-memory-usage.py \
		$(LINK_DIR)/config-memmap.s \
		$(COMMON_WIZARDRY_SAVE_DATA)/data.event \
		$(CONFIGS_H)

savecheck:
	@python3 $(TOOL_DIR)/FE-PyTools/save-memory-usage.py \
		$(COMMON_WIZARDRY_SAVE_DATA)/data.event \
		$(CONFIGS_H)
# ========
# = MISC =
# ========
NONSEC_RELOC     := Preload/Reloc.event
FAKE_NOSEC_RELOC := Kernel/fake-nonsec-reloc.event

$(FAKE_NOSEC_RELOC): $(NONSEC_RELOC)
	@echo "[GEN]	$(FAKE_NOSEC_RELOC)"
	@echo "// Auto generated" > $@
	@cat $< | sed 's/POIN /\nORG CURRENTOFFSET+4 \/\/ POIN /g; s/WORD /\nORG CURRENTOFFSET+4 \/\/ WORD /g' >> $@

CLEAN_FILES += $(FAKE_NOSEC_RELOC)

fake_reloc: $(FAKE_NOSEC_RELOC)
PRE_BUILD += fake_reloc

# =============
# = PRE-BUILD =
# =============
pre_build: $(PRE_BUILD)

# ==============
# = MAKE CLEAN =
# ==============

# misc
CLEAN_FILES += $(shell find $(HACK_DIRS) -type f -name '*.EXPERIMENTAL-checkpatch-fixes')

# clean_basic:
# 	@rm -f $(CLEAN_FILES)
# 	@rm -f $(CLEAN_PNG_FILES)
# 	@rm -rf $(CLEAN_DIRS)

# clean:
# 	@for i in $(CLEAN_BUILD); do if test -e $$i/makefile ; then echo "Clean $$i .."; $(MAKE) -f $$i/makefile clean || { exit 1;} fi; done;
# 	@$(MAKE) clean_basic
# 	@echo "All cleaned .."

clean_basic:
	@find . -type f -name '*.o' -print0 | xargs -0 rm -f
	@find . -type d -name 'temp*' -print0 | xargs -0 rm -rf

clean:
	@for i in $(CLEAN_BUILD); do if test -e $$i/makefile ; then $(MAKE) -f $$i/makefile clean || { exit 1;} fi; done;
	@$(MAKE) clean_basic
	@echo "Kernel cleaned .."



# ==============================
# = UnitSelectionSFX Installer =
# ==============================
UNIT_SFX_DIR := ./Kernel/Wizardry/UnitSelectionSFX
UNIT_SFX_SCRIPT := ./Tools/voice/vc2.py
UNIT_SFX_EVENT := $(UNIT_SFX_DIR)/UnitSelectionSFX_Installer.event

# =================================
# = Terper voice song ID assigner =
# =================================
VOICE_SONG_SCRIPT := ./$(CAMPAIGN_DIR)/Music/assign_voice_song_ids.py

.PHONY: assign_voice_songs
assign_voice_songs:
	@python3 $(VOICE_SONG_SCRIPT)

.PHONY: rebuild_unit_sfx clean_unit_sfx
rebuild_unit_sfx:
	@echo "Encoding new quotes and regenerating the UnitSelectionSFX installer..."
	@python3 $(UNIT_SFX_SCRIPT) gen-unit --keep
	@echo "Installer generated: $(UNIT_SFX_EVENT)"

.PHONY: rebuild_msg_indexes
rebuild_msg_indexes:
	@echo "Removing Texts build directory..."
	@rm -rf $(TEXTS_DIR)/build
	@echo "Rebuilding Texts..."
	@$(MAKE)

.PHONY: rebuild_font_indexes
rebuild_font_indexes:
	@echo "Removing font glyph installer..."
	@rm -f $(GLYPH_INSTALLER)
	@echo "Rebuilding font indexes..."
	@$(MAKE)
