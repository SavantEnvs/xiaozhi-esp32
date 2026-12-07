/* Host stand-in for the slice of LVGL gifdec.c uses (allocator + lv_fs), as in upstream's
 * scripts/tests/test_gif_open.py. The harness backs lv_fs with the fuzz input in memory. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#define LV_USE_DRAW_SW_ASM 0
#define LV_DRAW_SW_ASM_HELIUM 1
#define LV_FS_MODE_RD 0
#define LV_FS_RES_OK 0
#define LV_FS_SEEK_SET SEEK_SET
#define LV_FS_SEEK_CUR SEEK_CUR
typedef int lv_fs_res_t;
typedef struct { FILE* file; } lv_fs_file_t;
void* lv_malloc(size_t);
void* lv_realloc(void*, size_t);
void lv_free(void*);
int lv_fs_open(lv_fs_file_t*, const char*, int);
int lv_fs_close(lv_fs_file_t*);
int lv_fs_read(lv_fs_file_t*, void*, uint32_t, uint32_t*);
int lv_fs_seek(lv_fs_file_t*, uint32_t, int);
int lv_fs_tell(lv_fs_file_t*, uint32_t*);
