
#include <boot/orange.h>

extern "C" void kmain(orange_bootloader_info_t* info) {
    auto current_fb = info->framebuffers;
    while(current_fb != nullptr) {

        unsigned long stride = current_fb->pitch / 4;

        for (unsigned long y = 0; y < current_fb->height; y++) {
            for (unsigned long x = 0; x < current_fb->width; x++) {
                unsigned char r = (x * 255) / current_fb->width;
                unsigned char g = (y * 255) / current_fb->height;
                unsigned char b = 128;

                ((unsigned int*)(current_fb->base + info->hhdm))[y * stride + x] = (r << 16) | (g << 8) | b;
            }
        }

        current_fb = current_fb->next;
    }
}