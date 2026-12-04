#pragma once

#define GPT_SIGNATURE "EFI PART"

typedef struct [[gnu::packed]] gpt {
    char signature[8];
    int revision;
    int header_size;
    int checksum;
    int reserved;
    unsigned long long this_lba;
    unsigned long long alternate_gpt;
    unsigned long long first_block;
    unsigned long long last_block;
    char guid[16];
    unsigned long long guid_partition_entry_lba;
    int partition_entry_number;
    int size_partition_entry_per_each;
    int crc32;    
} gpt_t;

typedef struct [[gnu::packed]] gpt_entry {
    char guid[16];
    char unique_guid[16];
    unsigned long long start_lba;
    unsigned long long end_lba;
    unsigned long long attributes;
    char partition_name[72];
} gpt_partition_entry_t;

void try_gpt_init();