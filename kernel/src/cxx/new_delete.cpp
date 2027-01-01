#include <cstdlib>
#include <misc/debug/assert.hpp>

void* operator new(std::size_t size) {
    return std::malloc(size);
}

void* operator new[](std::size_t size) {
    return std::malloc(size);
}

void operator delete(void* ptr, std::size_t size) {
    if (ptr) std::free(ptr, size);
}

void operator delete[](void* ptr, std::size_t size) {
    if (ptr) std::free(ptr, size);
}

void operator delete(void* p) {
    assert(0, "delete without size is banned: 0x%p", p);
}

void operator delete[](void* p) {
    assert(0, "delete without size is banned: 0x%p", p);
}
