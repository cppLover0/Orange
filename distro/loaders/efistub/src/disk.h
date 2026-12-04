#pragma once

#define ORANGE_EFI
#include <orange.h>

#include <efi.h>
#include <efilib.h>

void disk_init(EFI_HANDLE ImageHandle);

int  disk_lba_size();
void disk_read(void* buffer, o_uint64_t byte_start, unsigned long size);