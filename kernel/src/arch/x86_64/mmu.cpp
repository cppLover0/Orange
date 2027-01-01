#include <memory/mmu.hpp>
#include <memory/pmm.hpp>
#include <memory/misc.hpp>
#include <boot/orange.h>

#include <arch/arch.hpp>

#define PTE_PRESENT (1 << 0)
#define PTE_RW (1 << 1)
#define PTE_USER (1 << 2)
#define PTE_PWT (1 << 3)
#define PTE_PCD (1 << 4)
#define PTE_DIRTY (1 << 6) 
#define PTE_PAT (1 << 12)
#define PTE_LARGE (1 << 7)
#define PTE_INDEX(address, bit) ((address & (o_uint64_t)0x1FF << bit) >> bit)
#define PTE_MASK_VALUE 0x000ffffffffff000ull

namespace memory::mmu::mmu_arch {

    int wc_paging_flags;
    int nc_paging_flags;

    std::uint64_t* paging_next_level(std::uint64_t* table, std::uint16_t idx, std::uint64_t flags, bool should_alloc) {
        if (!(table[idx] & PTE_PRESENT)) {
            if(should_alloc)
                table[idx] = (std::uint64_t)pmm::alloc(PAGE_SIZE, pmm::pmm_flags::zeroed).physical_address | flags;
            else 
                return nullptr;
        }
        
        return (std::uint64_t*)((table[idx] & PTE_MASK_VALUE) + memory::hhdm_base);
    }

    int level_to_index(std::uintptr_t virt, int level) {
        if(arch::paging_level() == 5) {
            switch (level) {
                case 0:  return PTE_INDEX(virt, 48);
                case 1:  return PTE_INDEX(virt, 39);
                case 2:  return PTE_INDEX(virt, 30);
                case 3:  return PTE_INDEX(virt, 21);
                case 4:  return PTE_INDEX(virt, 12);
                default: return 0;
            }
        } else {
            switch (level) {
                case 0:  return PTE_INDEX(virt, 39);
                case 1:  return PTE_INDEX(virt, 30);
                case 2:  return PTE_INDEX(virt, 21);
                case 3:  return PTE_INDEX(virt, 12);
                default: return 0;
            }
        }
        return 0;
    }

    std::uint64_t paging_to_flags(paging_flags flags) {
        std::uint64_t result = 0;
        if (flags & PAGING_NC)
            result |= nc_paging_flags;
        if (flags & PAGING_PRESENT)
            result |= PTE_PRESENT;
        if (flags & PAGING_RW)
            result |= PTE_RW;
        if (flags & PAGING_USER)
            result |= PTE_USER;
        if (flags & PAGING_WC)
            result |= wc_paging_flags;
        return result;
    }

    void pass_pat_info(orange_pat_info* pat_info) {
        wc_paging_flags = pat_info->wc_paging_flags;
        nc_paging_flags = pat_info->nc_paging_flags;
    }

    std::uintptr_t create_root() {
        return pmm::alloc(PAGE_SIZE, pmm::pmm_flags::zeroed).physical_address;
    }

    void tlb_flush(std::uintptr_t hint, std::size_t len) {
        if(len / PAGE_SIZE > 256 || len == 0) {
            std::uint64_t cr3 = 0;
            asm volatile("mov %%cr3, %0" : "=r"(cr3) : : "memory");
            asm volatile("mov %0, %%cr3" : : "r"(cr3) : "memory");
        } else {
            for(std::size_t i = 0; i < len; i += PAGE_SIZE) {
                asm volatile("invlpg (%0)" : : "r"(hint + i) : "memory");
            }
        }
    }

    void switch_root(std::uintptr_t root) {
        asm volatile("mov %0, %%cr3" : : "r"(root) : "memory");
    }

