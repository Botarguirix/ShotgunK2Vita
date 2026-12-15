#include "runtime.h"
#include "graphics.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
/* Usage: sg_move_hints_probe ROOT. Plays to a floor (fast intro), then holds LEFT/UP and prints state. */
/* SG_KEYS="frame:BTN,..." (BTN: X O U D L R) replaces the blind menu script. */
static unsigned script(int f,unsigned char *lx,unsigned char *ly){
 unsigned b=0;*lx=*ly=128;
 const char *k=getenv("SG_KEYS");
 if(k){const char *p=k;while(*p){int fr=atoi(p);const char *c=strchr(p,':');if(!c)break;c++;
   if(fr==f){b|=*c=='X'?SG_CROSS:*c=='O'?SG_CIRCLE:*c=='U'?SG_UP:*c=='D'?SG_DOWN:*c=='L'?SG_LEFT:*c=='R'?SG_RIGHT:0;}
   p=strchr(c,',');if(!p)break;p++;}}
 else{
 if(f<1500&&f%25==0)b=SG_CROSS;
 if(f==1600||f==1700)b=SG_DOWN;
 if(f==1800||f==2100)b=SG_CROSS;}
 int sf=getenv("SG_STICK_FROM")?atoi(getenv("SG_STICK_FROM")):2300;
 if(f>=sf&&f<sf+200){ if(getenv("SG_DPAD")){b|=((f/40)%2==0)?SG_LEFT:SG_RIGHT;}else if((f/40)%2==0)*lx=0; else *lx=255; }
 return b;
}
int main(int argc,char **argv){
 if(argc<2)return 2;const char *root=argv[1];uint32_t *px=malloc(320*180*4);
 if(!sg_boot(root,stdout))return 1;
 int sfrom=getenv("SG_STICK_FROM")?atoi(getenv("SG_STICK_FROM")):2300;
 for(int f=0;f<sfrom+220;f++){
  unsigned char lx,ly;unsigned b=script(f,&lx,&ly);
  if(!sg_step(b,lx,ly,128,128,0,160,90)){fprintf(stderr,"fail f=%d %s\n",f,sg_error());return 1;}
  sg_present(px,320,180);
  if(getenv("SG_CMP")&&f%100==0&&f>=3000){sg_graphics_set_overlay_separate(1);uint32_t pal[256];const unsigned char *ix=sg_present_indexed(pal,320,180);
   if(!ix)printf("INDEXED f=%d null\n",f);else{int bad=0;for(int i=0;i<320*180;i++)if(pal[ix[i]]!=px[i])bad++;printf("INDEXED f=%d mismatches=%d\n",f,bad);if(f==3900){FILE *o=fopen("../ix.ppm","wb");fprintf(o,"P6\n320 180\n255\n");for(int i=0;i<320*180;i++){uint32_t c=pal[ix[i]];unsigned char q[3]={c,c>>8,c>>16};fwrite(q,1,3,o);}fclose(o);}}sg_graphics_set_overlay_separate(0);}
  if(getenv("SG_DUMP")&&(getenv("SG_DUMPF")?f%atoi(getenv("SG_DUMPF"))==0:(f==600||f==1200||f==1700||f==2290))){char dn[256];snprintf(dn,sizeof(dn),"%s_%d.ppm",getenv("SG_DUMP"),f);FILE *o=fopen(dn,"wb");if(o){fprintf(o,"P6\n320 180\n255\n");for(int i=0;i<320*180;i++){unsigned char c[3]={px[i],px[i]>>8,px[i]>>16};fwrite(c,1,3,o);}fclose(o);}}
  if(getenv("SG_STATE")&&f>=atoi(getenv("SG_STATE"))&&f%50==0&&f<atoi(getenv("SG_STATE"))+400)
   sg_host_eval("local hl,r={}, {} for _,q in ipairs(squares) do if q.highlight then hl[#hl+1]=q.px..','..q.py end end local ok,mv=pcall(get_range,hero) if ok then for _,q in ipairs(mv) do r[#r+1]=q.px..','..q.py end end print('STATE t='..tostring(t)..' turn='..tostring(turn)..' hero='..tostring(hero and hero.sq and hero.sq.px)..','..tostring(hero and hero.sq and hero.sq.py)..' highlight=['..table.concat(hl,' ')..'] range=['..table.concat(r,' ')..'] ctrl='..tostring(ctrl_mode)..' playing='..tostring(playing))");
  if(getenv("SG_DIAG")&&f==atoi(getenv("SG_DIAG")))
   sg_host_eval("local o={} for _,q in ipairs(squares) do if q.highlight then o[#o+1]=q.px..','..q.py..' cl='..tostring(q.cl)..' imp='..tostring(q.imprint~=nil)..' show='..tostring(q.show) end end print('DIAG '..table.concat(o,' | ')) local p=palette() local c={} for i=1,8 do c[#c+1]=string.format('%d=%x',i-1,p[i] or -1) end print('PAL '..table.concat(c,' ')..' n='..#p) print('SQCOL '..tostring(SQ_CL)..' '..tostring(MOUSE)..' '..tostring(ctrl_mode)..' playing='..tostring(playing))");
  if(f==sfrom-10||(f>=sfrom&&f%20==0&&f<sfrom+200))
   sg_host_eval("local n,ov=0,0 for _,e in ipairs(ents) do if e.issq then n=n+1 end end print(string.format('HINT t=%d ctrl=%s mx=%s my=%s MOUSE=%s hero=%s,%s rov_sq=%s issq=%d moving=%s playing=%s',t or -1,tostring(ctrl_mode),tostring(mx),tostring(my),tostring(MOUSE),tostring(hero and hero.x),tostring(hero and hero.y),tostring(rov_sq and rov_sq.x),n,tostring(move_cur and move_cur.x),tostring(playing)))");
 }
 sg_close();free(px);return 0;
}
