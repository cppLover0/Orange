
#include <boot/orange.h>
#include <arch/arch.hpp>
#include <cxx/constructors.hpp>
#include <memory/misc.hpp>
#include <misc/debug/logging.hpp>
#include <memory/pmm.hpp>
#include <memory/mmu.hpp>
#include <memory/heap.hpp>
#include <boot/loader.h>
#include <cstdlib>

#include <cstring>
#include <cstdio>

extern "C" void kmain(orange_bootloader_info_t* info) {

    // its banned to call mm functions in global constructors
    cxx::constructors::init();
    memory::hhdm_base = info->hhdm;
    if(arch::setup_paging_level_from_bootloader != nullptr) 
        arch::setup_paging_level_from_bootloader(info->paging_level);
    misc::debug::logging::init(info->framebuffers);
    arch::init(arch::arch_stage::early);
    memory::pmm::init(&info->mem_map);
    memory::heap::init();
#if defined(__x86_64__)
    memory::mmu::mmu_arch::pass_pat_info(&info->pat_info);
#endif
    memory::mmu::pass_kernel_executable_info(info->kernel_physical_address, info->kernel_virtual_address, info->kernel_memory_size);
    memory::mmu::init(&info->mem_map);

    if(memory::heap::extra_init) memory::heap::extra_init();
    memory::pmm::extra_init();

    std::memcpy(boot::loader::loader_name, info->loader_name, sizeof(info->loader_name));

    memory::mmu::mmu_arch::switch_root(memory::mmu::kernel_root);
    
    for(int i = 0; i < 10000; i++) {
        auto p = std::malloc(128);
        log("alloc heap #%d: 0x%p\n", i, p);
        std::free(p, 128);
    }

    log("Running on arch %s, paging level is %d, booted from %.*s\n", arch::name(), arch::paging_level(), sizeof(boot::loader::loader_name), boot::loader::loader_name);
}