#include <memory/pmm.hpp>
#include <misc/locks/spinlock.hpp>

namespace memory::pmm {

    misc::locks::spinlock pmm_lock;

    allocation_result alloc(std::uint64_t size, pmm_flags flags) {
        bool state = pmm_lock.lock();
        auto result = internal_alloc(size, flags);
        pmm_lock.unlock(state);
        return result;
    }
   
    void free(allocation_result alloc_result) {
        bool state = pmm_lock.lock();
        internal_free(alloc_result);
        pmm_lock.unlock(state);
    }

};