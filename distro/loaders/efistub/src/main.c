#include <efi.h>
#include <efilib.h>

#define ORANGE_EFI
#include <orange.h>

#include <pic.h>
#include <gdt.h>
#include <string.h>
#include <memory_map.h>
#include <fb.h>
#include <paging.h>
#include <disk.h>
#include <file.h>
#include <pat.h>

#include <gpt.h>
#include <elf1.h>

// i have a lot of shitcode cuz its c i hate it

void* get_rsdp(EFI_SYSTEM_TABLE* SystemTable) {
    EFI_GUID acpi_2 = ACPI_20_TABLE_GUID;
    EFI_GUID acpi_1 = ACPI_TABLE_GUID;
    void* rsdp = NULL;

    for (int i = 0; i < SystemTable->NumberOfTableEntries; i++) {
        if (CompareGuid(&SystemTable->ConfigurationTable[i].VendorGuid, &acpi_2) == 0) {
            return SystemTable->ConfigurationTable[i].VendorTable;
        } else if (CompareGuid(&SystemTable->ConfigurationTable[i].VendorGuid, &acpi_1) == 0) {
            rsdp = SystemTable->ConfigurationTable[i].VendorTable;
        }
    }

    return rsdp;
}

void trim_spaces(char* str, int* len) {
    int start = 0;
    while(start < *len && (str[start] == ' ' || str[start] == '\t' || str[start] == '\r')) {
        start++;
    }
    int end = *len;
    while(end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\r')) {
        end--;
    }
    int new_len = end - start;
    if(start > 0) {
        for(int i = 0; i < new_len; i++) {
            str[i] = str[start + i];
        }
    }
    memset(str + new_len, 0, *len - new_len);
    *len = new_len;
}

void parse_config(char* buffer, int size, void (*callback)(const char* key, const char* value)) {
    char meow_buffer[4096];
    char meow_buffer1[4096];
    memset(meow_buffer, 0, 4096);
    memset(meow_buffer1, 0, 4096);

    int meow_buffer_ptr = 0;
    int meow_buffer1_ptr = 0;
    int is_key = 0;

    for(int i = 0; i < size; i++) {
        if(is_key == 0) {
            if(buffer[i] == '\n') {
                memset(meow_buffer, 0, meow_buffer_ptr);
                meow_buffer_ptr = 0;
            } else if(buffer[i] == ':') {
                is_key = 1;
            } else if(meow_buffer_ptr < 4095) {
                meow_buffer[meow_buffer_ptr++] = buffer[i];
            }
        } else {
            if(buffer[i] == '\n') {
                trim_spaces(meow_buffer, &meow_buffer_ptr);
                trim_spaces(meow_buffer1, &meow_buffer1_ptr);

                if(meow_buffer_ptr > 0) {
                    callback(meow_buffer, meow_buffer1);
                }

                memset(meow_buffer, 0, meow_buffer_ptr);
                memset(meow_buffer1, 0, meow_buffer1_ptr);
                meow_buffer1_ptr = 0;
                meow_buffer_ptr = 0;

                is_key = 0;
            } else if(meow_buffer1_ptr < 4095) {
                meow_buffer1[meow_buffer1_ptr++] = buffer[i];
            }
        }
    }

    if(is_key == 1) {
        trim_spaces(meow_buffer, &meow_buffer_ptr);
        trim_spaces(meow_buffer1, &meow_buffer1_ptr);

        if(meow_buffer_ptr > 0) {
            callback(meow_buffer, meow_buffer1);
        }
    }
}

char kernel_initrd[4096] = {0};
char userspace_initrd[4096] = {0};
char kernel_path[4096] = {0};
char cmdline[4096] = {0};
char should_limit_fb = '1';

