#include <cstdlib>
#include <memory/heap.hpp>

namespace std {
    void* malloc(std::size_t len) {
        return memory::heap::malloc(len);
    }

    void free(void* p, std::size_t len) {
        memory::heap::free(p, len);
    }
}