#include <iso.h>
#include <disk.h>
#include <memory_map.h>
#include <string.h>
#include <file.h>

int ignore_other_iso_partitions = 0;
int is_32k_checked = 0;

int iso_block_size = 0;

dir_entry_t root_dir = {0};

void copy_iso_name(char* input, unsigned char len, char* out) {
    unsigned char i = 0;
    while(i < len) {
        if(input[i] == ';')
            break;

        out[i] = input[i];
        i++;
    }

    out[i] = '\0';
}

int get_iso_or_rr_name(dir_entry_t* entry, char* out, int max_out) {
    uint32_t su_offset = 33 + entry->file_name_len;
    if((entry->file_name_len % 2) == 0) {
        su_offset++;
    }

    unsigned char* ptr = (unsigned char*)entry + su_offset;
    unsigned char* end = (unsigned char*)entry + entry->len;

    int out_pos = 0;
    int found_rr = 0;

    while(ptr + 4 <= end) {
        unsigned char sig0 = ptr[0];
        unsigned char sig1 = ptr[1];
        unsigned char su_len = ptr[2];

        if(su_len < 4 || ptr + su_len > end) {
            break;
        }

        if(sig0 == 'N' && sig1 == 'M') {
            unsigned char flags = ptr[4];

            int chunk_len = su_len - 5;
            for(int i = 0; i < chunk_len && out_pos < max_out - 1; i++) {
                out[out_pos++] = (char)ptr[5 + i];
            }
            found_rr = 1;

            if(!(flags & RR_NM_CONTINUE)) {
                break;
            }
        }

        if(sig0 == 'S' && sig1 == 'T') {
            break;
        }

        ptr += su_len;
    }

    if(found_rr) {
        out[out_pos] = '\0';
        return 1;
    }

    copy_iso_name(entry->file_ident, entry->file_name_len, out);
    return 0;
}


dir_entry_t* find_file(const char* name, char* content, int content_size) {
    unsigned long read = 0;
    while(read < content_size) {
        dir_entry_t* current = (dir_entry_t*)((o_uintptr_t)content + read);

        if(current->len == 0)
            break;

        char name1[256] = {0};
        int is_rr = get_iso_or_rr_name(current, name1, 256);
        
        if(is_rr == 0 ? strcasecmp(name1, name) == 0 : strcmp(name, name1) == 0) {
            return current;
        }

        read += current->len;
    }
    return NULL;
}

dir_entry_t* lookup(const char* path) {

    char temp_path[256] = {0};
    memcpy(temp_path, path, strlen(path));

    char* next = NULL;
    char* token = strtok(temp_path, '/', &next);

    dir_entry_t* final_file = NULL;

    dir_entry_t current_file = root_dir;
    char* current_content = NULL;
    int current_content_size = 0;

    while(token != NULL) {
        int old_size = current_file.data_len_le;
        current_content = allocate_temp(current_file.data_len_le);
        disk_read(current_content, iso_block_size * current_file.start_lba_le, current_file.data_len_le);

        current_content_size = current_file.data_len_le;

        dir_entry_t* file = find_file(token, current_content, current_content_size);

        if(file == NULL)
            return NULL;

        current_file = *file;

        token = strtok(NULL, '/', &next);

        if(token == NULL) {
            char* new_file = allocate_temp(current_file.len);
            memcpy(new_file, file, current_file.len);
            final_file = (dir_entry_t*)new_file;
        }

        free_temp(current_content, old_size);
    }

    return final_file;
}

int iso_read_full(char* path, char* buffer) {
    dir_entry_t* file = lookup(path);
    if(file == NULL)
        return fs_enoent;

    if(file->flags & 0x02) {
        free_temp(file, file->len);
        return fs_eisdir;
    }

    disk_read(buffer, file->start_lba_le * iso_block_size, file->data_len_le);
    free_temp(file, file->len);
    return fs_successful;
}

unsigned long long iso_get_size(char* path, int* error) {
    dir_entry_t* file = lookup(path);
    if(file == NULL) {
        *error = fs_enoent;
        return 0;
    }

    if(file->flags & 0x02) {
        free_temp(file, file->len);

        *error = fs_eisdir;
        return 0;
    }

    unsigned int file_len = file->data_len_le;

    *error = fs_successful;
    free_temp(file, file->len);
    return file_len;
}

void iso_stage2(unsigned long long byte_start) {
    //AsciiPrint("Found iso file partition at byte %d\r\n", byte_start);
 
    volume_descriptor_t* vd = (volume_descriptor_t*)allocate_temp(sizeof(volume_descriptor_t));
      
    int i = 0;
    while(1) {
        disk_read((void*)vd, byte_start + (i * 2048), sizeof(volume_descriptor_t));
        if(vd->type == ISO9660_TYPE_VOLUME_SET_TERMINATOR)
            break;

        switch(vd->type) {
        case ISO9660_TYPE_PRIMARY: 
            //Print(L"Found primary\r\n");
            primary_volume_descriptor_t* prim = (primary_volume_descriptor_t*)vd;
            root_dir = *((dir_entry_t*)prim->root_dir_entry);
            iso_block_size = prim->logical_block_size_le;

            filesystem_t* fs = (filesystem_t*)allocate_temp(sizeof(filesystem_t));
            fs->read_full = iso_read_full;
            fs->get_size = iso_get_size;

            setup_fs(fs);

            break;
        default:
            break;
        }

        i++;
    }

    free_temp(vd, sizeof(volume_descriptor_t));

}
 
void test_is_valid_iso_and_do_stage_2(unsigned long long byte_start) {
    volume_descriptor_t* start_vd =  (volume_descriptor_t*)allocate_temp(sizeof(volume_descriptor_t));
    disk_read((void*)start_vd, byte_start, sizeof(volume_descriptor_t));

    if(CompareMem(start_vd->ident, "CD001", 5) == 0) {
        // cool
        iso_stage2(byte_start);
        free_temp(start_vd, sizeof(volume_descriptor_t));
        return;
    }

    free_temp(start_vd, sizeof(volume_descriptor_t));
}

void init_iso(unsigned long long byte_start, gpt_partition_entry_t entry) {
    // start searching for volume descriptors
    // CD001
    if(ignore_other_iso_partitions == 1)
        return;

    if(is_32k_checked == 0) {
        test_is_valid_iso_and_do_stage_2(16 * 2048);
        is_32k_checked = 1;
        return;
    }

    test_is_valid_iso_and_do_stage_2(byte_start);
}