void callback(const char* key, const char* value) {
    if(strcmp(key, "kernel_initrd") == 0) {
        memcpy(kernel_initrd, value, strlen(value) + 1);
    } else if(strcmp(key, "userspace_initrd") == 0) {
        memcpy(userspace_initrd, value, strlen(value) + 1);
    } else if(strcmp(key, "kernel") == 0) {
        memcpy(kernel_path, value, strlen(value) + 1);
    } else if(strcmp(key, "cmdline") == 0) {
        memcpy(cmdline, value, strlen(value) + 1);
    } else if(strcmp(key, "limit_framebuffer") == 0) {
        should_limit_fb = value[0];
    } else {
        AsciiPrint("Unknown option %a\r\n", key);
    }
}

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    InitializeLib(ImageHandle, SystemTable);

    uefi_call_wrapper(BS->SetWatchdogTimer, 4, 0, 0, 0, NULL);

    Print(L"orange efi stub\n\r");

    EFI_PHYSICAL_ADDRESS heap_pool = init_pool(1024 * 1024 * 1);
    init_paging_reclaimable_memory();

    if((o_uint64_t)allocate_page() > 0xffffffff) {
        Print(L"im not fan of this solution");
        for(;;);
    }

    o_uint32_t cr3 = ((o_uint64_t)allocate_page()) & 0xffffffff;
    disk_init(ImageHandle);

    try_gpt_init();

    // parse config

    int error = 0;
    o_uint64_t config_size = fs()->get_size("/boot/boot.orange-config", &error);
    
    if(error != fs_successful) {
        Print(L"Failed to get config size: %a (%d)", error_to_str(error), error);
        for(;;);
    }

    char* config_buffer = allocate_temp(config_size);

    error = fs()->read_full("/boot/boot.orange-config", config_buffer);

    if(error != fs_successful) {
        Print(L"Failed to read config: %a (%d)", error_to_str(error), error);
        for(;;);
    }

    parse_config(config_buffer, config_size, callback);

    o_uint64_t kernel_virt = 0;
    o_uint64_t kernel_phys = 0;

    o_uint64_t kernel_size = fs()->get_size(kernel_path, &error);
    
    if(error != fs_successful) {
        Print(L"Failed to get kernel %a size: %a (%d)", kernel_path, error_to_str(error), error);
        for(;;);
    }

    char* kernel_buffer = allocate_temp(kernel_size);

    error = fs()->read_full(kernel_path, kernel_buffer);

    if(error != fs_successful) {
        Print(L"Failed to read kernel %a: %a (%d)", kernel_path, error_to_str(error), error);
        for(;;);
    }

    o_uint64_t kernel_memory_size = 0;
    o_uint64_t elf_entry = load_binary(cr3, kernel_buffer, &kernel_phys, &kernel_virt, &kernel_memory_size);

    //Print(L"Kernel %a: base 0x%lx, phys 0x%lx\r\n", kernel_path, kernel_virt, kernel_phys);

    // protocol filling, must be at end
    
    orange_framebuffer_t* fbs = init_fb(ImageHandle, should_limit_fb == '0' ? 0 : 1);
    orange_bootloader_info_t* boot_info = (orange_bootloader_info_t*)allocate(sizeof(orange_bootloader_info_t));

    boot_info->framebuffers = fbs;
    boot_info->hhdm = paging_hhdm;
    boot_info->paging_level = is_5_level_paging() ? 5 : 4;
    boot_info->rsdp = (o_uint64_t)get_rsdp(SystemTable);
    boot_info->kernel_physical_address = kernel_phys;
    boot_info->kernel_virtual_address = kernel_virt;
    boot_info->kernel_memory_size = kernel_memory_size;
    
    memcpy(boot_info->loader_name, "efi_stub", sizeof("efi_stub"));    

    Print(L"Exiting boot services, bye bye\r\n");
    orange_memory_map_t* memmap = get_memory_map_and_exit_boot_services(ImageHandle, fbs);

    // now its banned to call boot services

    pic_disable();
    gdt_init();

    struct orange_pat_info pat = init_pat();
    boot_info->pat_info = pat;

    boot_info->mem_map = *memmap;

    orange_memory_map_object_t* current = memmap->head;

    while(current != NULL) {

        if(current->type == ORANGE_BOOTLOADER_AND_KERNEL_MEMORY || current->type == ORANGE_PAGING_MEMORY || current->type == ORANGE_USABLE_MEMORY || current->type == ORANGE_FRAMEBUFFER_MEMORY) {
            for(o_uintptr_t i = 0; i < current->size; i += (2 * 1024 * 1024)) {
                map_2mb_page(cr3, ALIGNDOWN(i + current->base, (2 * 1024 * 1024)), ALIGNDOWN(current->base + i, (2 * 1024 * 1024)) + paging_hhdm, PTE_PRESENT | PTE_RW | (current->type == ORANGE_FRAMEBUFFER_MEMORY ? pat.wc_paging_flags_2mb : 0));
            }
        }
 
        current = current->next;
    }

    map_2mb_page(cr3, ALIGNDOWN((o_uint32_t)start_kernel, (2 * 1024 * 1024)), ALIGNDOWN((o_uint32_t)start_kernel, (2 * 1024 * 1024)), PTE_PRESENT | PTE_RW);
    map_2mb_page(cr3, ALIGNDOWN(heap_pool, (2 * 1024 * 1024)), ALIGNDOWN(heap_pool, (2 * 1024 * 1024)), PTE_PRESENT | PTE_RW);
    map_2mb_page(cr3, ALIGNDOWN(heap_pool + (2 * 1024 * 1024), (2 * 1024 * 1024)), ALIGNDOWN(heap_pool + (2 * 1024 * 1024), (2 * 1024 * 1024)), PTE_PRESENT | PTE_RW);

    start_kernel(elf_entry, cr3, (unsigned long long)boot_info);
    for(;;);

    return EFI_SUCCESS;
}
