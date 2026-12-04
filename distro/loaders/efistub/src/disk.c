
#include <disk.h>
#include <efi.h>
#include <efilib.h>
#include <string.h>

#include <memory_map.h>

EFI_BLOCK_IO* block_io = NULL;
int root_disk_id = 0;
int block_size = 0;

int is_parent_device_path(EFI_DEVICE_PATH* parent_dp, EFI_DEVICE_PATH* child_dp) {
    if (!parent_dp || !child_dp) 
        return 0;

    unsigned long parent_size = DevicePathSize(parent_dp) - sizeof(EFI_DEVICE_PATH);
    unsigned long child_size = DevicePathSize(child_dp) - sizeof(EFI_DEVICE_PATH);

    if (parent_size == 0 || parent_size >= child_size) {
        return 0;
    }

    return (CompareMem(parent_dp, child_dp, parent_size) == 0 ? 1 : 0);
}

void disk_init(EFI_HANDLE ImageHandle) {
    EFI_LOADED_IMAGE* loaded_image = NULL;
    EFI_STATUS status = uefi_call_wrapper(BS->HandleProtocol, 3, ImageHandle, &gEfiLoadedImageProtocolGuid, (void**)&loaded_image);
    if (EFI_ERROR(status)) {
        for(;;);
    }

    EFI_DEVICE_PATH* device_path = DevicePathFromHandle(loaded_image->DeviceHandle);

    EFI_HANDLE* hs = NULL;
    UINTN handle_count = 0;
    status = uefi_call_wrapper(BS->LocateHandleBuffer, 5, ByProtocol, &gEfiBlockIoProtocolGuid, NULL, &handle_count, &hs);
    if (EFI_ERROR(status)) 
        for(;;);

    for (UINTN i = 0; i < handle_count; i++) {
        EFI_BLOCK_IO* bio = NULL;
        status = uefi_call_wrapper(BS->HandleProtocol, 3, hs[i], &gEfiBlockIoProtocolGuid, (void**)&bio);
        if (EFI_ERROR(status)) 
            continue;

        if(!bio->Media->MediaPresent)
            continue;;

        if (!bio->Media->LogicalPartition) {
            EFI_DEVICE_PATH* disk_device_path = DevicePathFromHandle(hs[i]);
            if (is_parent_device_path(disk_device_path, device_path)) {
                block_io = bio;
                break;
            }
        }
    }

    if(block_io == NULL) {
        uefi_call_wrapper(BS->HandleProtocol, 3, loaded_image->DeviceHandle, &gEfiBlockIoProtocolGuid, (void**)&block_io);
    }

    if(block_io == NULL) {
        Print(L"mewo meow :(\n");
        for(;;);
    }

    root_disk_id = block_io->Media->MediaId;
    block_size = block_io->Media->BlockSize;
}


int disk_lba_size() {
    return block_size;
}

void disk_read(void* buffer, o_uint64_t byte_start, unsigned long size) {
    o_uint64_t total_read_size = (ALIGNUP((byte_start + size), block_size)) - ((byte_start / block_size) * block_size);

    void* temp_buffer = allocate_temp(total_read_size); 

    EFI_STATUS status = uefi_call_wrapper(block_io->ReadBlocks, 5, block_io, root_disk_id, (byte_start / block_size), total_read_size, temp_buffer);

    if (EFI_ERROR(status)) {
        Print(L"failed to read %r", status);
        return;
    }

    o_uint64_t offset_in_block = byte_start % block_size;
    memcpy(buffer, (char*)temp_buffer + offset_in_block, size);

    free_temp(temp_buffer, total_read_size);
}
