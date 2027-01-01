#include <arch/arch.hpp>
#include <misc/debug/logging.hpp>

namespace arch {
    void panic(const char* message) {
        arch::asm_::disable_interrupts();
        log("Panic with message \"%s\"\n", message);
        arch::asm_::hcf();
    }
}