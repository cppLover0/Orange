
#define ORANGE_EFI
#include <orange.h>

#include <memory_map.h>
#include <efi.h>
#include <efilib.h>
#include <string.h>

EFI_PHYSICAL_ADDRESS allocate_pages(size_t size, int type) {
again:
    EFI_PHYSICAL_ADDRESS result = 0xFFFFFFFF;
    EFI_STATUS status = uefi_call_wrapper(gBS->AllocatePages, 4, AllocateMaxAddress, type, ALIGNUP(size, 4096) / 4096, &result);

    if(EFI_ERROR(status)) {
        Print(L"failed to alloc memory size %d: %r\n", size, status);
        return 0;
    }

    if(result == 0) {
        // try to allocate again
        Print(L"idfk what to do with zero");
        goto again;
    }

    return result;
}

// i want to allocate with efi third times: pool for memory map, framebuffers and etc (bootloader info), kernel and initrd, paging

struct memory_map_pool* pool_head = O_NULL;

EFI_PHYSICAL_ADDRESS heap_pool = 0;
EFI_PHYSICAL_ADDRESS paging_pool = 0;

EFI_PHYSICAL_ADDRESS init_pool(size_t size) {
    heap_pool = allocate_pages(size, EfiLoaderCode);
    return heap_pool;
}

void* allocate(size_t size) {
    size = ALIGNUP(size, sizeof(o_uintptr_t));
    heap_pool = ALIGNUP(heap_pool, sizeof(o_uintptr_t)); // always align it 
    EFI_PHYSICAL_ADDRESS old = heap_pool;
    heap_pool += size;
    memset((void*)old, 0, size);
    return (void*)old;
}

void* allocate_temp(size_t size) {
    EFI_PHYSICAL_ADDRESS result = 0;

    EFI_STATUS status = uefi_call_wrapper(BS->AllocatePages, 4, AllocateAnyPages, EfiBootServicesData, ALIGNUP(size, 4096) / 4096, &result);

    if(EFI_ERROR(status)) {
        Print(L"failed to allocate %d bytes: %r", size, status);
        for(;;);
    }

    memset((void*)result, 0, ALIGNUP(size, 4096));

    return (void*)result;
}

void free_temp(void* temp, size_t size) {
    uefi_call_wrapper(BS->FreePages, 2, (EFI_PHYSICAL_ADDRESS)temp, ALIGNUP(size, 4096) / 4096);
}

void* allocate_kernel_and_modules_memory(size_t size) {
again:
    EFI_PHYSICAL_ADDRESS result = 0;
    EFI_STATUS status = uefi_call_wrapper(gBS->AllocatePages, 4, AllocateAnyPages, EfiLoaderCode, ALIGNUP(size, 4096) / 4096, &result);

    if(EFI_ERROR(status)) {
        Print(L"failed to alloc memory size %d: %r\n", size, status);
        return NULL;
    }

    if(result == 0) {
        // try to allocate again
        Print(L"idfk what to do with zero");
        goto again;
    }

    return (void*)result;
}

CHAR16* GetMemoryTypeString(UINT32 type) {
    switch (type) {
        case EfiReservedMemoryType:      return L"Reserved";
        case EfiLoaderCode:              return L"LoaderCode";
        case EfiLoaderData:              return L"LoaderData";
        case EfiBootServicesCode:        return L"BootServicesCode";
        case EfiBootServicesData:        return L"BootServicesData";
        case EfiRuntimeServicesCode:     return L"RuntimeServicesCode";
        case EfiRuntimeServicesData:     return L"RuntimeServicesData";
        case EfiConventionalMemory:      return L"Conventional (FREE)";
        case EfiACPIReclaimMemory:       return L"ACPI Reclaim";
        case EfiACPIMemoryNVS:           return L"ACPI NVS";
        case EfiMemoryMappedIO:          return L"MMIO";
        case EfiMemoryMappedIOPortSpace: return L"MMIO Port Space";
        case EfiPalCode:                 return L"PalCode";
        case EfiPersistentMemory:        return L"Persistent";
        default:                         return L"Unknown";
    }
}

// will allocate (usable_memory / 2mb) * 8 + 8mb (should be enough)
void init_paging_reclaimable_memory() {
    EFI_STATUS status;
    UINTN memory_map_size = 0;
    EFI_MEMORY_DESCRIPTOR* memory_map = NULL;
    UINTN map_key;
    UINTN descriptor_size;
    UINT32 descriptor_version;

    status = uefi_call_wrapper(BS->GetMemoryMap, 5, &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);

    if(status == EFI_BUFFER_TOO_SMALL) {
        memory_map_size += 2 * descriptor_size;
        status = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData, memory_map_size, (VOID**)&memory_map);
        if(EFI_ERROR(status)) {
            Print(L"failed to allocate pull for memory map");
            return;
        }
    }

    status = uefi_call_wrapper(BS->GetMemoryMap, 5, &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);
    if(EFI_ERROR(status)) {
        Print(L"failed to get memory map: %r\n", status);
        return;
    }

    UINTN memmap_size = memory_map_size / descriptor_size;
    o_uintptr_t mem_map = (o_uintptr_t)memory_map;

    size_t usable_memory = 0;

    for (UINTN i = 0; i < memmap_size; i++) {
        EFI_MEMORY_DESCRIPTOR* entry = (EFI_MEMORY_DESCRIPTOR*)mem_map;

        if(entry->Type == EfiConventionalMemory || entry->Type == EfiBootServicesCode || entry->Type == EfiBootServicesData || entry->Type == EfiLoaderCode || entry->Type == EfiLoaderData)
            usable_memory += (entry->NumberOfPages * 4096); // approved

        mem_map += descriptor_size;
    }

    status = uefi_call_wrapper(BS->FreePool, 1, (void*)memory_map);
    if(EFI_ERROR(status)) {
        Print(L"bs: %r\n", status);
        return;
    }

    // i dont want to call efi stuff anymore so just allocate big pool for paging (it anyway will be freed by kernel)
    paging_pool = allocate_pages(((usable_memory / (2 * 1024 * 1024)) * 8) + (8 * 1024 * 1024), EfiLoaderData);
}

