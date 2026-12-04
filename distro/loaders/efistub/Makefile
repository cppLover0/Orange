ARCH ?= x86_64
TARGET = build/bootx64.efi

c_srcs = $(wildcard src/*.c)
asm_srcs = $(wildcard src/*.asm)

c_objs = $(patsubst src/%.c, build/%.o, $(c_srcs))
asm_objs = $(patsubst src/%.asm, build/%_asm.o, $(asm_srcs))
objs = $(c_objs) $(asm_objs)
deps = $(objs:.o=.d)

efi_incs = -Ignu-efi-src/inc -Ignu-efi-src/inc/$(ARCH) -Ignu-efi-src/inc/protocol
efi_lib = gnu-efi-src/$(ARCH)/lib
efi_crt_obj = gnu-efi-src/$(ARCH)/gnuefi/crt0-efi-$(ARCH).o
efi_lds = gnu-efi-src/gnuefi/elf_$(ARCH)_efi.lds

CFLAGS = -fno-stack-protector -fpic -fshort-wchar -mno-red-zone -Wall $(efi_incs) -DGNU_EFI_USE_MS_ABI -maccumulate-outgoing-args -O2 -mgeneral-regs-only -Isrc -MMD -MP

NASMFLAGS = -f elf64 -Isrc/
LDFLAGS = -nostdlib -znocombreloc -T $(efi_lds) -shared -Bsymbolic $(efi_crt_obj) -L$(efi_lib) -Lgnu-efi-src/$(ARCH)/gnuefi

.PHONY: all clean run

all: $(TARGET)

gnu-efi-src:
	git clone --depth=1 https://github.com/ncroxon/gnu-efi.git gnu-efi-src
	$(MAKE) -C gnu-efi-src ARCH=$(ARCH)

build/%.o: src/%.c | gnu-efi-src
	@mkdir -p build
	gcc $(CFLAGS) -c $< -o $@

build/%_asm.o: src/%.asm
	@mkdir -p build
	nasm $(NASMFLAGS) -MD $(@:.o=.d) $< -o $@

build/output.so: $(objs)
	ld $(LDFLAGS) $(objs) -o $@ -lefi -lgnuefi -m elf_x86_64

$(TARGET): build/output.so
	objcopy -I elf64-x86-64 -O efi-app-$(ARCH) -j .text -j .sdata -j .data -j .dynamic -j .rodata -j .dynsym -j .rel -j .rela -j .reloc $< $@

clean:
	rm -rf build $(TARGET) iso

-include $(deps)
