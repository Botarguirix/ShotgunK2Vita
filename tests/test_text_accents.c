#include "runtime.h"
#include "graphics.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
/* Usage: sg_text_accents_probe ROOT OUT.ppm [LUA]. LUA (optional) replaces the built-in sample text. Boots the game, draws accented Spanish text with the game's pixel font and dumps the frame. */
int main(int argc,char **argv){
 if(argc<3)return 2;uint32_t *px=malloc(320*180*4);
 if(!sg_boot(argv[1],stdout))return 1;
 for(int f=0;f<200;f++){if(!sg_step(0,128,128,128,128,0,160,90)){fprintf(stderr,"fail f=%d %s\n",f,sg_error());return 1;}}
 if(argc>3){if(!sg_host_eval(argv[3]))return 1;}
 else if(!sg_host_eval("cls(1) font('pico') local y=4 for _,s in ipairs({'ÁÉÍÓÚÜÑ ÀÈÌÒÙ ÂÊÎÔÛ ÄËÏÖ','¿QUÉ PASÓ? ¡ATENCIÓN!','PERSECUCIÓN CAÑÓN NIÑA','PINGÜINO ÁRBOL ÍNDICE'}) do print(s,6,y,7) y=y+8 end"))return 1;
 sg_present(px,320,180);
 FILE *o=fopen(argv[2],"wb");fprintf(o,"P6\n320 180\n255\n");for(int i=0;i<320*180;i++){unsigned c=px[i];fputc((c>>16)&255,o);fputc((c>>8)&255,o);fputc(c&255,o);}fclose(o);
 sg_close();free(px);return 0;
}
