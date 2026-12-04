#pragma once

#define ORANGE_EFI
#include <orange.h>

#include <efi.h>
#include <efilib.h>

#define ALIGNUP(val, align)   (((val) + ((align) - 1)) & ~((align) - 1))
#define ALIGNDOWN(val, align) ((val) & ~((align) - 1))

typedef unsigned long size_t;

EFI_PHYSICAL_ADDRESS init_pool(size_t size);
void* allocate(size_t size);

void* allocate_temp(size_t size);
void free_temp(void* temp, size_t size);

void* allocate_kernel_and_modules_memory(size_t size);

// will allocate (usable_memory / 2mb) * 8 + 8mb (should be enough)
void init_paging_reclaimable_memory();
void* allocate_page();

orange_memory_map_t* get_memory_map_and_exit_boot_services(EFI_HANDLE ImageHandle, orange_framebuffer_t* fbs);

