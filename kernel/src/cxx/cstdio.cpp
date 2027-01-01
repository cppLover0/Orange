
#define NANOPRINTF_USE_FIELD_WIDTH_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_PRECISION_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_LARGE_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_SMALL_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_FLOAT_FORMAT_SPECIFIERS 0
#define NANOPRINTF_USE_BINARY_FORMAT_SPECIFIERS 1
#define NANOPRINTF_USE_WRITEBACK_FORMAT_SPECIFIERS 0
#define NANOPRINTF_IMPLEMENTATION
#include <nanoprintf.h>
#include <cstdio>

#include <misc/debug/logging.hpp>

namespace std {
    int vsnprintf(char* buffer, std::size_t buf_size, const char* fmt, va_list vlist) {
        int rv = npf_vsnprintf(buffer, buf_size, fmt, vlist);
        return rv;
    }

    void printf(const char* fmt, ...) {
        va_list val;
        va_start(val, fmt);
        char buffer[4096] = {};
        int len = vsnprintf(buffer, 4096, fmt, val);
        misc::debug::logging::print(buffer, len);
        va_end(val);
    }
}