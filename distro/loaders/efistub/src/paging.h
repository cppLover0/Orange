#pragma once

// only 2 mb pages

#define ORANGE_EFI
#include <orange.h>

#define PTE_PRESENT (1 << 0)
#define PTE_RW (1 << 1)
#define PTE_USER (1 << 2)
#define PTE_PWT (1 << 3)
#define PTE_PCD (1 << 4)
#define PTE_PAT (1 << 12)
#define PTE_LARGE (1 << 7)

#define PTE_MASK_VALUE_5 0x000ffffffffffff000ull
#define PTE_MASK_VALUE 0x000ffffffffff000ull

#define PTE_INDEX(address, bit) ((address & (o_uint64_t)0x1FF << bit) >> bit)
#define LVL_PG_MASK (is_5_level_paging() ? PTE_MASK_VALUE_5 : PTE_MASK_VALUE)

#define paging_hhdm (is_5_level_paging() ? 0xff00000000000000ull : 0xffff800000000000ull)

int is_5_level_paging();
void map_2mb_page(o_uint32_t cr3, o_uintptr_t phys, o_uintptr_t virt, o_uintptr_t flags);