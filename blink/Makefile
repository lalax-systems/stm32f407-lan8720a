NAME := blink
BUILD := build

HOST := $(shell rustc -vV | awk '/^host:/{print $$2}')
RUST_BIN := $(shell rustc --print sysroot)/lib/rustlib/$(HOST)/bin
RUST_LLD := $(RUST_BIN)/rust-lld
OBJCOPY := llvm-objcopy-18
PYOCD := $(shell command -v pyocd 2>/dev/null || echo $(HOME)/.local/share/pyocd-venv/bin/pyocd)
PYOCD_TARGET := stm32f407vetx

CC := clang
TARGET := thumbv7em-none-eabi
CFLAGS := --target=$(TARGET) -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -O2 \
	-ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables \
	-Wall -Wextra
LDFLAGS := -flavor gnu -T linker.ld -Map $(BUILD)/$(NAME).map --print-memory-usage

all: $(BUILD)/$(NAME).elf $(BUILD)/$(NAME).bin

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/startup.o: startup.S | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/main.o: main.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(NAME).elf: $(BUILD)/startup.o $(BUILD)/main.o linker.ld
	$(RUST_LLD) $(LDFLAGS) $(BUILD)/startup.o $(BUILD)/main.o -o $@

$(BUILD)/$(NAME).bin: $(BUILD)/$(NAME).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD)/$(NAME).elf
	$(PYOCD) flash --target $(PYOCD_TARGET) $<

flash-openocd: $(BUILD)/$(NAME).elf
	openocd -f ../openocd.cfg -c "init" -c "reset halt" \
		-c "flash write_image erase $<" -c "verify_image $<" \
		-c "reset run" -c "shutdown"

clean:
	rm -rf $(BUILD)

.PHONY: all flash flash-openocd clean
