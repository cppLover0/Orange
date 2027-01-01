CC ?= gcc
CXX ?= g++
LD ?= ld
AS ?= as
NASM ?= nasm
ARCH ?= x86_64

LDSCRIPT ?= ld_files/default_x86_64.ld

CFLAGS := -nostdinc -ffreestanding -Wno-missing-field-initializers -fno-stack-protector -fno-pic -mno-red-zone -mgeneral-regs-only -g -mcmodel=kernel -Wall -Wextra -Isrc -MMD -MP -Isrc/cxx -Werror -Isrc/cxx/c
NASMFLAGS := -f elf64 -Isrc/ -MD $(@:.o=.d) -MP
ASFLAGS := --64 -Isrc
CXXFLAGS := $(CFLAGS) -std=c++23 -fsized-deallocation -Wsized-deallocation
LDFLAGS := -T $(LDSCRIPT) -nostdlib

src_files := $(shell find -L src -type f ! -path 'src/arch/*' 2>/dev/null | LC_ALL=C sort)
src_files += $(shell find -L src/arch/$(ARCH) -type f 2>/dev/null | LC_ALL=C sort)

ifeq ($(wildcard src/.config.h),)
$(error there's no config! try lconfig command)
endif

should_install_flanterm := $(shell grep -E '^\s*#\s*define\s+FLANTERM(\s|$$)' src/.config.h)

ifneq ($(should_install_flanterm),)
$(shell mkdir -p deps)

ifeq ($(wildcard deps/flanterm),)
$(info downloading flanterm...)
$(shell git clone https://github.com/Mintsuki/Flanterm.git deps/flanterm --depth=1)
endif

CXXFLAGS += -Ideps/flanterm/src 
CFLAGS += -Ideps/flanterm/src 

src_files += deps/flanterm/src/flanterm.c
src_files += deps/flanterm/src/flanterm_backends/fb.c

endif

ifeq ($(wildcard deps/nanoprintf),)

$(shell git clone https://github.com/charlesnicholson/nanoprintf.git deps/nanoprintf --depth=1)

endif

CXXFLAGS += -Ideps/nanoprintf

c_srcs = $(filter %.c, $(src_files))
cxx_srcs = $(filter %.cpp, $(src_files))
asm_srcs = $(filter %.asm, $(src_files))
as_srcs = $(filter %.S, $(src_files))

c_objs = $(patsubst src/%.c, build/%.o, $(patsubst deps/%.c, build/deps/%.o, $(c_srcs)))
cxx_objs = $(patsubst src/%.cpp, build/%.o, $(cxx_srcs))
asm_objs = $(patsubst src/%.asm, build/%_asm.o, $(asm_srcs))
as_objs = $(patsubst src/%.S, build/%_gas.o, $(as_srcs))
objs = $(c_objs) $(cxx_objs) $(as_objs) $(asm_objs)
deps = $(objs:.o=.d)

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

build/deps/%.o: deps/%.c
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

-include $(deps)