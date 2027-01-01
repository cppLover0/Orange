#include <misc/algorithms.hpp>

namespace algorithms {
    [[gnu::weak]] int size_to_order(std::size_t size) {
        int order = 0;
        std::size_t block = 4096;
        while(block < size) {
            block <<= 1;
            ++order;
        }
        return order;
    }

    [[gnu::weak]] int size_to_order_not_buddy(std::size_t size, int min_order) {
        std::size_t v = size - 1;
        int order = 0;

        for (int shift = sizeof(std::size_t) * 4; shift > 0; shift >>= 1) {
            if (v >> shift) {
                v >>= shift;
                order += shift;
            }
        }

        order += 1;
        return (order > min_order) ? order : min_order;
    }
}