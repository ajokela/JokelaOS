# JokelaOS Makefile

CC      = i686-elf-gcc
AS      = nasm
LD      = i686-elf-gcc

CFLAGS  = -std=gnu11 -ffreestanding -O2 -Wall -Wextra -Werror -Isrc
LDFLAGS = -ffreestanding -O2 -nostdlib -T linker.ld -lgcc
ASFLAGS = -f elf32

BUILD   = build

# Source files
ASM_SRC = $(wildcard src/boot/*.asm)
C_SRC   = $(wildcard src/kernel/*.c) \
          $(wildcard src/drivers/*.c) \
          $(wildcard src/net/*.c)

# Object files
ASM_OBJ = $(patsubst src/%.asm,$(BUILD)/%.o,$(ASM_SRC))
C_OBJ   = $(patsubst src/%.c,$(BUILD)/%.o,$(C_SRC))
OBJ     = $(ASM_OBJ) $(C_OBJ)

KERNEL  = $(BUILD)/jokelaos.bin

.PHONY: all clean run

all: $(KERNEL)

$(KERNEL): $(OBJ)
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $^

# Assemble .asm files
$(BUILD)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# Compile .c files
$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD)

# Run in QEMU with serial on stdio and RTL8139 NIC
run: $(KERNEL)
	qemu-system-i386 \
		-kernel $(KERNEL) \
		-serial stdio \
		-display none \
		-device rtl8139,netdev=net0 \
		-netdev user,id=net0 \
		-no-reboot
