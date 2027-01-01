#pragma once

#include <atomic>
#include <cstdint>

#include <arch/arch.hpp>

namespace misc::locks {
    class spinlock {
    private:
        std::atomic_flag flag = ATOMIC_FLAG_INIT;
    public:
        bool lock() {
            bool state = arch::asm_::disable_interrupts();

            while (flag.test_and_set(std::memory_order_acquire)) {
                while (flag.test(std::memory_order_relaxed)) {
                    arch::asm_::pause();
                }
            }

            return state;
        }

        bool try_lock() {
            return !flag.test_and_set(std::memory_order_acquire);
        }

        void unlock(bool state) {
            flag.clear(std::memory_order_release);

            if(state == true)
                arch::asm_::enable_interrupts();
        }

    };
};