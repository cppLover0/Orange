#include <arch/x86_64/cpu/early_gdt.hpp>
#include <misc/debug/logging.hpp>
#include <cstdint>

std::uint64_t gdt[] = {
  0x0000000000000000, 
  0x00a09a0000000000
};

void x86_64::early_gdt::init() {
    struct __attribute__((packed)) {
        std::uint16_t size;
        std::uint64_t* base;
    } gdtr = {sizeof(gdt)-1,gdt};

    asm volatile ("lgdt %0" :: "m" (gdtr));
    early_gdt_reload_segments();

    log("early gdt is 0x%p\n", gdt);
}