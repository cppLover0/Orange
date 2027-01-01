#pragma once

#include <cstdint>
#include <boot/orange.h>
#include <misc/string_header.hpp>
#include <cstdio>
// its early logging

namespace misc::debug::logging {
    void init(orange_framebuffer_t* fb);
    void print(const char* string, std::size_t size);
    void write(char c);

    constexpr misc::string_header get_function_and_class_from_pretty(const char* pretty) {
        std::size_t i = 0;
        while(pretty[i] != '\0' && pretty[i] != '(') 
            i++;

        std::size_t start = i;
        while(start > 0 && pretty[start - 1] != ' ')
            start--;

        return {pretty + start, (int)((i - start) & 0xFFFFFFFF)};
    }

    #define log(fmt, ...) do { \
        constexpr misc::string_header func = misc::debug::logging::get_function_and_class_from_pretty(__PRETTY_FUNCTION__); \
        std::printf("%.*s(): " fmt, func.length, func.string, ##__VA_ARGS__); \
    } while(0)
};
