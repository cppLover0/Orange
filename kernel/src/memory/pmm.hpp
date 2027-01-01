#pragma once

#include <cstdint>
#include <boot/orange.h>

namespace memory {
    namespace pmm {
        
        enum class pmm_flags {
            none = 0,
            low_4gb = 1,
            zeroed = 2,
            low_4gb_zeroed = 3
        };

        struct allocation_result {
            std::uint64_t physical_address; // free/alloc
            std::uint64_t physical_length; // alloc
            std::uint64_t size; // free/alloc
            pmm_flags flags; // alloc
        };

        void init(orange_memory_map* mem_map);
        void reclaim_bootloader_memory(orange_memory_map* mem_map);

        allocation_result internal_alloc(std::uint64_t size, pmm_flags flags);
        void internal_free(allocation_result alloc_result);

        allocation_result alloc(std::uint64_t size, pmm_flags flags);
        void free(allocation_result alloc_result);

        void extra_init();

    };
};