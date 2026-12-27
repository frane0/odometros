# Freestanding RTOS build. Run from WSL:
#   cd /mnt/c/git/odometros && make PLATFORM=qemu
#   make PLATFORM=qemu run
#   make PLATFORM=custom_core
#   make PLATFORM=neorv32

PLATFORM ?= qemu
CROSS    ?= riscv64-unknown-elf-

CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
SIZE    := $(CROSS)size

ARCH_FLAGS := -march=rv32im_zicsr_zicntr -mabi=ilp32 -mcmodel=medany
CFLAGS     := $(ARCH_FLAGS) -msmall-data-limit=0 -ffreestanding -fno-builtin \
              -ffunction-sections -fdata-sections -Wall -Wextra -Werror -O2 -g \
              -MMD -MP
ASFLAGS    := $(ARCH_FLAGS) -msmall-data-limit=0 -g
LDFLAGS    := $(ARCH_FLAGS) -nostdlib -nostartfiles -Wl,--gc-sections

KERNEL_C := kernel/main.c kernel/task/task.c kernel/task/frame.c \
            kernel/sched/sched.c kernel/time/time.c kernel/sync/mutex.c \
            kernel/kconsole.c kernel/console_fmt.c \
            lib/fixed/fixed.c \
            app/shell/shell.c app/demo/demo.c app/odometry/odometry.c \
            app/enctest/enctest.c app/bench/bench.c \
            arch/riscv/trap/trap.c
KERNEL_S := arch/riscv/boot/start.S arch/riscv/trap/trap.S \
            arch/riscv/context/switch.S

BUILD := build/$(PLATFORM)

ifeq ($(PLATFORM),qemu)
LINKER   := platform/qemu/linker/qemu.ld
INCLUDES := -Iinclude -Iconfig -Iplatform/qemu/include
SRCS_C   := $(KERNEL_C) platform/qemu/src/uart.c platform/qemu/src/timer.c \
            platform/qemu/src/board.c
SRCS_S   := $(KERNEL_S)
QEMU     ?= qemu-system-riscv32
# signal=off lets Ctrl+C reach the guest UART as 0x03. Ctrl-A C toggles
# the monitor; Ctrl-A X quits QEMU.
QEMU_FLAGS := -machine virt -cpu rv32 -m 128M -smp 1 -bios none \
              -display none \
              -chardev stdio,id=serial0,mux=on,signal=off \
              -mon chardev=serial0,mode=readline \
              -serial chardev:serial0
else ifeq ($(PLATFORM),custom_core)
LINKER   := platform/custom_core/linker/custom_core.ld
INCLUDES := -Iinclude -Iconfig -Iplatform/custom_core/include
# CONFIG_IMU_BUS in config.h selects I2C (default) or the kept UART path.
IMU_BUS  := $(shell sed -n "s/^\#define[[:space:]][[:space:]]*CONFIG_IMU_BUS[[:space:]][[:space:]]*//p" config/config.h | tr -d '\r')
ifeq ($(IMU_BUS),CONFIG_IMU_BUS_UART)
IMU_SRCS := platform/custom_core/src/imu_bus.c drivers/imu/bno055.c
else
IMU_SRCS := platform/custom_core/src/i2c.c drivers/imu/bno055.c
endif
SRCS_C   := $(KERNEL_C) platform/custom_core/src/uart.c \
            platform/custom_core/src/timer.c platform/custom_core/src/irq.c \
            platform/custom_core/src/gpio.c platform/custom_core/src/quad.c \
            $(IMU_SRCS)
SRCS_S   := $(KERNEL_S)
HEX      := $(BUILD)/kernel.hex
BIN      := $(BUILD)/kernel.bin
else ifeq ($(PLATFORM),neorv32)
LINKER   := platform/neorv32/linker/neorv32.ld
INCLUDES := -Iinclude -Iconfig -Iplatform/neorv32/include
# Same SoC map as custom_core. CONFIG_IMU_BUS still selects I2C or UART.
IMU_BUS  := $(shell sed -n "s/^\#define[[:space:]][[:space:]]*CONFIG_IMU_BUS[[:space:]][[:space:]]*//p" config/config.h | tr -d '\r')
ifeq ($(IMU_BUS),CONFIG_IMU_BUS_UART)
IMU_SRCS := platform/neorv32/src/imu_bus.c drivers/imu/bno055.c
else
IMU_SRCS := platform/neorv32/src/i2c.c drivers/imu/bno055.c
endif
SRCS_C   := $(KERNEL_C) platform/neorv32/src/uart.c \
            platform/neorv32/src/timer.c platform/neorv32/src/irq.c \
            platform/neorv32/src/gpio.c platform/neorv32/src/quad.c \
            $(IMU_SRCS)
SRCS_S   := $(KERNEL_S)
HEX      := $(BUILD)/kernel.hex
BIN      := $(BUILD)/kernel.bin
else
$(error Unknown PLATFORM '$(PLATFORM)'. Use qemu, custom_core or neorv32)
endif

OBJS := $(patsubst %.c,$(BUILD)/%.c.o,$(SRCS_C)) \
        $(patsubst %.S,$(BUILD)/%.s.o,$(SRCS_S))
ELF  := $(BUILD)/kernel.elf
MAP  := $(BUILD)/kernel.map

.PHONY: all clean run dump hex

all: $(ELF)
ifeq ($(PLATFORM),custom_core)
all: hex
endif
ifeq ($(PLATFORM),neorv32)
all: hex
endif

$(ELF): $(OBJS) $(LINKER)
	$(CC) $(LDFLAGS) -T $(LINKER) -Wl,-Map,$(MAP) -o $@ $(OBJS) -lgcc
	$(SIZE) $@

$(BUILD)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/%.s.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) $(INCLUDES) -c $< -o $@

-include $(OBJS:.o=.d)

ifeq ($(PLATFORM),qemu)
run: $(ELF)
	$(QEMU) $(QEMU_FLAGS) -kernel $(ELF)
endif

ifeq ($(PLATFORM),custom_core)
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(HEX): $(BIN)
	python3 tools/image/elf2hex.py $(BIN) $(HEX)

hex: $(HEX)
endif

ifeq ($(PLATFORM),neorv32)
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(HEX): $(BIN)
	python3 tools/image/elf2hex.py $(BIN) $(HEX)

hex: $(HEX)
endif

dump: $(ELF)
	$(OBJDUMP) -d -S $(ELF)

clean:
	rm -rf build/qemu build/custom_core build/neorv32
