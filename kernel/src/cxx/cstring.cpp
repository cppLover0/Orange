#include <cstring>
#include <cstdint>

namespace std {
    void* memmove(void* dest, const void* src, std::size_t n) {
        std::uint8_t* d = (std::uint8_t*)dest;
        const std::uint8_t* s = (const std::uint8_t*)src;

        if(d < s) {
            for(std::size_t i = 0; i < n; i++) {
                d[i] = s[i];
            }
        } else {
            for(std::size_t i = n;i > 0; i--) {
                d[i - 1] = s[i - 1];
            }
        }

        return d;
    }

    void* memcpy(void* dest, const void* src, std::size_t n) {
        std::uint8_t* d = (std::uint8_t*)dest;
        const std::uint8_t* s = (const std::uint8_t*)src;

        for(std::size_t i = 0; i < n; i++) {
            d[i] = s[i];
        }

        return d;
    }

    void* memset(void* s, int c, std::size_t n) {
        std::uint8_t* p = (std::uint8_t*)s;

        for(std::size_t i = 0; i < n; i++) {
            p[i] = (std::uint8_t)c;
        }

        return s;
    }

    std::size_t strlen(const char* s) {
        std::size_t i = 0;

        while(s[i] != '\0')
            i++;

        return i;
    }

    int memcmp(const void* s1, const void* s2, std::size_t n) {
        auto p1 = (const std::uint8_t*)s1;
        auto p2 = (const std::uint8_t*)s2;

        for(std::size_t i = 0; i < n; i++) {
            if(p1[i] != p2[i])
                return (p1[i] < p2[i]) ? -1 : 1;
        }

        return 0;
    }
}

extern "C" {

void* memcpy(void* __restrict dest, const void* __restrict src, std::size_t n) {
    return std::memcpy(dest, src, n);
}

void* memset(void* s, int c, std::size_t n) {
    return std::memset(s, c, n);
}

void* memmove(void* dest, const void* src, std::size_t n) {
    return std::memmove(dest, src, n);
}

int memcmp(const void* s1, const void* s2, std::size_t n) {
    return std::memcmp(s1, s2, n);
}

}