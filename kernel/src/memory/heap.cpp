#include <memory/heap.hpp>
#include <misc/locks/spinlock.hpp>

namespace memory::heap { 
    misc::locks::spinlock heap_lock;

    void* malloc(std::size_t len) {
        auto s = heap_lock.lock();
        auto result = internal_malloc(len);
        heap_lock.unlock(s);
        return result;
    }

    void free(void* p, std::size_t len) {
        auto s = heap_lock.lock();
        internal_free(p, len);
        heap_lock.unlock(s);
    }
};