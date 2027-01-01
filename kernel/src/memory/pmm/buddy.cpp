#include <.config.h>

#ifdef PMM_BUDDY

#include <memory/pmm.hpp>
#include <misc/debug/logging.hpp>
#include <memory/misc.hpp>
#include <misc/algorithms.hpp>
#include <arch/arch.hpp>
#include <memory/mmu.hpp>

#include <stdint.h>
#include <cstring>

// BUDDY_MAX_LEVEL

namespace memory::pmm {
    
    struct buddy_node {
        buddy_node* next;
        buddy_node* prev;
    };

    buddy_node* buddy_freelists[BUDDY_MAX_LEVEL + 1] = {};
    std::uint64_t* buddy_bitmaps[BUDDY_MAX_LEVEL + 1] = {};
    std::uint64_t highest_possible_memory = 0;
    std::uint64_t usable_memory = 0;

    void* bitmap_pool = nullptr;
    std::size_t size_of_bitmaps = 0;

    namespace buddy_bitmap {
        void set(std::uint64_t address, int order) {
            std::uint64_t idx = (address >> 12) >> order;
            buddy_bitmaps[order][idx >> 6] |= (1ull << (idx & 63));
        }

        void clear(std::uint64_t address, int order) {
            std::uint64_t idx = (address >> 12) >> order;
            buddy_bitmaps[order][idx >> 6] &= ~(1ull << (idx & 63));
        }

        bool get(std::uint64_t address, int order) {
            std::uint64_t idx = (address >> 12) >> order;
            return ((buddy_bitmaps[order][idx >> 6] & (1ull << (idx & 63)))) ? true : false;
        }
    }

    void buddy_insert(std::uint64_t phys, int level) {
        buddy_bitmap::clear(phys, level);

        auto node = (buddy_node*)(phys + memory::hhdm_base);
        
        node->prev = nullptr;
        node->next = buddy_freelists[level];

        if(buddy_freelists[level] != nullptr) {
            buddy_freelists[level]->prev = node;
        }

        buddy_freelists[level] = node;
    }

    void buddy_remove(std::uint64_t phys, int level) {
        auto node = (buddy_node*)(phys + memory::hhdm_base);

        if(node->prev != nullptr) {
            node->prev->next = node->next;
        } else {
            buddy_freelists[level] = node->next;
        }

        if(node->next != nullptr)
            node->next->prev = node->prev;

        node->next = nullptr;
        node->prev = nullptr;
    }

    std::uint64_t get_twin_address(std::uint64_t address, int order) {
        return address ^ (1ull << (12 + order));
    }

    std::uint64_t get_parent_address(std::uint64_t address, int order) {
        return address & ~(1ull << (12 + order));
    }

    void split(std::uint64_t address, int current_order, int required_order) {
        if(current_order == required_order)
            return;

        buddy_bitmap::set(address, current_order);
        int new_order = current_order - 1;
        buddy_insert(get_twin_address(address, new_order), new_order);

        if(new_order == required_order) {
            buddy_insert(address, new_order);
            return;
        }

        split(address, new_order, required_order);
    }

    void try_merge(std::uint64_t address, int current_order) {
        if(buddy_bitmap::get(address, current_order) == true || buddy_bitmap::get(get_twin_address(address, current_order), current_order) == true)
            return;

        if(current_order == BUDDY_MAX_LEVEL)
            return;

        buddy_remove(address, current_order);
        buddy_remove(get_twin_address(address, current_order), current_order);

        buddy_bitmap::clear(address, current_order);
        buddy_bitmap::clear(get_twin_address(address, current_order), current_order);

        buddy_bitmap::clear(get_parent_address(address, current_order), current_order + 1);
        buddy_insert(get_parent_address(address, current_order), current_order + 1);
        
        try_merge(get_parent_address(address, current_order), current_order + 1);
    }

