#pragma once

#if defined(__x86_64__)

static inline void cpuid(unsigned int leaf, unsigned int subleaf, unsigned int* eax, unsigned int* ebx, unsigned int* ecx, unsigned int* edx) {
    asm volatile ("cpuid" : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx) : "a"(leaf), "c"(subleaf));
}

static inline unsigned long long rdmsr(unsigned int msr) {
    unsigned int low, high;
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return ((unsigned long long)high << 32) | low;
}

static inline void wrmsr(unsigned int msr, unsigned long long val) {
    unsigned int low = (unsigned int)val;
    unsigned int high = (unsigned int)(val >> 32);
    asm volatile("wrmsr" : : "c"(msr), "a"(low), "d"(high));
}

static inline void outb(unsigned short port, unsigned char val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

extern void start_kernel(unsigned long long entry_point, unsigned int new_cr3, unsigned long long boot_info);

#else
#error "efistub is supported only for x86_64"
#endif
