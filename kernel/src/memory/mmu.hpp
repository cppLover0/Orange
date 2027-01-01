#pragma once

#include <cstdint>
#include <boot/orange.h>

typedef unsigned int paging_flags;
#define PAGING_PRESENT (1 << 0)
#define PAGING_RW (1 << 1)
#define PAGING_USER (1 << 2)
#define PAGING_NC (1 << 3)
#define PAGING_WC (1 << 4)

#define PAGE_SIZE 4096 // always 4096

namespace memory::mmu {
    inline std::uintptr_t kernel_root;

    void init(orange_memory_map_t* mem_map);
    void map_kernel(std::uintptr_t root);
    void map_range(std::uintptr_t root, std::uint64_t phys, std::uintptr_t virt, std::size_t size, paging_flags flags);
    void map_entry(orange_memory_map_t* mem_map, std::uintptr_t root, int type, paging_flags flags); 
    void zero_range(std::uintptr_t root, std::uintptr_t virt, std::size_t size);
    void free_range(std::uintptr_t root, std::uintptr_t virt, std::size_t len);
    void change_page(std::uintptr_t root, std::uintptr_t virt, std::uintptr_t new_flags);
    void duplicate_range(std::uintptr_t root, std::uintptr_t src_root, std::uintptr_t virt, std::uintptr_t len, paging_flags flags);
    void pass_kernel_executable_info(std::uint64_t phys, std::uintptr_t virt, std::size_t kernel_memory_size);

    // filled by arch
    namespace mmu_arch {
        std::uintptr_t create_root();
        void tlb_flush(std::uintptr_t hint, std::size_t len);
        void switch_root(std::uintptr_t root);
        void map_page(std::uintptr_t root, std::uint64_t phys, std::uintptr_t virt, paging_flags flags);
        std::uint64_t get_phys_from_page(std::uintptr_t root, std::uintptr_t virt); // 0 if there's no page
        void destroy_root(std::uintptr_t root, int level);
        void fill_root(std::uintptr_t root);
        void copy_higher_half(std::uintptr_t root, std::uintptr_t src_root);
        bool is_there_dirty_bit_support();
        bool is_dirty_address(std::uintptr_t root, std::uintptr_t virt);
        void clear_dirty_bit(std::uintptr_t root, std::uintptr_t virt);
        void setup_dirty_bit(std::uintptr_t root, std::uintptr_t virt);
#if defined(__x86_64__)
        void pass_pat_info(orange_pat_info* pat_info);
#endif
    };
}