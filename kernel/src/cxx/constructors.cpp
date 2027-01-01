#include <cxx/constructors.hpp>
#include <cstdint>

extern void (*__init_array[])();
extern void (*__init_array_end[])();

void cxx::constructors::init() {
    for (std::size_t i = 0; &__init_array[i] != __init_array_end; i++) {
        __init_array[i]();
    }
}