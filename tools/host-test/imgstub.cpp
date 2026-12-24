// Test-only IMG_Load built on libpng (real build uses SDL2_image).
#include <png.h>
#include <SDL.h>
#include <cstdio>
#include <vector>
extern "C" SDL_Surface* IMG_Load(const char* file) {
    FILE* fp = fopen(file, "rb");
    if (!fp) { SDL_SetError("cannot open %s", file); return NULL; }
    png_structp p = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0);
    png_infop i = png_create_info_struct(p);
    if (setjmp(png_jmpbuf(p))) { fclose(fp); return NULL; }
    png_init_io(p, fp);
    png_read_info(p, i);
    png_uint_32 w, h; int bd, ct;
    png_get_IHDR(p, i, &w, &h, &bd, &ct, 0, 0, 0);
    if (bd == 16) png_set_strip_16(p);
    if (ct == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(p);
    if (ct == PNG_COLOR_TYPE_GRAY && bd < 8) png_set_expand_gray_1_2_4_to_8(p);
    if (png_get_valid(p, i, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(p);
    if (ct == PNG_COLOR_TYPE_GRAY || ct == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(p);
    png_set_filler(p, 0xFF, PNG_FILLER_AFTER);
    png_read_update_info(p, i);
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
    std::vector<png_bytep> rows(h);
    for (png_uint_32 y = 0; y < h; y++) rows[y] = (png_bytep)s->pixels + y * s->pitch;
    png_read_image(p, rows.data());
    png_destroy_read_struct(&p, &i, 0);
    fclose(fp);
    return s;
}
