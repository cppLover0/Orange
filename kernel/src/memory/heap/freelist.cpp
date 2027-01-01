#include <.config.h>
#ifdef HEAP_FREELIST
#include <memory/pmm.hpp>
#include <misc/debug/assert.hpp>
#include <misc/debug/logging.hpp>
#include <misc/algorithms.hpp>
#include <memory/misc.hpp>
#include <cstring>

namespace memory::heap {

    std::uintptr_t* freelist_levels[12] = {};

    // allocate 2mb memory for block
    void allocate_new_block(int order) {
        auto new_block = (std::uintptr_t*)(memory::pmm::alloc(2 * 1024 * 1024, memory::pmm::pmm_flags::none).physical_address + memory::hhdm_base);
        std::size_t size_of_block = algorithms::pow2(order);
        
        auto put_freelist = [order](std::uintptr_t* block) {
            *block = (std::uintptr_t)(freelist_levels[order]);
            freelist_levels[order] = block;
        };
        
        for(std::size_t i = 0; i < (2 * 1024 * 1024) / size_of_block; i++) {
            put_freelist((std::uintptr_t*)((std::uintptr_t)new_block + (i * size_of_block)));
        }
    }

    void init() {
        for(int i = 3; i < 12; i++) {
            allocate_new_block(i);
        }

        log("freelist heap for size %lli-%lli, freelist_blocks is 0x%p\n", algorithms::pow2(3), algorithms::pow2(11), freelist_levels);
    }

    void* internal_malloc(std::size_t len) {
        assert(len <= 2048, "tried to allocate memory > 2048 bytes in heap: %lli !", len);
        auto order = algorithms::size_to_order_not_buddy(len, 3);

        if(freelist_levels[order] == nullptr) {
            allocate_new_block(order);
        }

        auto block = freelist_levels[order];
        freelist_levels[order] = (std::uintptr_t*)(*block);
        std::memset(block, 0, algorithms::pow2(order));
        return (void*)block;
    }

    void internal_free(void* p, std::size_t len) {
        if(p == nullptr) return;
        auto order = algorithms::size_to_order_not_buddy(len, 3);
        auto block = (std::uintptr_t*)p;
        *block = (std::uintptr_t)(freelist_levels[order]);
        freelist_levels[order] = block;
    }   

};

#endif