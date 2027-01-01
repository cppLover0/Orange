#include <misc/debug/logging.hpp>
#include <.config.h>

#ifdef FLANTERM
#include <flanterm.h>
#include <flanterm_backends/fb.h>
#endif

#include <memory/misc.hpp>

namespace misc::debug::logging {

#ifdef FLANTERM
    struct flanterm_context* ft_ctx = nullptr;
#endif

    std::uint32_t logging_bg = 0;
    std::uint32_t logging_fg = 0xEEEEEEEE;
    std::uint32_t logging_bright_fg = 0xFFFFFFFF;

    void init(orange_framebuffer_t* fb) {
        if(fb != nullptr) {
#ifdef FLANTERM
            ft_ctx = flanterm_fb_init(nullptr, nullptr, (std::uint32_t*)(fb->base + memory::hhdm_base), fb->width, fb->height, fb->pitch, fb->red_mask_size, fb->red_mask_shift, fb->green_mask_size, fb->green_mask_shift, fb->blue_mask_size, fb->blue_mask_shift, nullptr, nullptr, nullptr, &logging_bg, &logging_fg, nullptr, &logging_bright_fg, nullptr, 0, 0, 0, 1, 1, 0, 0, true);
#endif
        }
    }

    void print(const char* string, std::size_t size) {
        for(std::size_t i = 0; i < size; i++) {
            if(string[i] == '\n')
                write('\r');
            write(string[i]);
        }
    }

    void write(char c) {
        (void)c;
#ifdef FLANTERM
        if(ft_ctx != nullptr) 
            flanterm_write(ft_ctx, &c, 1);
#endif
    }
}