    void x86_64_map_page(std::uintptr_t root, std::uint64_t phys, std::uintptr_t virt, std::uint64_t flags) {
        std::uint64_t* cr3 = (std::uint64_t*)(root + memory::hhdm_base);
        std::uint64_t new_flags = PTE_PRESENT | PTE_RW | (level_to_index(virt, 0) < 256 ? PTE_USER : 0);
        std::uint64_t* pml = cr3;

        for(int level = 0; level < arch::paging_level() - 1; level++) {
            pml = paging_next_level(pml, level_to_index(virt, level), new_flags, true);
        }

        pml[level_to_index(virt, arch::paging_level() - 1)] = phys | flags;
    }

    void map_page(std::uintptr_t root, std::uint64_t phys, std::uintptr_t virt, paging_flags flags) {
        x86_64_map_page(root, phys, virt, paging_to_flags(flags));
    }

    std::uint64_t get_raw_page(std::uintptr_t root, std::uintptr_t virt) {
        std::uint64_t* cr3 = (std::uint64_t*)(root + memory::hhdm_base);
        std::uint64_t new_flags = PTE_PRESENT | PTE_RW | (level_to_index(virt, 0) < 256 ? PTE_USER : 0);
        std::uint64_t* pml = cr3;

        for(int level = 0; level < arch::paging_level() - 1; level++) {
            pml = paging_next_level(pml, level_to_index(virt, level), new_flags, false);
            if(pml == nullptr)
                return 0;
        }

        return pml[level_to_index(virt, arch::paging_level() - 1)];
    }

    std::uint64_t get_phys_from_page(std::uintptr_t root, std::uintptr_t virt) {
        return get_raw_page(root, virt) & PTE_MASK_VALUE;    
    }

    void destroy_root(std::uintptr_t root, int level) {
        auto table = (std::uint64_t*)(root + memory::hhdm_base);
        auto free_table = [table, level](int x) {
            for(int i = 0; i < x; i++) {
                if(table[i] & PTE_PRESENT && ((table[i] & PTE_MASK_VALUE) != 0)) 
                    destroy_root(table[i] & PTE_MASK_VALUE, level + 1);
            }
        };

        if(level != arch::paging_level() - 1) {
            free_table(level == 0 ? 256 : 512);
        }

        pmm::free({.physical_address = root, .size = PAGE_SIZE});
    }

    void fill_root(std::uintptr_t root) {
        auto table = (std::uint64_t*)(root + memory::hhdm_base);
        for(int i = 256; i < 512; i++) {
            if(table[i] == 0) {
                table[i] = pmm::alloc(PAGE_SIZE, pmm::pmm_flags::zeroed).physical_address | PTE_PRESENT | PTE_RW;
            }
        }
    }

    void copy_higher_half(std::uintptr_t root, std::uintptr_t src_root) {
        auto src_table = (std::uint64_t*)(src_root + memory::hhdm_base);
        auto table = (std::uint64_t*)(root + memory::hhdm_base);

        for(int i = 256; i < 512; i++)
            table[i] = src_table[i];
    }

    bool is_there_dirty_bit_support() {
        return true;
    }

    bool is_dirty_address(std::uintptr_t root, std::uintptr_t virt) {
        return (get_raw_page(root, virt) & PTE_DIRTY) ? true : false;
    }

    void clear_dirty_bit(std::uintptr_t root, std::uintptr_t virt) {
        auto page = get_raw_page(root, virt);
        if(page != 0) {
            page &= ~(PTE_DIRTY);
            x86_64_map_page(root, page & PTE_MASK_VALUE, virt, page & ~(PTE_MASK_VALUE));
        }
    }
    
    void setup_dirty_bit(std::uintptr_t root, std::uintptr_t virt) {
        auto page = get_raw_page(root, virt);
        if(page != 0) {
            page |= PTE_DIRTY;
            x86_64_map_page(root, page & PTE_MASK_VALUE, virt, page & ~(PTE_MASK_VALUE));
        }
    }
};