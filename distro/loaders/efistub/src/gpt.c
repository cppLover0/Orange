#include <gpt.h>
#include <disk.h>

#include <efi.h>
#include <efilib.h>

#include <iso.h>

#define ORANGE_EFI
#include <orange.h>

#include <memory_map.h>

int gpt_lba_size = 0;

inline static int is_zero_guid(char* guid) {
    for (int i = 0; i < 16; i++) {
        if (guid[i] != 0) return 0;
    }
    return 1;
}

inline static void print_guid(const uint8_t* g) {
    AsciiPrint("%g", (const EFI_GUID*)g);
}

void try_gpt_init() {
    gpt_t* gpt_header = (gpt_t*)allocate_temp(4096);
    
    // iso files can have 512 block size in gpt but lba 1 can be in 2048

    disk_read((void*)gpt_header, disk_lba_size(), 4096);

    if(CompareMem(gpt_header->signature, GPT_SIGNATURE, 8) == 0) {
        gpt_lba_size = disk_lba_size();
    } else {
        disk_read((void*)gpt_header, 512, 4096);
        if(CompareMem(gpt_header->signature, GPT_SIGNATURE, 8) == 0) {
            gpt_lba_size = 512;
        }
    }

    //AsciiPrint("gpt signature: %a, gpt_lba_size %d\r\n", gpt_header->signature, gpt_lba_size);

    void* buffer = allocate_temp(gpt_header->size_partition_entry_per_each * gpt_header->partition_entry_number);

    disk_read(buffer, gpt_lba_size * 2, ALIGNUP(gpt_header->size_partition_entry_per_each * gpt_header->partition_entry_number, 4096));
    for(int i = 0; i < gpt_header->partition_entry_number; i++) {
        gpt_partition_entry_t* entry = (gpt_partition_entry_t*)(buffer + (i * gpt_header->size_partition_entry_per_each));

        if(is_zero_guid(entry->guid))
            continue;

        //AsciiPrint("partition %d\r\n", i + 1);
        //AsciiPrint("guid ");
        //print_guid(entry->guid);
        //AsciiPrint("\r\nunique guid ");
        //print_guid(entry->unique_guid);
        //AsciiPrint("\r\nlba_start: %d, attr: %p, name: %s\r\n", entry->start_lba, entry->attributes, entry->partition_name);
        
        init_iso(entry->start_lba * gpt_lba_size, *entry);
    }
}