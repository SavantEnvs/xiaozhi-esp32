/* Fuzz the GIF decoder (main/display/lvgl_display/gif/gifdec.c) that renders downloaded
 * emoji/animation GIFs: header, color tables, extensions, LZW, frame compositing.
 * The file API (gd_open_gif_file) is used because gd_open_gif_data() takes no length;
 * lv_fs is backed by fmemopen() over the input, so reads are bounded by the input size.
 * At most 64 frames are decoded and rendered per input (looping GIFs rewind forever). */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "gifdec.h"

static const uint8_t* g_data;
static size_t g_size;

void* lv_malloc(size_t size) { return malloc(size); }
void* lv_realloc(void* p, size_t size) { return realloc(p, size); }
void lv_free(void* p) { free(p); }
int lv_fs_open(lv_fs_file_t* fd, const char* name, int mode) {
    (void)name; (void)mode;
    fd->file = fmemopen((void*)g_data, g_size, "rb");
    return fd->file ? 0 : -1;
}
int lv_fs_close(lv_fs_file_t* fd) { return fclose(fd->file); }
int lv_fs_read(lv_fs_file_t* fd, void* dst, uint32_t n, uint32_t* read) {
    size_t got = fread(dst, 1, n, fd->file);
    if (read) *read = (uint32_t)got;
    return got == n ? 0 : -1;
}
int lv_fs_seek(lv_fs_file_t* fd, uint32_t pos, int mode) { return fseek(fd->file, pos, mode); }
int lv_fs_tell(lv_fs_file_t* fd, uint32_t* pos) { *pos = (uint32_t)ftell(fd->file); return 0; }

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size == 0) return -1; /* fmemopen() rejects a zero-size buffer */
    g_data = data;
    g_size = size;
    gd_GIF* gif = gd_open_gif_file("input.gif");
    if (!gif) return 0;
    uint8_t* frame = malloc((size_t)gif->width * gif->height * 4);
    if (frame) {
        for (int i = 0; i < 64 && gd_get_frame(gif) == 1; ++i) gd_render_frame(gif, frame);
        free(frame);
    }
    gd_close_gif(gif);
    return 0;
}