void* allocate_page() {
    void* old = (void*)paging_pool;
    memset(old, 0, 4096);
    paging_pool += 4096; // idc about align because its already aligned by page size

    if(((o_uintptr_t)old & (4096 - 1)) != 0) {
        Print(L"page is not aligned sad meow");
    }

    return old;
}

void reg_memory_map_type(orange_memory_map_t* map, orange_memory_map_object_t** last, int type, EFI_MEMORY_DESCRIPTOR* entry) {
    o_uint64_t base = entry->PhysicalStart;
    o_uint64_t size = entry->NumberOfPages * 4096;

    if(base == 0) { // i hate zero page
        base += 4096;
        size -= 4096;

        if(size == 0)
            return;
    }

    if (*last != NULL && (*last)->type == type && ((*last)->base + (*last)->size) == base) {
        (*last)->size += size; 
        return;
    }

    orange_memory_map_object_t* new_obj = (orange_memory_map_object_t*)allocate(sizeof(orange_memory_map_object_t));
    new_obj->base = base;
    new_obj->size = size;
    new_obj->type = type;
    new_obj->next = NULL;

    if(*last != NULL) {
        (*last)->next = new_obj;
        *last = new_obj;
    } else {
        *last = new_obj;
        map->head = new_obj;
    }
}

orange_memory_map_t* get_memory_map_and_exit_boot_services(EFI_HANDLE ImageHandle, orange_framebuffer_t* fbs) {
    orange_memory_map_t* map = (orange_memory_map_t*)allocate(sizeof(orange_memory_map_t));
    orange_memory_map_object_t* last = NULL;

    EFI_STATUS status;
    UINTN memory_map_size = 0;
    EFI_MEMORY_DESCRIPTOR* memory_map = NULL;
    UINTN map_key;
    UINTN descriptor_size;
    UINT32 descriptor_version;

    status = uefi_call_wrapper(BS->GetMemoryMap, 5, &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);

    if(status == EFI_BUFFER_TOO_SMALL) {
        memory_map_size += 2 * descriptor_size;
        status = uefi_call_wrapper(BS->AllocatePool, 3, EfiLoaderData, memory_map_size, (VOID**)&memory_map); 
        if(EFI_ERROR(status)) {
            Print(L"bad things are hapenign: %r", status);
            return NULL;
        }
    }

    UINTN allocated_buffer_size = memory_map_size;

    status = uefi_call_wrapper(BS->GetMemoryMap, 5, &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);
    if(EFI_ERROR(status)) {
        Print(L"failed to get memory map: %r\n", status);
        return NULL;
    }

    status = uefi_call_wrapper(BS->ExitBootServices, 2, ImageHandle, map_key);
    if(EFI_ERROR(status)) {
        memory_map_size = allocated_buffer_size;
        uefi_call_wrapper(BS->GetMemoryMap, 5, &memory_map_size, memory_map, &map_key, &descriptor_size, &descriptor_version);
        status = uefi_call_wrapper(BS->ExitBootServices, 2, ImageHandle, map_key);
        if(EFI_ERROR(status)) {
            Print(L"failed to exit boot services: %r\n", status);
            return NULL;
        }
    }

    UINTN memmap_size = memory_map_size / descriptor_size;
    o_uintptr_t mem_map = (o_uintptr_t)memory_map;

    for (UINTN i = 0; i < memmap_size; i++) {
        EFI_MEMORY_DESCRIPTOR *entry = (EFI_MEMORY_DESCRIPTOR*)mem_map;

        if(entry->Type == EfiConventionalMemory || entry->Type == EfiBootServicesCode || entry->Type == EfiBootServicesData) {
            reg_memory_map_type(map, &last, ORANGE_USABLE_MEMORY, entry);
        } else if(entry->Type == EfiLoaderCode) {
            reg_memory_map_type(map, &last, ORANGE_BOOTLOADER_AND_KERNEL_MEMORY, entry);
        } else if(entry->Type == EfiLoaderData) {
            reg_memory_map_type(map, &last, ORANGE_PAGING_MEMORY, entry);
        } 

        mem_map += descriptor_size;
    }

    orange_framebuffer_t* current_fb = fbs;
    while(current_fb != NULL) {
        EFI_MEMORY_DESCRIPTOR entry = {0};
        entry.NumberOfPages = current_fb->size / 4096;
        entry.PhysicalStart = current_fb->base;
        reg_memory_map_type(map, &last, ORANGE_FRAMEBUFFER_MEMORY, &entry);
        current_fb = current_fb->next;
    }

end:
    return map;
}
