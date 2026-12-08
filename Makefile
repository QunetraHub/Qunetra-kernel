# /*
#  * Copyright (c) 2026 Qunerum
#  *
#  * This file is part of Qunetra.
#  *
#  * Qunetra is free software: you can redistribute it and/or modify
#  * it under the terms of the GNU General Public License as published by
#  * the Free Software Foundation, either version 3 of the License, or
#  * (at your option) any later version.
#  *
#  * Qunetra is distributed in the hope that it will be useful,
#  * but WITHOUT ANY WARRANTY; without even the implied warranty of
#  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
#  * GNU General Public License for more details.
#  *
#  * You should have received a copy of the GNU General Public License
#  * along with Qunetra. If not, see <https://www.gnu.org/licenses/>.
#  */

PRT_MODE        ?= 3 # 1 - per file | 2 - per ext | 3 - per ext (better)
PRT_SLIDER_SIZE ?= 20 # only for PRT_MODE 2 & 3
# = = = = = = = = = = = = = = = = = = = =
CC           = gcc
ASM          = nasm
QCP          = ./qcp
# = = = = = = = = = = = = = = = = = = = =
BIN_DIR      = .bin
OBJ_DIR      = .obj
ISO_DIR      = iso
ISO          = qunetra.iso
KERNEL       = $(BIN_DIR)/kernel.bin
IMG          = qunetra.img
IMG_SIZE     = 64 # MiB
# = = = = = = = = = = = = = = = = = = = =
WIDTH        = 1280
HEIGHT       = 720
# = = = = = = = = = = = = = = = = = = = =
STORAGE_TYPE = AHCI # ATA / AHCI



CFLAGS   = -std=gnu99 -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin -mgeneral-regs-only -fcf-protection=none -O2 -Wall -Wextra -I. -Iinclude
ASMFLAGS = -f elf32
LDFLAGS  = -m32 -nostdlib -no-pie -T qunetra/boot/linker.ld
QCPFLAGS = -cie -mir
NET_ARGS = -netdev user,id=net0 -device e1000,netdev=net0

rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

C_SRCS   = $(call rwildcard,.,*.c)
ASM_SRCS = $(call rwildcard,.,*.asm)
QCP_SRCS = $(call rwildcard,.,*.qcp)

OBJ_C   = $(patsubst ./%.c, $(OBJ_DIR)/%.o, $(C_SRCS))
OBJ_ASM = $(patsubst ./%.asm, $(OBJ_DIR)/%_asm.o, $(ASM_SRCS))
OBJ_QCP = $(patsubst ./%.qcp, $(OBJ_DIR)/%_qcp.o, $(QCP_SRCS))
OBJECTS = $(OBJ_ASM) $(OBJ_C) $(OBJ_QCP)

