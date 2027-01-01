#pragma once

typedef unsigned short o_wchar_t;
typedef unsigned long long o_uint64_t;
typedef unsigned int o_uint32_t;
typedef unsigned short o_uint16_t;
typedef unsigned char o_uint8_t;
typedef unsigned long o_uintptr_t;
#define O_NULL (void*)0

// i dont see point of putting reserved memory to memmap

#define ORANGE_USABLE_MEMORY 1
#define ORANGE_FRAMEBUFFER_MEMORY 2
#define ORANGE_BOOTLOADER_AND_KERNEL_MEMORY 3
#define ORANGE_PAGING_MEMORY 4

inline static const char* orange_memmap_type_to_str(int type) {
    switch (type)
    {
    case ORANGE_USABLE_MEMORY:
        return "Usable";
    case ORANGE_FRAMEBUFFER_MEMORY:
        return "Framebuffer";
    case ORANGE_BOOTLOADER_AND_KERNEL_MEMORY:
        return "Bootloader and kernel";
    case ORANGE_PAGING_MEMORY:
        return "Reclaimable paging";
    default:
        return "Unknown";
    }
    return "Unknown";
}

#if defined(ORANGE_EFI)

// for tests to print in efi 
inline static const o_wchar_t* L_orange_memmap_type_to_str(int type) {
    switch (type)
    {
    case ORANGE_USABLE_MEMORY:
        return L"Usable";
    case ORANGE_FRAMEBUFFER_MEMORY:
        return L"Framebuffer";
    case ORANGE_BOOTLOADER_AND_KERNEL_MEMORY:
        return L"Bootloader and kernel";
    case ORANGE_PAGING_MEMORY:
        return L"Reclaimable paging";
    default:
        return L"Unknown";
    }
    return L"Unknown";
}

#endif

typedef struct [[gnu::packed]] orange_memory_map_object {
    o_uint64_t base;
    o_uint64_t size;
    int type;
    struct orange_memory_map_object* next;
} orange_memory_map_object_t;

typedef struct [[gnu::packed]] orange_memory_map {
    orange_memory_map_object_t* head;
} orange_memory_map_t;

typedef struct [[gnu::packed]] orange_framebuffer {
    o_uint64_t base;
    o_uint32_t size;

    int width, height, pitch, bpp, red_mask_size, red_mask_shift, blue_mask_size, blue_mask_shift, green_mask_size, green_mask_shift, n;
    struct orange_framebuffer* next;
} orange_framebuffer_t;

#if defined(__x86_64__)

struct [[gnu::packed]] orange_pat_info {
    int wb_pos; // (0x6ull << wb_pos)
    int wt_pos;
    int uc_minus_pos;
    int uc_pos;
    int wp_pos;
    int wc_pos;

    o_uint64_t wc_paging_flags;
    o_uint64_t wc_paging_flags_2mb;

    o_uint64_t nc_paging_flags;
};

#endif

typedef enum : int {
    orange_module_kernel_initrd = 0,
    orange_module_userspace_initrd = 1,
    orange_module_other = 2   
} orange_module_type_t;

struct [[gnu::packed]] orange_module {  
    void* base;
    char* file_path;
    o_uint64_t phys;
    o_uint64_t length;
    orange_module_type_t type;

    struct orange_module* next;
};

// bootloader info can be everywhere, force kernel to save it
typedef struct [[gnu::packed]] orange_bootloader_info {
    struct orange_framebuffer* framebuffers;
    struct orange_memory_map mem_map;
    struct orange_module* modules;

#if defined(__x86_64__)
    struct orange_pat_info pat_info;
#endif 

    char loader_name[32];
    int paging_level;

    o_uintptr_t kernel_physical_address; 
    o_uintptr_t kernel_virtual_address; // usually 0xffffffff80000000 but loader can change it
    o_uintptr_t kernel_memory_size;
    o_uintptr_t hhdm;
    o_uint64_t rsdp;
} orange_bootloader_info_t;