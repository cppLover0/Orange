#pragma once

#include <cstdint>

namespace memory::heap {
    void init();

    void* malloc(std::size_t len);
    void free(void* p, std::size_t len);

    void* internal_malloc(std::size_t len);
    void internal_free(void* p, std::size_t len);

    [[gnu::weak]] void extra_init();
};