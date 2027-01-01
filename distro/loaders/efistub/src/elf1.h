#pragma once

#define ORANGE_EFI
#include <orange.h>

#define MIN2(a, b) ((a) < (b) ? (a) : (b))
#define MAX2(a, b) ((a) > (b) ? (a) : (b))

typedef struct {
    unsigned char e_ident[16];
    o_uint16_t e_type;
    o_uint16_t e_machine;
    o_uint32_t e_version;
    o_uint64_t e_entry;
    o_uint64_t e_phoff;
    o_uint64_t e_shoff;
    o_uint32_t e_flags;
    o_uint16_t e_ehsize;
    o_uint16_t e_phentsize;
    o_uint16_t e_phnum;
    o_uint16_t e_shentsize;
    o_uint16_t e_shnum;
    o_uint16_t e_shstrndx;
} __attribute__((packed)) elfheader_t;
  
typedef struct {
    o_uint32_t p_type;
    o_uint32_t p_flags;
    o_uint64_t p_offset;
    o_uint64_t p_vaddr;
    o_uint64_t p_paddr;
    o_uint64_t p_filesz;
    o_uint64_t p_memsz;
    o_uint64_t p_align;
} __attribute__((packed)) elfprogramheader_t;

#define DT_NULL     0
#define DT_NEEDED   1
#define DT_STRTAB   5
#define DT_SYMTAB   6
#define DT_STRSZ    10

enum ELF_Type {
    PT_NULL,
    PT_LOAD,
    PT_DYNAMIC,
    PT_INTERP,
    PT_NOTE,
    PT_SHLIB,
    PT_PHDR,
    PT_LOPROC=0x70000000, //reserved
    PT_HIPROC=0x7FFFFFFF  //reserved
};

o_uint64_t load_binary(o_uint32_t cr3, void* file, o_uint64_t* out_phys, o_uint64_t* out_virt, o_uint64_t* out_kernel_size);