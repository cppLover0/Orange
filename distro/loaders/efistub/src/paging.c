#include <paging.h>
#include <memory_map.h>
#include <string.h>
#include <asm.h>

int is_5_level_paging() {
    uint32_t eax, ebx, ecx, edx;

    cpuid(0, 0, &eax, &ebx, &ecx, &edx);
    if (eax < 7) {
        return 0;
    }

    cpuid(7, 0, &eax, &ebx, &ecx, &edx);

    return ((ecx & (1U << 16)) != 0) ? 1 : 0;
}

int level_to_index(uintptr_t virt, int level) {
    if(is_5_level_paging()) {
        switch(level) {
            case 0:  return PTE_INDEX(virt, 48);
            case 1:  return PTE_INDEX(virt, 39);
            case 2:  return PTE_INDEX(virt, 30);
            case 3:  return PTE_INDEX(virt, 21);
            case 4:  return PTE_INDEX(virt, 12);
            default: return 0;
        }
    } else {
        switch(level) {
            case 0:  return PTE_INDEX(virt, 39);
            case 1:  return PTE_INDEX(virt, 30);
            case 2:  return PTE_INDEX(virt, 21);
            case 3:  return PTE_INDEX(virt, 12);
            default: return 0;
        }
    }
    return 0;
}

o_uint64_t* x86_64_paging_next_level(o_uint64_t* table, unsigned short idx, o_uint64_t flags) {
    if (!(table[idx] & PTE_PRESENT))
        table[idx] = (o_uint64_t)allocate_page() | flags;
    return (o_uint64_t*)(table[idx] & LVL_PG_MASK);
}

void map_2mb_page(o_uint32_t cr3, o_uintptr_t phys, o_uintptr_t virt, o_uintptr_t flags) {
    if((phys & (2ULL * 1024 * 1024 - 1)) != 0) {
        Print(L"phys 0x%lx is not aligned !", phys);
        for(;;);    
    }

    if((virt & (2ULL * 1024 * 1024 - 1)) != 0) {
        Print(L"virt 0x%lx is not aligned !", virt);
        for(;;);    
    }

    if(is_5_level_paging()) {
        o_uint64_t* pml4 = x86_64_paging_next_level((o_uint64_t*)cr3, PTE_INDEX(virt, 48), PTE_PRESENT | PTE_RW);
        o_uint64_t* pml3 = x86_64_paging_next_level(pml4, PTE_INDEX(virt, 39), PTE_PRESENT | PTE_RW);
        o_uint64_t* pml2 = x86_64_paging_next_level(pml3, PTE_INDEX(virt, 30), PTE_PRESENT | PTE_RW);
        pml2[PTE_INDEX(virt, 21)] = phys | flags | PTE_LARGE;
    } else {
        o_uint64_t* pml3 = x86_64_paging_next_level((o_uint64_t*)cr3, PTE_INDEX(virt, 39), PTE_PRESENT | PTE_RW);
        o_uint64_t* pml2 = x86_64_paging_next_level(pml3, PTE_INDEX(virt, 30), PTE_PRESENT | PTE_RW);
        pml2[PTE_INDEX(virt, 21)] = phys | flags | PTE_LARGE;
    }
}
