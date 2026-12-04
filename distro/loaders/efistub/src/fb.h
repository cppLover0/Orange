#pragma once

#define ORANGE_EFI
#include <orange.h>

#include <efi.h>
#include <efilib.h>
#include <memory_map.h>

orange_framebuffer_t* init_fb(EFI_HANDLE image, int should_limit_fb);