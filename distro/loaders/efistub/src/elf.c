#include <elf1.h>
#include <memory_map.h>
#include <string.h>
#include <paging.h>

o_uint64_t load_binary(o_uint32_t cr3, void* file, o_uint64_t* out_phys, o_uint64_t* out_virt, o_uint64_t* out_kernel_size) {
    elfheader_t* head = (elfheader_t*)file;
    elfprogramheader_t* current_head = NULL;
    o_uint64_t elf_base = 0xffffffffffffffff;
    o_uint64_t size = 0;

    o_uint64_t highest_addr = 0;

    for(int i = 0;i < head->e_phnum; i++) {
        current_head = (elfprogramheader_t*)((o_uint64_t)file + head->e_phoff + head->e_phentsize*i);
        if (current_head->p_type == PT_LOAD) {
            elf_base = MIN2(elf_base, ALIGNDOWN(current_head->p_vaddr, 4096));
            highest_addr = MAX2(highest_addr, ALIGNUP(current_head->p_vaddr + current_head->p_memsz, 4096));
        }
    }

    for(int i = 0;i < head->e_phnum; i++) {
        o_uint64_t end = 0;
        current_head = (elfprogramheader_t*)((o_uint64_t)file + head->e_phoff + head->e_phentsize*i);

        if (current_head->p_type == PT_LOAD) {
            end = current_head->p_vaddr - elf_base + current_head->p_memsz;
            size = MAX2(size, end);
        }
    }

    size = ALIGNUP(size, (2 * 1024 * 1024));

    *out_kernel_size = size + (2 * 1024 * 1024);
    o_uint64_t raw_phys = (o_uint64_t)allocate_kernel_and_modules_memory(size + (2 * 1024 * 1024));
    o_uint64_t phys = ALIGNUP(raw_phys, (2 * 1024 * 1024));

    for (o_uint64_t i = 0; i < size; i += (2 * 1024 * 1024)) {
        map_2mb_page(cr3, phys + i, elf_base + i, PTE_PRESENT | PTE_RW);
        Print(L"map 0x%lx to 0x%lx elf base is 0x%lx, phys 0x%lx\r\n", phys + i, elf_base + i, phys, elf_base);
    }

    for(int i = 0;i < head->e_phnum; i++) {
        o_uint64_t dest = 0;
        current_head = (elfprogramheader_t*)((o_uint64_t)file + head->e_phoff + head->e_phentsize*i);
        
        if(current_head->p_type == PT_LOAD) {
            dest = ((current_head->p_vaddr - elf_base) + phys);

            memset((void*)dest, 0, current_head->p_memsz);
            memcpy((void*)dest, (void*)((o_uint64_t)file + current_head->p_offset), current_head->p_filesz);
        } 
    }

    *out_phys = phys;
    *out_virt = elf_base;

    return head->e_entry;
}