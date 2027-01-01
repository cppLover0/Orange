#include <fb.h>

void get_mask_info(o_uint32_t mask, int* size, int* shift) {
    if (mask == 0) {
        *size = 0;
        *shift = 0;
        return;
    }
    
    int count = 0;
    int first_bit = -1;
    
    for (int i = 0; i < 32; i++) {
        if ((mask >> i) & 1) {
            if (first_bit == -1) {
                first_bit = i;
            }
            count++;
        }
    }

    *size = count;
    *shift = first_bit;
}

orange_framebuffer_t* init_fb(EFI_HANDLE image, int should_limit_fb) {
    EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    
    size_t handle_count = 0;
    EFI_HANDLE* handle_buffer = NULL;

    EFI_STATUS status = uefi_call_wrapper(
        BS->LocateHandleBuffer, 5,
        ByProtocol, 
        &gop_guid, 
        NULL, 
        &handle_count, 
        &handle_buffer
    );

    if(EFI_ERROR(status)) {
        Print(L"failed to find gop handles: %r\n", status);
        return NULL;
    }

    if(handle_count == 0)
        return NULL;

    Print(L"found framebuffers: %d\n", handle_count);

    orange_framebuffer_t* head = NULL;

    // firmware can duplicate framebuffers
    EFI_PHYSICAL_ADDRESS fbs[32] = {0};
    int unique_fb_count = 0;
    int fb_n = 0;

    for (int i = 0; i < handle_count; i++) {
        EFI_GRAPHICS_OUTPUT_PROTOCOL* gop = NULL;

        status = uefi_call_wrapper(
            BS->OpenProtocol, 6,
            handle_buffer[i],
            &gop_guid,
            (VOID **)&gop,
            image,
            NULL,
            EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL
        );

        if(EFI_ERROR(status) || gop == NULL) {
            continue;
        }

        char is_dup = 0;

        if(gop->Mode != NULL && gop->Mode->Info != NULL) {
            for(UINTN k = 0; k < unique_fb_count; k++) {
                if(fbs[k] == gop->Mode->FrameBufferBase) {
                    is_dup = 1;
                    break;
                }
            }

            if(is_dup == 1)
                continue;

        }

        if(should_limit_fb == 0) {
            UINT32 best_mode = gop->Mode->Mode;
            unsigned long long max_pixels = 0;

            for (UINT32 m = 0; m < gop->Mode->MaxMode; m++) {
                EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* q_info = NULL;
                unsigned long size_of_info = 0;

                status = uefi_call_wrapper(gop->QueryMode, 4, gop, m, &size_of_info, &q_info);
                if(EFI_ERROR(status) || q_info == NULL) {
                    continue;
                }

                if(q_info->PixelFormat == PixelBltOnly) {
                    continue;
                }

                unsigned long pixels = q_info->HorizontalResolution * q_info->VerticalResolution;
                if(pixels > max_pixels) {
                    max_pixels = pixels;
                    best_mode = m;
                }
            }

            if(best_mode != gop->Mode->Mode) {
                status = uefi_call_wrapper(gop->SetMode, 2, gop, best_mode);
                if(EFI_ERROR(status)) {
                    Print(L"failed to set mode %d: %r\n", best_mode, status);
                }
            }
        }

        if(gop->Mode == NULL || gop->Mode->Info == NULL) {
            continue;
        }

        EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* mode = gop->Mode;
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = mode->Info;

        if(info->PixelFormat == PixelBltOnly)
            continue;

        if(unique_fb_count < 32) {
            fbs[unique_fb_count++] = gop->Mode->FrameBufferBase;
        }

        UINTN FbSize = gop->Mode->FrameBufferSize;
        UINT32 Width = gop->Mode->Info->HorizontalResolution;
        UINT32 Height = gop->Mode->Info->VerticalResolution;

        Print(L"[%d] res: %dx%d, pointer: 0x%lx, size: %d\n", 
              i, Width, Height, gop->Mode->FrameBufferBase, FbSize);
            
        orange_framebuffer_t* new_fb = (orange_framebuffer_t*)allocate(sizeof(orange_framebuffer_t));
        new_fb->base = gop->Mode->FrameBufferBase;
        new_fb->size = gop->Mode->FrameBufferSize;
        
        mode = gop->Mode;
        info = mode->Info;

        new_fb->width = info->HorizontalResolution;
        new_fb->height = info->VerticalResolution;
        new_fb->bpp = 32;
        new_fb->pitch = info->PixelsPerScanLine * (new_fb->bpp / 8);
        new_fb->n = fb_n++;

        switch (info->PixelFormat) {
        case PixelRedGreenBlueReserved8BitPerColor:
            new_fb->red_mask_size = 8; 
            new_fb->red_mask_shift = 0;
            new_fb->green_mask_size = 8; 
            new_fb->green_mask_shift = 8;
            new_fb->blue_mask_size = 8; 
            new_fb->blue_mask_shift = 16;
            break;

        case PixelBlueGreenRedReserved8BitPerColor:
            new_fb->blue_mask_size = 8;
            new_fb->blue_mask_shift = 0;
            new_fb->green_mask_size = 8;
            new_fb->green_mask_shift = 8;
            new_fb->red_mask_size = 8;
            new_fb->red_mask_shift = 16;
            break;

        case PixelBitMask:
            get_mask_info(info->PixelInformation.RedMask,   &new_fb->red_mask_size,   &new_fb->red_mask_shift);
            get_mask_info(info->PixelInformation.GreenMask, &new_fb->green_mask_size, &new_fb->green_mask_shift);
            get_mask_info(info->PixelInformation.BlueMask,  &new_fb->blue_mask_size,  &new_fb->blue_mask_shift);
            break;

        case PixelBltOnly:
            is_dup = 1;
        }

        if(is_dup == 1)
            continue;

        new_fb->next = head;
        head = new_fb;
    }

    if(unique_fb_count == 0)
        return NULL;

    return head;
}