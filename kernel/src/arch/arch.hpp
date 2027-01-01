#pragma once

#include <cstdint>

namespace arch {
    enum class arch_stage {
        early = 0,
        stage1 = 1,
        stage2 = 2,
        mp = 3
    };

    void init(arch_stage stage);
    const char* name();

    [[gnu::weak]] void setup_paging_level_from_bootloader(int level);
    
    int paging_level();

    namespace asm_ {
        bool are_interrupts_enabled();
        bool disable_interrupts();
        bool enable_interrupts();
        void pause();

        void hcf();
    };
    
    void panic(const char* message);

}