    void init(orange_memory_map* mem_map) {
        auto current = mem_map->head;
        while(current) {
            if(current->type == ORANGE_USABLE_MEMORY || current->type == ORANGE_PAGING_MEMORY) {
                highest_possible_memory = (current->base + current->size) > highest_possible_memory ? (current->base + current->size) : highest_possible_memory;
                usable_memory += current->size;
            }
            current = current->next;
        }

        std::uint64_t bitmap_size = ALIGNUP(ALIGNUP(highest_possible_memory, PAGE_SIZE) / PAGE_SIZE, 8) / 8;
        size_of_bitmaps = ALIGNUP(bitmap_size * (BUDDY_MAX_LEVEL + 1), PAGE_SIZE);
        
        // allocate bitmaps (try to put them in start of some memmap entry)
        
        bitmap_pool = nullptr;

        current = mem_map->head;
        while(current) {
            if(current->type == ORANGE_USABLE_MEMORY) {
                if(current->size > size_of_bitmaps) {
                    bitmap_pool = (void*)(current->base + memory::hhdm_base);
                    current->base += size_of_bitmaps; // move right
                    current->size -= size_of_bitmaps;
                    break;
                }
            }

            current = current->next;
        }

        std::memset(bitmap_pool, 0, size_of_bitmaps);
        for(auto i = 0ull; i < (BUDDY_MAX_LEVEL + 1); i++) {
            buddy_bitmaps[i] = (std::uint64_t*)((std::uint64_t)bitmap_pool + (i * bitmap_size));
        }

        current = mem_map->head;
        while (current) {
            if(current->type == ORANGE_USABLE_MEMORY) {
                std::uint64_t new_base = ALIGNUP(current->base, algorithms::pow2(BUDDY_MAX_LEVEL + 12));
                std::uint64_t offset = new_base - current->base;

                if(current->size > offset) {
                    std::uint64_t aligned_size = ALIGNDOWN(current->size - offset, algorithms::pow2(BUDDY_MAX_LEVEL + 12));

                    for(std::uint64_t i = 0; i < aligned_size; i += algorithms::pow2(BUDDY_MAX_LEVEL + 12)) {
                        buddy_insert(new_base + i, BUDDY_MAX_LEVEL);
                    }
                }
            }
            current = current->next;
        }

        log("usable memory: %lli mb\n", (usable_memory / 1024) / 1024);

        internal_alloc(PAGE_SIZE, pmm_flags::zeroed);
    }

    std::uint64_t search_memory_in_level(std::uint64_t max, int order) {
        buddy_node* start = buddy_freelists[order];
        
        auto current = start;
        while(current) {
            if(((std::uint64_t)current - memory::hhdm_base) < max)
                return (std::uint64_t)current - memory::hhdm_base;
            current = current->next;
        }

        return 0;
    }

    void mark_as_used(std::uint64_t phys, int order) {
        buddy_remove(phys, order);
        buddy_bitmap::set(phys, order);
    }

    allocation_result internal_alloc(std::uint64_t size, pmm_flags flags) {
        size = ALIGNUP(size, PAGE_SIZE);
        int order = algorithms::size_to_order(size);

        if(order > (int)BUDDY_MAX_LEVEL) {
            log("tried to allocate memory more than buddy max level %d: %lli bytes", BUDDY_MAX_LEVEL, size);
            arch::asm_::hcf();
        }

        allocation_result result = {};

        std::uint64_t max_addr = (flags == pmm_flags::low_4gb || flags == pmm_flags::low_4gb_zeroed) ? UINT32_MAX : UINT64_MAX;
        std::uint64_t addr = search_memory_in_level(max_addr, order);

        if(addr != 0) {
            mark_as_used(addr, order);
            result.physical_address = addr;
        } else {
            std::uint64_t to_split = 0;
            int to_split_order = 0;

            for(int i = order + 1; i <= (int)BUDDY_MAX_LEVEL; i++) {
                std::uint64_t next_try = search_memory_in_level(max_addr, i);
                if(next_try != 0) {
                    to_split = next_try;
                    to_split_order = i;
                    break;
                }
            }

            if(to_split != 0) {

                buddy_remove(to_split, to_split_order);
                buddy_bitmap::clear(to_split, to_split_order);

                split(to_split, to_split_order, order);
                std::uint64_t final_try = search_memory_in_level(max_addr, order);
                if(final_try != 0) {
                    mark_as_used(final_try, order);
                    result.physical_address = final_try;
                }
            }
        }

        result.physical_length = algorithms::pow2(order + 12);
        result.size = size;
        result.flags = flags;

        if(result.physical_address == 0) {
            log("oom! failed to allocate %lli bytes\n", size);
            arch::asm_::hcf();
        }

        if(result.flags == pmm_flags::low_4gb_zeroed || result.flags == pmm_flags::zeroed) {
            std::memset((void*)(result.physical_address + memory::hhdm_base), 0, result.physical_length);
        }

        return result;
    }

    void internal_free(allocation_result alloc_result) {
        alloc_result.size = ALIGNUP(alloc_result.size, PAGE_SIZE);

        int order = algorithms::size_to_order(alloc_result.size);
        buddy_bitmap::clear(alloc_result.physical_address, order);
        buddy_insert(alloc_result.physical_address, order);

        try_merge(alloc_result.physical_address, order);
    }

    void extra_init() { // map bitmaps
        memory::mmu::map_range(memory::mmu::kernel_root, (std::uint64_t)bitmap_pool - memory::hhdm_base, (std::uintptr_t)bitmap_pool, size_of_bitmaps, PAGING_PRESENT | PAGING_RW);
    }

}

#endif