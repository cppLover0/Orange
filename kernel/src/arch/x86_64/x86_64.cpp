#include <cstdint>
#include <arch/arch.hpp>
#include <arch/x86_64/cpu/early_gdt.hpp>
#include <misc/debug/logging.hpp>

namespace arch {
    void init(arch_stage stage) {
        switch(stage) {
            case arch_stage::early: 
                x86_64::early_gdt::init();
                break;
            default:
                for(;;);
        };
    }

    const char* name() {
        return "x86_64";
    }

    int current_paging_level = 4;
    [[gnu::weak]] void setup_paging_level_from_bootloader(int level) {
        current_paging_level = level;
    }

    int paging_level() {
        return current_paging_level;
    }

}