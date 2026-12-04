#include <file.h>
#include <memory_map.h>

filesystem_t* current_fs = NULL;

filesystem_t* fs() {    
    return current_fs;
}

void setup_fs(filesystem_t* new_fs) {
    current_fs = new_fs;
}
