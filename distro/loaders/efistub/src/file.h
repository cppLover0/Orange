#pragma once

#define fs_successful 0
#define fs_enoent 1
#define fs_other 2
#define fs_eisdir 3

inline static const char* error_to_str(int error) {
    switch(error) {
    case fs_successful:
        return "success";
    case fs_enoent:
        return "file not found";
    case fs_other:
        return "other error";
    case fs_eisdir:
        return "file is dir";
    }
    return "meow";
}

typedef struct filesystem {
    unsigned long long (*get_size)(char* path, int* error);
    int (*read_full)(char* path, char* buffer);
} filesystem_t;

filesystem_t* fs();
void setup_fs(filesystem_t* new_fs);
