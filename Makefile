# Freestanding RTOS build. Run from WSL:
#   cd /mnt/c/git/odometros && make PLATFORM=qemu
#   make PLATFORM=qemu run

PLATFORM ?= qemu
CROSS    ?= riscv64-unknown-elf-

CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

ARCH_FLAGS := -march=rv32im_zicsr_zicntr -mabi=ilp32 -mcmodel=medany
CFLAGS     := $(ARCH_FLAGS) -msmall-data-limit=0 -ffreestanding -fno-builtin \
              -ffunction-sections -fdata-sections -Wall -Wextra -Werror -O2 -g
ASFLAGS    := $(ARCH_FLAGS) -msmall-data-limit=0 -g
LDFLAGS    := $(ARCH_FLAGS) -nostdlib -nostartfiles -Wl,--gc-sections

BUILD := build/$(PLATFORM)

ifeq ($(PLATFORM),qemu)
LINKER   := platform/qemu/linker/qemu.ld
INCLUDES := -Iinclude -Iconfig -Iplatform/qemu/include
SRCS_C   := kernel/main.c kernel/task/task.c kernel/task/frame.c \
            kernel/sched/sched.c kernel/time/time.c kernel/sync/mutex.c \
            platform/qemu/src/uart.c platform/qemu/src/timer.c \
            arch/riscv/trap/trap.c
SRCS_S   := arch/riscv/boot/start.S arch/riscv/trap/trap.S \
            arch/riscv/context/switch.S
QEMU     ?= qemu-system-riscv32
QEMU_FLAGS := -machine virt -cpu rv32 -m 128M -smp 1 -bios none -nographic
else ifeq ($(PLATFORM),custom_core)
$(error PLATFORM=custom_core is reserved for Phase 5)
else
$(error Unknown PLATFORM '$(PLATFORM)'. Use qemu or custom_core)
endif

OBJS := $(patsubst %.c,$(BUILD)/%.c.o,$(SRCS_C)) \
        $(patsubst %.S,$(BUILD)/%.s.o,$(SRCS_S))
ELF  := $(BUILD)/kernel.elf
MAP  := $(BUILD)/kernel.map

.PHONY: all clean run dump

all: $(ELF)

$(ELF): $(OBJS) $(LINKER)
	$(CC) $(LDFLAGS) -T $(LINKER) -Wl,-Map,$(MAP) -o $@ $(OBJS) -lgcc
	$(SIZE) $@

$(BUILD)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/%.s.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) $(INCLUDES) -c $< -o $@

run: $(ELF)
	$(QEMU) $(QEMU_FLAGS) -kernel $(ELF)

dump: $(ELF)
	$(OBJDUMP) -d -S $(ELF)

clean:
	rm -rf build/qemu build/custom_core
