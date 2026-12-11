SHELL := /bin/sh
.DEFAULT_GOAL := all
CC := clang
LD := ld.lld
NASM := nasm
OBJCOPY := objcopy
QEMU := qemu-system-x86_64
PYTHON := python3
HOSTCC ?= gcc
SMP ?= 4
RAM ?= 256M
ACCEL ?= tcg
CPU ?= max
SWAP ?= 0
MONITOR ?= 0
COM2_PORT ?= 4444
SWAP_DISK = $(BUILD)/swap.raw
BUILD ?= build
BOOT ?= limine
LIMINE := limine
XORRISO := xorriso
CFLAGS := --target=x86_64-unknown-none-elf -std=c17 -O2 -g -Wall -Wextra -Werror \
          -ffreestanding -fno-stack-protector -fno-pic -mno-red-zone -mcmodel=kernel \
          -mgeneral-regs-only -fno-omit-frame-pointer -Iinclude -Ithird_party/limine
C_SRC := $(wildcard kernel/*.c drivers/*.c arch/x86_64/*.c user/*.c)
ASM_SRC := $(filter-out arch/x86_64/bios.asm arch/x86_64/ap.asm,$(wildcard arch/x86_64/*.asm))
OBJ := $(addprefix $(BUILD)/,$(C_SRC:.c=.o) $(ASM_SRC:.asm=.o))
HEADERS := $(wildcard include/*.h) third_party/limine/limine.h
VM = $(QEMU) -machine pc,accel=$(ACCEL) -cpu $(CPU) -smp $(SMP) -m $(RAM) \
      -boot d -cdrom $(IMAGE) -display none -monitor none -serial stdio \
      -no-reboot -device isa-debug-exit,iobase=0xf4,iosize=0x04 $(VM_EXTRA)
ifeq ($(SWAP),1)
VM_EXTRA += -drive if=ide,index=0,format=raw,file=$(SWAP_DISK)
run debug: $(SWAP_DISK)
endif
ifeq ($(MONITOR),1)
VM_EXTRA += -serial tcp:127.0.0.1:$(COM2_PORT),server=on,wait=off
endif

.PHONY: all iso run debug lint clean
all: iso
$(BUILD)/%.o: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/%.o: %.asm
	@mkdir -p $(@D)
	$(NASM) -f elf64 -g -F dwarf $< -o $@
$(BUILD)/kernel.elf: $(OBJ) linker.ld
	$(LD) -nostdlib -z max-page-size=0x1000 -T linker.ld -o $@ $(OBJ)
$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@
ifeq ($(BOOT),bios)
$(BUILD)/dibujitos-bios.iso: $(BUILD)/kernel.bin arch/x86_64/bios.asm tools/bios_iso.py
	$(PYTHON) tools/bios_iso.py --nasm "$(NASM)" arch/x86_64/bios.asm $< $@
IMAGE := $(BUILD)/dibujitos-bios.iso
else
$(BUILD)/dibujitos.iso: $(BUILD)/kernel.elf limine.conf tools/limine_iso.sh
	LIMINE="$(LIMINE)" XORRISO="$(XORRISO)" $(SHELL) tools/limine_iso.sh $< $@
IMAGE := $(BUILD)/dibujitos.iso
endif
$(SWAP_DISK):
	@mkdir -p $(@D)
	$(PYTHON) -c 'from pathlib import Path; p = Path("$@"); p.write_bytes(b"DIBUJITOS-SWAP1"); p.open("ab").truncate(1024*1024)'
iso: $(IMAGE)
run: iso
	$(VM) || test $$? -eq 33
debug: iso
	$(VM) -S -gdb tcp:127.0.0.1:1234
lint:
	$(CC) $(CFLAGS) -fsyntax-only $(C_SRC)
clean:
	rm -rf "$(BUILD)"

.PHONY: test test-host test-uefi
test-host:
	@mkdir -p "$(BUILD)"
	$(HOSTCC) -std=c17 -Wall -Wextra -Werror -Iinclude -include tests/vfs_host.h kernel/fs.c tests/vfs_host.c -o "$(BUILD)/vfs-host"
	"$(BUILD)/vfs-host"

test: iso
	$(PYTHON) tests/console.py --qemu "$(QEMU)" --iso "$(IMAGE)" --out "$(BUILD)/evidence"
	$(PYTHON) tools/experiment_csv.py "$(BUILD)/evidence"

test-uefi: iso
	@firmware_dir="$(QEMU_FIRMWARE_DIR)"; \
	if [ -z "$$firmware_dir" ]; then \
	    firmware_dir=$$(dirname "$$(command -v "$(QEMU)")")/../share/qemu; \
	fi; \
	$(PYTHON) tests/console.py --qemu "$(QEMU)" --iso "$(IMAGE)" --out "$(BUILD)/evidence/uefi" --cpus 2 \
	    --firmware "$$firmware_dir/edk2-x86_64-code.fd" --firmware-vars "$$firmware_dir/edk2-i386-vars.fd"

.PHONY: monitor-build monitor test-monitor
monitor-build:
	npm --prefix tools/monitor ci --no-audit --no-fund
	npm --prefix tools/monitor run build
monitor:
	DIBUJITOS_SERIAL_PORT="$(COM2_PORT)" $(PYTHON) -m uvicorn tools.monitor.server:app --host 127.0.0.1 --port 8000
test-monitor: iso
	$(PYTHON) tests/monitor.py --qemu "$(QEMU)" --iso "$(IMAGE)" --out "$(BUILD)/evidence"
