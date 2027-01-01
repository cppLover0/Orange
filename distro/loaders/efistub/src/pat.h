#pragma once

#include <asm.h>

#define ORANGE_EFI
#include <orange.h>

#define IA32_PAT_MSR 0x277

// must be setup after exiting boot services

#define PAT_MEM_UC 0x00ULL 
#define PAT_MEM_WC 0x01ULL
#define PAT_MEM_WT 0x04ULL 
#define PAT_MEM_WP 0x05ULL 
#define PAT_MEM_WB 0x06ULL 
#define PAT_MEM_UC_MINUS 0x07ULL 

inline static unsigned long long build_pat(int wb_pos, int wt_pos, int uc_minus_pos, int uc_pos, int wp_pos, int wc_pos) {
    return (0x6ull << wb_pos) | (0x4ull << wt_pos) | (0x7ull << uc_minus_pos) | (0x0ull << uc_pos) | (0x05ull << wp_pos) | ((0x1ull) << wc_pos);
}

inline static struct orange_pat_info init_pat() {
    wrmsr(IA32_PAT_MSR, build_pat(0, 8, 16, 24, 32, 40));

    struct orange_pat_info pat = {0};
    pat.wb_pos = 0;
    pat.wt_pos = 8;
    pat.uc_minus_pos = 16;
    pat.uc_pos = 24;
    pat.wp_pos = 32;
    pat.wc_pos = 40;

    pat.wc_paging_flags = (1 << 3) | (1 << 7);
    pat.wc_paging_flags_2mb = (1 << 3) | (1 << 12);

    pat.nc_paging_flags = (1 << 4);

    return pat;
}