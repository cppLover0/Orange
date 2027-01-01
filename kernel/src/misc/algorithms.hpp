#pragma once

#include <cstdint>

namespace algorithms {
    [[gnu::weak]] int size_to_order(std::size_t size);
    [[gnu::weak]] int size_to_order_not_buddy(std::size_t size, int min_order);

    constexpr std::uint64_t pow2(int n) {return 1ull << n; }
}