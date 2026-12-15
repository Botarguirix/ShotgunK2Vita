#include "graphics.h"
#include "render_pool.h"
#include "lauxlib.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
 if(argc<2)return 2;lua_State *L=luaL_newstate();sg_graphics_init(L,argv[1]);
 assert(!luaL_dostring(L,"cls(3);rectfill(20,30,140,110,7);newsrf(640,360,'hdtext');target('hdtext');cls(255);rectfill(60,80,90,100,11);target()"));
 int width=960,height=544;size_t size=(size_t)width*height*4;
 uint32_t *serial=malloc(size),*parallel=malloc(size+64),*source=malloc(320*180*4);assert(serial&&parallel&&source);
 memset(parallel,0xa5,size+64);sg_present(serial,width,height);sg_present(source,320,180);
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
  int sx=x/3,sy=(y-2)/3;uint32_t expected=y>=2&&y<542?source[sy*320+sx]:0xff000000u;
  assert(serial[y*width+x]==expected);
 }
 for(int workers=1;workers<=3;workers++){
  assert(sg_render_pool_start(workers,NULL)==workers);sg_render_pool_present(parallel,width,height);sg_render_pool_stop();
  assert(!memcmp(serial,parallel,size));for(int i=0;i<64;i++)assert(((unsigned char *)parallel)[size+i]==0xa5);
 }
 /* Indexed GPU path: only with the overlay kept out of the scene; the palette
  * expansion must equal the CPU conversion pixel for pixel. */
 {uint32_t pal[256];assert(!sg_present_indexed(pal,320,180));
  sg_graphics_set_overlay_separate(1);
  const unsigned char *idx=sg_present_indexed(pal,320,180);assert(idx);assert(!sg_present_indexed(pal,160,90));
  sg_present(source,320,180);
  for(int i=0;i<320*180;i++)assert(source[i]==pal[idx[i]]);
  assert(!luaL_dostring(L,"pal(7,11);cls(2);rectfill(10,10,90,90,7);pal()"));
  sg_present(source,320,180);idx=sg_present_indexed(pal,320,180);assert(idx);
  for(int i=0;i<320*180;i++)assert(source[i]==pal[idx[i]]);
  /* The indexed overlay must expand to exactly the RGBA overlay. */
  {static uint32_t rgba[640*360];static unsigned char p8[640*360];uint32_t opal[256];int w1=0,h1=0,w2=0,h2=0;
   assert(sg_overlay_export(rgba,640,360,&w1,&h1));assert(sg_overlay_export_p8(p8,640,640,360,&w2,&h2,opal));
   assert(w1==w2&&h1==h2&&w1==640&&h1==360);
   for(int i=0;i<640*360;i++){if(rgba[i]!=opal[p8[i]]){fprintf(stderr,"i=%d rgba=%08x idx=%d pal=%08x\n",i,rgba[i],p8[i],opal[p8[i]]);abort();}}
   assert(!luaL_dostring(L,"target('hdtext');rectfill(100,100,140,130,12);target()"));
   assert(sg_overlay_export(rgba,640,360,&w1,&h1));assert(sg_overlay_export_p8(p8,640,640,360,&w2,&h2,opal));
   for(int i=0;i<640*360;i++){if(rgba[i]!=opal[p8[i]]){fprintf(stderr,"i=%d rgba=%08x idx=%d pal=%08x\n",i,rgba[i],p8[i],opal[p8[i]]);abort();}}}
  sg_graphics_set_overlay_separate(0);}
 assert(!luaL_dostring(L,"camera(4,5);cls(0);spritesheet('hdtext');sprgrid(16);aspr(0,40,40,0,.5,.5);circ(40,40,4,7)"));
 sg_present(serial,width,height);
 free(serial);free(parallel);free(source);sg_graphics_close();lua_close(L);puts("PRESENT_SERIAL_PARALLEL_INDEXED_AND_SCALE_PASSED");return 0;
}
