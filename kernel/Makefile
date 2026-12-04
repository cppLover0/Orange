CC ?= gcc
CXX ?= g++
LD ?= ld
AS ?= as
NASM ?= nasm
ARCH ?= x86_64

LDSCRIPT ?= ld_files/default_x86_64.ld

CFLAGS := -ffreestanding -fno-stack-protector -fno-pic -mno-red-zone -mgeneral-regs-only -mcmodel=kernel -Wall -Wextra -O3 -Isrc
NASMFLAGS := -f elf64 -Isrc/
ASFLAGS := --64 -Isrc
CXXFLAGS := $(CFLAGS) -std=c++23
LDFLAGS := -T $(LDSCRIPT) -nostdlib

src_files := $(shell find -L src -type f ! -path 'src/arch/*' 2>/dev/null | LC_ALL=C sort)
src_files += $(shell find -L src/arch/$(ARCH) -type f 2>/dev/null | LC_ALL=C sort)

c_srcs = $(filter %.c, $(src_files))
cxx_srcs = $(filter %.cpp, $(src_files))
asm_srcs = $(filter %.asm, $(src_files))
as_srcs = $(filter %.S, $(src_files))

c_objs = $(patsubst src/%.c, build/%.o, $(c_srcs))
cxx_objs = $(patsubst src/%.cpp, build/%.o, $(cxx_srcs))
asm_objs = $(patsubst src/%.asm, build/%_asm.o, $(asm_srcs))
as_objs = $(patsubst src/%.S, build/%_gas.o, $(as_srcs))
objs = $(c_objs) $(cxx_objs) $(as_objs) $(asm_objs)

target ?= orange-kernel
DEST_DIR ?= .

.PHONY: all print install clean

all: print $(target)

print:
	@echo $(objs)

$(target): $(objs)
	$(LD) $(LDFLAGS) $(objs) -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXXFLAGS) $< -o $@

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) $< -o $@

build/%_asm.o: src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) $(NASMFLAGS) $< -o $@

build/%_gas.o: src/%.S
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

install:
	mkdir -p "$(DEST_DIR)"
	cp -rf $(target) "$(DEST_DIR)"/

clean:
	rm -rf build $(target)
