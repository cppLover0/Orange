#pragma once

#include <disk.h>
#include <gpt.h>

#define ISO9660_TYPE_BOOT_RECORD 0
#define ISO9660_TYPE_PRIMARY 1
#define ISO9660_TYPE_SUPPLEMENTARY 2
#define ISO9660_TYPE_VOLUME_PARTITION 3
#define ISO9660_TYPE_VOLUME_SET_TERMINATOR 255

#define RR_NM_CONTINUE 0x01
#define RR_NM_CURRENT  0x02
#define RR_NM_PARENT   0x04

typedef struct [[gnu::packed]] volume_descriptor {
    unsigned char type;
    char ident[5];
    char version;
    char data[2041];
} volume_descriptor_t;
 
typedef struct [[gnu::packed]] primary_volume_descriptor {
    unsigned char type;
    char ident[5];
    char version;
    char unused;
    char system_ident[32];
    char volume_ident[32];
    char unused5[8];
    unsigned long long volume_space_size;
    char unused1[32];
    int volume_set_size;
    int volume_seq_number;
    unsigned short logical_block_size_le;
    unsigned short logical_block_size_be;
    unsigned long long path_table_size;
    int location_typel_path_table;
    int location_optional_typel_path_table;
    int location_typem_path_table;
    int location_optional_typem_path_table;
    char root_dir_entry[34];
    char volume_set_ident[128];
    char publisher_ident[128];
    char data_preparer_ident[128];
    char application_ident[128];
    char copyright_file_ident[37];
    char abstract_file_ident[37];
    char bibliographic_file_ident[37];
    char volume_creation_date[17];
    char volume_modification_date[17];
    char volume_expiration_date[17];
    char volume_effective_date[17];
    char file_structure_version;
    char unused2;
    char application_used[512];
    char reserved[653];
} primary_volume_descriptor_t;

typedef struct [[gnu::packed]] dir_entry {
    unsigned char len;
    unsigned char attr;
    int start_lba_le;
    int start_lba_be;
    int data_len_le;
    int data_len_be;
    char recording_date[7];
    char flags;
    char file_unit_size;
    char interleave_gap_size;
    int volume_seq_number;
    char file_name_len;
    char file_ident[];
} dir_entry_t; 

static_assert(sizeof(dir_entry_t) == 33, "mf");
static_assert(sizeof(struct primary_volume_descriptor) == 2048, "meow");

void init_iso(unsigned long long byte_start, gpt_partition_entry_t entry);