#pragma once

#include <cstdint>

#define ALIGNUP(val, align)   (((val) + ((align) - 1)) & ~((align) - 1))
#define ALIGNDOWN(val, align) ((val) & ~((align) - 1))

namespace memory {
    inline std::uintptr_t hhdm_base = 0;
}