CLR_ESC    = \033[1;38;5;
BRACKET    = $(CLR_ESC)240m
TEXT       = $(CLR_ESC)246m
LIGHT_TEXT = $(CLR_ESC)250m
GREEN      = $(CLR_ESC)34m
SIZE_COLOR = $(CLR_ESC)214m
C_COLOR    = $(CLR_ESC)39m
ASM_COLOR  = $(CLR_ESC)99m
QCP_COLOR  = $(CLR_ESC)176m

define CHECK_TOOL
	@if ! command -v $(1) >/dev/null 2>&1; then \
		echo "\033[1;31m[ERROR] Missing required tool: '$(1)'\033[0m"; \
		echo "Install it on your system (e.g., Ubuntu/Debian: sudo apt install $(2))"; \
		exit 1; \
	fi
endef

ifeq ($(strip $(STORAGE_TYPE)),AHCI)
    DRIVE_ARGS = -device ich9-ahci,id=ahci -drive file=$(IMG),format=raw,if=none,id=disk -device ide-hd,drive=disk,bus=ahci.0
else
    DRIVE_ARGS = -drive file=$(IMG),format=raw,if=ide,index=0,media=disk
endif

all: check-deps $(BIN_DIR)/$(ISO)

check-deps:
	$(call CHECK_TOOL,gcc,build-essential)
	$(call CHECK_TOOL,nasm,nasm)
	$(call CHECK_TOOL,qemu-system-i386,qemu-system-x86)
	$(call CHECK_TOOL,grub-mkrescue,grub-pc-bin xorriso)
	$(call CHECK_TOOL,xorriso,xorriso)
	$(call CHECK_TOOL,dd,coreutils)

$(IMG):
	@dd if=/dev/zero of=$@ bs=1M count=$(IMG_SIZE) >/dev/null 2>&1
	@printf "$(TEXT)New image file: $@\n"

run: all $(IMG)
	@printf "$(TEXT)Running '$(LIGHT_TEXT)$(ISO)$(TEXT)' on $(LIGHT_TEXT)QEMU$(TEXT) [Controller: $(LIGHT_TEXT)$(strip $(STORAGE_TYPE))$(TEXT)]...\n"
	@qemu-system-i386 -cdrom $(BIN_DIR)/$(ISO) -boot d \
		-device VGA,xres=$(WIDTH),yres=$(HEIGHT) -display sdl \
		$(DRIVE_ARGS) $(NET_ARGS) \
		-d int,cpu_reset -D qemu.log

$(BIN_DIR)/$(ISO): $(KERNEL) grub.cfg
	@mkdir -p $(ISO_DIR)/boot/grub
	@cp $(KERNEL) $(ISO_DIR)/boot/kernel.bin
	@cp grub.cfg $(ISO_DIR)/boot/grub/grub.cfg
	@grub-mkrescue -o $@ $(ISO_DIR) >/dev/null 2>&1
	@rm -rf $(ISO_DIR)
	@printf "$(GREEN)ISO is ready: $(LIGHT_TEXT)$@$(TEXT)\n"

$(KERNEL): $(OBJECTS) qcp-done | $(BIN_DIR)
	@$(CC) $(LDFLAGS) -o $@ $(OBJECTS)
	@printf "$(LIGHT_TEXT)Kernel linked successfully!\n"

CF      = $(OBJ_DIR)/.cc
C_ALL   = $(words $(C_SRCS))
ASM_ALL = $(words $(ASM_SRCS))
QCP_ALL = $(words $(QCP_SRCS))

ifeq ($(strip $(PRT_MODE)),2)
	ST_FL = \#
	ST_EM = -
	ST_ST = |
	ST_EN = |
else ifeq ($(strip $(PRT_MODE)),3)
	ST_FL = █
	ST_EM = ░
	ST_ST = ▶
	ST_EN = ◀
endif

define add_cf
	@clr="$(1)"; total=$(2); cur=0; \
	if [ -f "$(CF)" ]; then cur=$$(cat "$(CF)"); fi; \
	next=$$((cur + 1)); \
	printf "%d\n" "$$next" > "$(CF)"; \
	printf "$(TEXT)$(ST_ST)$$clr"; \
	p=$$(($$next * 100 / $$total)); \
	f=$$(($$p * $(PRT_SLIDER_SIZE) / 100)); \
	for i in $$(seq 1 $$f); do printf "$(ST_FL)"; done; \
	printf "$(BRACKET)"; \
	for i in $$(seq 1 $$(($(PRT_SLIDER_SIZE) - $$f))); do printf "$(ST_EM)"; done; \
	if [ "$$p" -lt 10 ]; then sp="  "; elif [ "$$p" -lt 100 ]; then sp=" "; else sp=""; fi; \
	printf "$(TEXT)$(ST_EN) ($(LIGHT_TEXT)%s%d$(TEXT)%%) $(LIGHT_TEXT)%03d$(TEXT)/$(LIGHT_TEXT)%03d$(CLR_ESC)254m: " "$$sp" "$$p" "$$next" "$$total"
endef

asm-done: $(OBJ_ASM)
ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@printf "\n"
endif
	@printf "0\n" > "$(CF)"
c-done: $(OBJ_C) | asm-done
ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@printf "\n"
endif
	@printf "0\n" > "$(CF)"
qcp-done: $(OBJ_QCP) | c-done
ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@printf "\n"
endif
	@printf "0\n" > "$(CF)"

$(OBJ_ASM):
$(OBJ_C): | asm-done
$(OBJ_QCP): | c-done

$(OBJ_DIR)/%.o: %.c | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -c $< -o $@
ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@printf "\r"
endif
	@printf "$(BRACKET)[$(C_COLOR) C $(BRACKET)] "
ifeq ($(strip $(PRT_MODE)),1)
	@printf "$(TEXT)$(dir $<)$(LIGHT_TEXT)$(notdir $<)$(TEXT)\n"
else ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@$(call add_cf,$(C_COLOR),$(C_ALL))
	@printf "$(TEXT)$(dir $<)$(LIGHT_TEXT)$(notdir $<)$(TEXT)\033[K"
endif


$(OBJ_DIR)/%_asm.o: %.asm | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@$(ASM) $(ASMFLAGS) $< -o $@
ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@printf "\r"
endif
	@printf "$(BRACKET)[$(ASM_COLOR)ASM$(BRACKET)] "
ifeq ($(strip $(PRT_MODE)),1)
	@printf "$(TEXT)$(dir $<)$(LIGHT_TEXT)$(notdir $<)$(TEXT)\n"
else ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@$(call add_cf,$(ASM_COLOR),$(ASM_ALL))
	@printf "$(TEXT)$(dir $<)$(LIGHT_TEXT)$(notdir $<)$(TEXT)\033[K"
endif

$(OBJ_DIR)/%_qcp.o: %.qcp | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@$(QCP) -rio -dmo $(QCPFLAGS) -bfc "$(patsubst %/,%,$(dir $@))" -i $<
	@$(CC) $(CFLAGS) -c "$(patsubst %/,%,$(dir $@))/_qcp_$(notdir $*).c" -o $@
ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@printf "\r"
endif
	@printf "$(BRACKET)[$(QCP_COLOR)QCP$(BRACKET)] "
ifeq ($(strip $(PRT_MODE)),1)
	@printf "$(TEXT)$(dir $<)$(LIGHT_TEXT)$(notdir $<)$(TEXT)\n"
else ifneq ($(filter 2 3,$(strip $(PRT_MODE))),)
	@$(call add_cf,$(QCP_COLOR),$(QCP_ALL))
	@printf "$(TEXT)$(dir $<)$(LIGHT_TEXT)$(notdir $<)$(TEXT)\033[K"
endif

$(BIN_DIR) $(OBJ_DIR):
	@printf "$(BRACKET)[ - ]$(LIGHT_TEXT) = = = = = = = = = = = = = = = >\n"
	@mkdir -p $@

clean:
	@rm -rf $(OBJ_DIR) $(BIN_DIR) $(ISO_DIR) *.iso
	@printf "$(TEXT)Cleaned!\n"

.PHONY: all run clean check-deps
