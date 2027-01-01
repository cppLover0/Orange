#include <arch/arch.hpp>
#include <cstdint>

namespace arch::asm_ {
    
    bool are_interrupts_enabled() {
        std::uint64_t flags = 0;
        asm volatile("pushfq; pop %0;" : "=r"(flags) : : "memory");
        return (flags & (1 << 9)) ? true : false;
    }

    bool disable_interrupts() {
        std::uint64_t flags = 0;
        asm volatile("pushfq; pop %0; cli" : "=r"(flags) : : "memory");
        return (flags & (1 << 9)) ? true : false;
    }

    bool enable_interrupts() {
        std::uint64_t flags = 0;
        asm volatile("pushfq; pop %0; sti" : "=r"(flags) : : "memory");
        return (flags & (1 << 9)) ? true : false;
    }

    void pause() {
        asm volatile("pause");
    }

    void hcf() {
        for(;;) { asm volatile("cli; hlt"); }
        __builtin_unreachable();
    }

};