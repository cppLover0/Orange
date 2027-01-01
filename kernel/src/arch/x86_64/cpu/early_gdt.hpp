#pragma once

#include <cstdint>

namespace x86_64 {
    namespace early_gdt {
        void init();
        extern "C" void early_gdt_reload_segments();
    };
};