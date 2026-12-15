#pragma once
unsigned sg_graphics_memory_kb(void);
#include "lua.h"
#include <stdint.h>
void sg_graphics_init(lua_State *L,const char *root);
void sg_graphics_close(void);
void sg_present(uint32_t *pixels,int width,int height);
/* Indexed scene for a GPU palette texture: when the scene is the logical-size
 * screen surface (no hdtext merge, no CPU-drawn notice) returns its 8-bit
 * pixels and the 256-entry RGBA palette sg_present_rows would apply; NULL
 * means "use sg_present_rows". Valid until Lua next draws. */
const unsigned char *sg_present_indexed(uint32_t palette[256],int width,int height);
/* Logical coordinates stay unchanged; sample the screen on a 1x or 2x grid. */
void sg_graphics_set_output_divisor(int divisor);
uint32_t sg_present_background(void);
/* Surfaces and palette must remain immutable until all row jobs finish. */
void sg_present_rows(uint32_t *pixels,int width,int height,int first,int last);
/* Leave the hdtext overlay out of the scene; the GPU presenter draws the
 * sg_overlay_export() pixels (RGBA, key transparent) on top at full size. */
void sg_graphics_set_overlay_separate(int on);
int sg_overlay_export(uint32_t *pixels,int max_w,int max_h,int *w,int *h);
/* Same overlay as 8-bit indices for a GPU palette texture (index 255 is
 * transparent in palette[]): a quarter of the bytes, no colour conversion. */
/* Diagnostics: rows copied / calls / calls that found the layer untouched. */
void sg_overlay_stats(unsigned *rows,unsigned *calls,unsigned *clean);
int sg_overlay_export_p8(unsigned char *dst,int stride,int max_w,int max_h,int *w,int *h,uint32_t palette[256]);

/* Install after game bootstrap; preserves pause palette suppression. */
void sg_graphics_fast_api(lua_State *L);
