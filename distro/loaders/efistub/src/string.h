#pragma once

inline static void *memset(void *dest, int val, unsigned long count) {
    unsigned char *ptr = (unsigned char *)dest;
    
    while (count--) 
        *ptr++ = (unsigned char)val;
    
    return dest;
}

inline static void *memcpy(void *dest, const void *src, unsigned long count) {
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    
    while (count--) 
        *d++ = *s++;
    
    return dest;
}

inline static int strcmp(const char *s1, const char *s2) {
    while (*s1 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (unsigned char)*s1 - (unsigned char)*s2;
}

inline static int strlen(const char *s) {
    const char *p = s;
    while (*p)
        p++;
    return (int)(p - s);
}

inline static int memcmp(const void *s1, const void *s2, unsigned long n) {
    const unsigned char* p1 = (const unsigned char*)s1;
    const unsigned char* p2 = (const unsigned char*)s2;
    while (n--) {
        if (*p1 != *p2)
            return *p1 - *p2;
        p1++;
        p2++;
    }
    return 0;
}

inline static char* strtok(char* str, char delim, char** next) {
    if(!next)
        return 0;

    if(str)
        *next = str;

    if(!*next)
        return 0;

    while(**next == delim)
        (*next)++;

    if(**next == '\0') {
        *next = (char*)0;
        return 0;
    }

    char* start = *next;

    while(**next != '\0' && **next != delim)
        (*next)++;

    if(**next == delim) {
        **next = '\0';
        (*next)++;
    } else {
        *next = (char*)0;
    }

    return start;
}

inline static unsigned char ascii_tolower(unsigned char c) {
    if(c >= 'A' && c <= 'Z') {
        return c + ('a' - 'A');
    }
    return c;
}

inline static int strcasecmp(const char *s1, const char *s2) {
    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;
    unsigned char c1, c2;

    while(*p1 != '\0') {
        c1 = ascii_tolower(*p1);
        c2 = ascii_tolower(*p2);

        if (c1 != c2) {
            return (int)c1 - (int)c2;
        }
        p1++;
        p2++;
    }

    return (int)ascii_tolower(*p1) - (int)ascii_tolower(*p2);
}
