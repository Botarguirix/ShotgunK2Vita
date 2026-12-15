#include "gpu_presenter.h"
#include "runtime.h"
#include "perf.h"
#include <vita2d.h>
#include <string.h>
static vita2d_texture *scene,*scene8,*error_image,*overlay;
static int initialized;
static SgOverlayFill overlay_fill;
#define OVERLAY_W 640
#define OVERLAY_H 360
void sg_gpu_set_overlay(SgOverlayFill fill){overlay_fill=fill;}
static SgOverlayFill8 overlay_fill8;static vita2d_texture *overlay8;
void sg_gpu_set_overlay_p8(SgOverlayFill8 fill){overlay_fill8=fill;}
static int scene_width=320,scene_height=180;
int sg_gpu_init(FILE *log,int divisor){
 int rc=vita2d_init_advanced(256*1024);
 if(rc<=0||!vita2d_get_context()){if(log)fprintf(log,"gpu_init_failed=%d fallback=cpu\n",rc);return 0;}
 initialized=1;
 /* main.c paces frames with its own timer.  Waiting
  * in vita2d_swap_buffers as well serializes the CPU twice and was visible as
  * a second ~16 ms present stall on Vita. */
 vita2d_set_vblank_wait(0);
 /* Uncached mapped textures avoid the cache coherency failure seen with DMA. */
 vita2d_texture_set_alloc_memblock_type(SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE);
 scene_width=divisor==2?160:320;scene_height=divisor==2?90:180;
 scene=vita2d_create_empty_texture(scene_width,scene_height);
 if(!scene){if(log)fprintf(log,"gpu_texture_alloc_failed fallback=cpu\n");sg_gpu_close();return 0;}
 vita2d_texture_set_filters(scene,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
 if(log)fprintf(log,"renderer=gpu scene=%dx%d logical=320x180 scale=%d y=2 upload_bytes=%d texture_memory=uncached display_buffers=3 queue_drained_each_frame=1\n",scene_width,scene_height,960/scene_width,scene_width*scene_height*4);
 return 1;
}
int sg_gpu_present(const uint32_t *pixels,int width,int height,unsigned buttons,int controls,uint32_t background,SgGpuStats *stats){
 memset(stats,0,sizeof(*stats));vita2d_texture *t=scene;
 if(width==960&&height==544){
  if(!error_image){error_image=vita2d_create_empty_texture(width,height);if(!error_image)return 0;}
  t=error_image;
 }else if(width!=scene_width||height!=scene_height)return 0;
 /* Only the GPU read of the previous quad has to finish before the CPU
  * rewrites this texture; the flip itself may still be queued. */
 uint64_t start=sg_now_us();vita2d_wait_rendering_done();stats->wait_us=sg_now_us()-start;
 start=sg_now_us();int stride=vita2d_texture_get_stride(t);
 unsigned char *dst=vita2d_texture_get_datap(t);
 for(int y=0;y<height;y++)memcpy(dst+y*stride,pixels+y*width,width*4);
 /* The HD text overlay goes straight into its own texture (rows contiguous:
  * 640 is already the texture's aligned width) and is scaled 1.5x with
  * linear filtering, so text keeps all its pixels. */
 int ow=0,oh=0,has_overlay=0;
 if(t==scene&&overlay_fill){
  if(!overlay){overlay=vita2d_create_empty_texture(OVERLAY_W,OVERLAY_H);if(overlay)vita2d_texture_set_filters(overlay,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);}
  if(overlay&&vita2d_texture_get_stride(overlay)==OVERLAY_W*4)has_overlay=overlay_fill(vita2d_texture_get_datap(overlay),OVERLAY_W,OVERLAY_H,&ow,&oh)&&ow>0&&oh>0;
 }
 stats->upload_us=sg_now_us()-start;start=sg_now_us();
 vita2d_start_drawing();vita2d_set_clear_color(background);vita2d_clear_screen();
 vita2d_draw_texture_scale(t,0,t==scene?2:0,t==scene?960.0f/width:1,t==scene?540.0f/height:1);
 if(has_overlay)vita2d_draw_texture_part_scale(overlay,0,2,0,0,ow,oh,960.0f/ow,540.0f/oh);
 (void)controls;(void)buttons;
 vita2d_end_drawing();vita2d_swap_buffers();stats->submit_us=sg_now_us()-start;
 return 1;
}
/* Draws the scene texture and the optional HD overlay, then queues the flip. */
static void draw_scene(vita2d_texture *t,vita2d_texture *ovt,int width,int ow,int oh,int has_overlay,uint32_t background,SgGpuStats *stats,uint64_t start){
 vita2d_start_drawing();vita2d_set_clear_color(background);vita2d_clear_screen();
 vita2d_draw_texture_scale(t,0,2,960.0f/width,540.0f/scene_height);
 if(has_overlay)vita2d_draw_texture_part_scale(ovt,0,2,0,0,ow,oh,960.0f/ow,540.0f/oh);
 vita2d_end_drawing();vita2d_swap_buffers();stats->submit_us=sg_now_us()-start;
}
int sg_gpu_present_indexed(const unsigned char *index,const uint32_t *palette,int width,int height,uint32_t background,SgGpuStats *stats){
 memset(stats,0,sizeof(*stats));
 if(width!=scene_width||height!=scene_height)return 0;
 if(!scene8){
  scene8=vita2d_create_empty_texture_format(width,height,SCE_GXM_TEXTURE_FORMAT_P8_ABGR);
  if(!scene8||!vita2d_texture_get_palette(scene8)||vita2d_texture_get_stride(scene8)!=width){if(scene8)vita2d_free_texture(scene8);scene8=NULL;return 0;}
  vita2d_texture_set_filters(scene8,SCE_GXM_TEXTURE_FILTER_POINT,SCE_GXM_TEXTURE_FILTER_POINT);
 }
 uint64_t start=sg_now_us();vita2d_wait_rendering_done();stats->wait_us=sg_now_us()-start;
 start=sg_now_us();
 memcpy(vita2d_texture_get_datap(scene8),index,(size_t)width*height);
 memcpy(vita2d_texture_get_palette(scene8),palette,256*sizeof(uint32_t));
 uint64_t after_scene=sg_now_us();stats->scene_us=after_scene-start;
 int ow=0,oh=0,has_overlay=0;
 vita2d_texture *ot=overlay;
 if(overlay_fill8){
  if(!overlay8){
   overlay8=vita2d_create_empty_texture_format(OVERLAY_W,OVERLAY_H,SCE_GXM_TEXTURE_FORMAT_P8_ABGR);
   if(overlay8&&(!vita2d_texture_get_palette(overlay8)||vita2d_texture_get_stride(overlay8)!=OVERLAY_W)){vita2d_free_texture(overlay8);overlay8=NULL;overlay_fill8=NULL;}
   else if(overlay8)vita2d_texture_set_filters(overlay8,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
  }
  if(overlay8){
   uint32_t opal[256];
   has_overlay=overlay_fill8(vita2d_texture_get_datap(overlay8),OVERLAY_W,OVERLAY_W,OVERLAY_H,&ow,&oh,opal)&&ow>0&&oh>0;
   if(has_overlay){memcpy(vita2d_texture_get_palette(overlay8),opal,sizeof(opal));ot=overlay8;}
  }
 }else if(overlay_fill){
  if(!overlay){overlay=vita2d_create_empty_texture(OVERLAY_W,OVERLAY_H);if(overlay)vita2d_texture_set_filters(overlay,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);}
  if(overlay&&vita2d_texture_get_stride(overlay)==OVERLAY_W*4)has_overlay=overlay_fill(vita2d_texture_get_datap(overlay),OVERLAY_W,OVERLAY_H,&ow,&oh)&&ow>0&&oh>0;
  ot=overlay;
 }
 stats->overlay_us=sg_now_us()-after_scene;stats->upload_us=sg_now_us()-start;start=sg_now_us();
 draw_scene(scene8,ot,width,ow,oh,has_overlay,background,stats,start);
 return 1;
}
void sg_gpu_close(void){
 if(!initialized)return;
 vita2d_wait_rendering_done();sceGxmDisplayQueueFinish();
 if(scene)vita2d_free_texture(scene);
 if(scene8)vita2d_free_texture(scene8);
 if(error_image)vita2d_free_texture(error_image);
 if(overlay)vita2d_free_texture(overlay);
 if(overlay8)vita2d_free_texture(overlay8);
 overlay8=NULL;
 scene=scene8=error_image=overlay=NULL;vita2d_fini();initialized=0;
}
