#include <gdt.h>

#define ORANGE_EFI
#include <orange.h>

o_uint64_t gdt[] = {
  0x0000000000000000, 
  0x00cf9a000000ffff,
  0x00cf92000000ffff, 
  0x00a09a0000000000
};

void gdt_init() {
    struct __attribute__((packed)) {
        unsigned short size;
        unsigned long long* base;
    } gdtr = {sizeof(gdt)-1,gdt};

    asm volatile ("lgdt %0" :: "m" (gdtr));
}