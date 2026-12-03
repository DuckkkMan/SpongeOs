BUILD := build
ISO_ROOT := $(BUILD)/iso
KERNEL := $(BUILD)/kernel.elf
ISO := $(BUILD)/SpongeOS.iso
CC := gcc
AS := gcc
LD := ld
CFLAGS := -m32 -std=gnu11 -O2 -ffreestanding -fno-stack-protector -fno-pic -fno-pie -fno-builtin -Wall -Wextra -Werror -Ikernel/include
ASFLAGS := -m32 -ffreestanding -fno-pic -fno-pie
LDFLAGS := -m elf_i386 -T kernel/linker.ld -nostdlib

.PHONY: all clean check run
all: $(ISO)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/boot.o: boot/entry.S | $(BUILD)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD)/kernel.o: kernel/kernel.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(BUILD)/boot.o $(BUILD)/kernel.o kernel/linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/boot.o $(BUILD)/kernel.o

$(ISO): $(KERNEL) boot/grub/grub.cfg
	mkdir -p $(ISO_ROOT)/boot/grub
	cp $(KERNEL) $(ISO_ROOT)/boot/kernel.elf
	cp boot/grub/grub.cfg $(ISO_ROOT)/boot/grub/grub.cfg
	grub-mkrescue -o $@ $(ISO_ROOT)

check: $(KERNEL) $(ISO)
	grub-file --is-x86-multiboot $(KERNEL)
	readelf -h $(KERNEL) | grep -q 'Intel 80386'
	readelf -S $(KERNEL) | grep -q '.multiboot'
	test -s $(ISO)

run: $(ISO)
	qemu-system-i386 -m 128M -cdrom $(ISO)

clean:
	rm -rf $(BUILD)
