#include <memory/mmu.hpp>
#include <memory/misc.hpp>
#include <memory/pmm.hpp>
#include <misc/debug/logging.hpp>
#include <cstring>

namespace memory::mmu {

    std::uint64_t kernel_phys = 0;
    std::uintptr_t kernel_virt = 0;
    std::uintptr_t kernel_size = 0;

    void init(orange_memory_map_t* mem_map) {
        memory::mmu::kernel_root = mmu_arch::create_root();

        map_entry(mem_map, kernel_root, ORANGE_USABLE_MEMORY, PAGING_PRESENT | PAGING_RW);
        map_entry(mem_map, kernel_root, ORANGE_PAGING_MEMORY, PAGING_PRESENT | PAGING_RW);
        map_entry(mem_map, kernel_root, ORANGE_FRAMEBUFFER_MEMORY, PAGING_PRESENT | PAGING_RW | PAGING_WC);
        map_entry(mem_map, kernel_root, ORANGE_BOOTLOADER_AND_KERNEL_MEMORY, PAGING_PRESENT | PAGING_RW);
        map_kernel(kernel_root);

        log("kernel root: 0x%p\n", kernel_root);
    }

    void map_kernel(std::uintptr_t root) {
        map_range(root, kernel_phys, kernel_virt, kernel_size, PAGING_PRESENT | PAGING_RW);
    }

    void map_range(std::uintptr_t root, std::uint64_t phys, std::uintptr_t virt, std::size_t size, paging_flags flags) {
        for(std::uintptr_t i = 0; i < size; i += PAGE_SIZE) {
            mmu_arch::map_page(root, phys + i, virt + i, flags);
        }
    }

    void map_entry(orange_memory_map_t* mem_map, std::uintptr_t root, int type, paging_flags flags) {
        auto current = mem_map->head;
        while(current) {
            if(current->type == type) 
                map_range(root, current->base, current->base + memory::hhdm_base, current->size, flags);

            current = current->next;
        }
    }

    void zero_range(std::uintptr_t root, std::uintptr_t virt, std::size_t size) {
        for(std::uintptr_t i = 0; i < size; i += PAGE_SIZE) {
            mmu_arch::map_page(root, 0, virt + i, 0);
        }
    }

    // must be used if range made from 4k pages
    void free_range(std::uintptr_t root, std::uintptr_t virt, std::size_t len)  {
        for(std::uintptr_t i = 0; i < len; i += PAGE_SIZE) {
            if(auto phys = mmu_arch::get_phys_from_page(root, virt + i); phys != 0) {
                memory::pmm::free({.physical_address = phys, .size = PAGE_SIZE});
                mmu_arch::map_page(root, 0, virt + i, 0);
            }
        }
    }

    void change_page(std::uintptr_t root, std::uintptr_t virt, paging_flags new_flags) {
        if(auto phys = mmu_arch::get_phys_from_page(root, virt); phys != 0) {
            mmu_arch::map_page(root, phys, virt, new_flags);
        }
    }

    void duplicate_range(std::uintptr_t root, std::uintptr_t src_root, std::uintptr_t virt, std::uintptr_t len, paging_flags flags) {
        for(std::uintptr_t i = 0; i < len; i += PAGE_SIZE) {
            if(auto phys = mmu_arch::get_phys_from_page(src_root, virt + i); phys != 0) {
                auto page = memory::pmm::alloc(PAGE_SIZE, memory::pmm::pmm_flags::none).physical_address;
                std::memcpy((void*)(page + memory::hhdm_base), (void*)(phys + memory::hhdm_base), PAGE_SIZE);
                mmu_arch::map_page(root, page, virt + i, flags);
            }
        } 
    }

    void pass_kernel_executable_info(std::uint64_t phys, std::uintptr_t virt, std::size_t kernel_memory_size) {
        kernel_phys = phys;
        kernel_virt = virt;
        kernel_size = kernel_memory_size;
    }
}