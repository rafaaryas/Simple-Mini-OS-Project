CC = gcc
LD = ld
ASM = nasm

# Detect if we're on Windows/MSYS2
ifeq ($(OS),Windows_NT)
    # Use GCC for linking on Windows
    LD = gcc
    LDFLAGS = -m32 -T kernel/linker.ld -nostdlib -Wl,--oformat=binary
else
    # Use ld on Linux
    LD = ld
    LDFLAGS = -m elf_i386 -T kernel/linker.ld
endif

CFLAGS = -m32 -c -ffreestanding -nostdlib -fno-pie -fno-stack-protector -O2
ASMFLAGS = -f elf32

BUILDDIR = build
ISODIR = iso

all: $(BUILDDIR) $(ISODIR) minios.iso

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

$(ISODIR):
	mkdir -p $(ISODIR)/boot/grub

$(BUILDDIR)/boot.o: kernel/boot.s
	$(ASM) $(ASMFLAGS) kernel/boot.s -o $(BUILDDIR)/boot.o

$(BUILDDIR)/kernel.o: kernel/kernel.c kernel/driver.h kernel/syscall.h
	$(CC) $(CFLAGS) kernel/kernel.c -o $(BUILDDIR)/kernel.o

$(BUILDDIR)/syscall.o: kernel/syscall.c kernel/syscall.h kernel/driver.h
	$(CC) $(CFLAGS) kernel/syscall.c -o $(BUILDDIR)/syscall.o

$(BUILDDIR)/kernel.bin: $(BUILDDIR)/boot.o $(BUILDDIR)/kernel.o $(BUILDDIR)/syscall.o
	$(LD) $(LDFLAGS) -o $(BUILDDIR)/kernel.bin $(BUILDDIR)/boot.o $(BUILDDIR)/kernel.o $(BUILDDIR)/syscall.o

minios.iso: $(BUILDDIR)/kernel.bin
	cp $(BUILDDIR)/kernel.bin $(ISODIR)/boot/
	cp boot/grub/grub.cfg $(ISODIR)/boot/grub/
	grub-mkrescue -o minios.iso $(ISODIR) 2>/dev/null || grub2-mkrescue -o minios.iso $(ISODIR)

run: minios.iso
	qemu-system-i386 -cdrom minios.iso -vga std

clean:
	rm -rf $(BUILDDIR) $(ISODIR) minios.iso

.PHONY: all run clean