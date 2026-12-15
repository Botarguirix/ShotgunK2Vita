/* Input record/replay on the host, following main.c's per-frame order.
 * 1. Record a scripted run (snapshot of save/ + SGIP input file).
 * 2. Replay it in a fresh runtime: every presented frame must match.
 * 3. The fixture's real save/ must be byte-identical before and after the
 *    replay; the replay writes only into SG_REPLAY_DIR/save.
 * Usage: sg_replay_probe <fixture copy of the prepared game>
 * SG_REPLAY_DIR is set by CMake to a directory inside the build tree. */
#include "runtime.h"
#include "perf.h"
#include "input_replay.h"
#include "graphics.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <math.h>

#define FRAMES 2400
static uint64_t fnv(uint64_t h,const void *p,size_t n){const unsigned char *b=p;for(size_t i=0;i<n;i++){h^=b[i];h*=1099511628211ULL;}return h;}
/* Hash of names and contents of every file under dir, in sorted order. */
static int cmp(const void *a,const void *b){return strcmp(*(char*const*)a,*(char*const*)b);}
static uint64_t tree_hash(const char *dir,uint64_t h,int *files){
 DIR *d=opendir(dir);if(!d)return h;char *names[512];int n=0;struct dirent *e;
 while((e=readdir(d))&&n<512)if(strcmp(e->d_name,".")&&strcmp(e->d_name,".."))names[n++]=strdup(e->d_name);
 closedir(d);qsort(names,n,sizeof(names[0]),cmp);
 for(int i=0;i<n;i++){
  char path[1024];snprintf(path,sizeof(path),"%s/%s",dir,names[i]);h=fnv(h,names[i],strlen(names[i]));
  struct stat st;if(!stat(path,&st)&&S_ISDIR(st.st_mode))h=tree_hash(path,h,files);
  else{FILE *f=fopen(path,"rb");if(f){char buf[8192];size_t k;while((k=fread(buf,1,sizeof(buf),f))>0)h=fnv(h,buf,k);fclose(f);(*files)++;}}
  free(names[i]);
 }
 return h;
}
static unsigned script(int frame,unsigned char *rx,unsigned char *ry){
 unsigned b=0;
 if(frame==300||frame==400||frame==650||frame==900||frame==1200||frame==1500||frame==1800||frame==2100)b=SG_CROSS;
 if(frame==1600||frame==1700)b=SG_DOWN;
 *rx=*ry=128;
 if(getenv("SG_FAST_INTRO")&&frame<1500&&frame%25==0)b=SG_CROSS;
 if(frame>=1900){double a=(frame-1900)*6.283185307179586/480;*rx=(unsigned char)(128+(int)(120*cos(a)));*ry=(unsigned char)(128+(int)(120*sin(a)));}
 if(frame>=2000&&frame%120==40)b|=SG_R;
 return b;
}
/* mode 1 records the script; mode 2 replays with idle physical inputs. */
static double sum_update,sum_draw;static unsigned timed_frames;
static int run(const char *root,int mode,uint64_t *frames_hash,unsigned *frames_run){
 srand(1);/* Vita starts each process with the default rand() state. */
 SgReplay r;if(!sg_replay_start(&r,mode,root,stdout))return 0;
 uint32_t *pixels=malloc(320*180*4);int ok=pixels&&sg_boot(root,stdout);uint64_t h=1469598103934665603ULL;unsigned f=0;
 for(;ok&&f<FRAMES;f++){
  unsigned char lx=128,ly=128,rx=128,ry=128;unsigned buttons=mode==1?script((int)f,&rx,&ry):0;
  sg_replay_frame(&r,&buttons,&lx,&ly,&rx,&ry,buttons,stdout);
  /* SG_SKIP_MASK=k leaves every k-th frame out of the hash; with SG_SKIP_DRAW it also skips
   * that frame's _draw, so equal hashes prove draw skipping never changes game state. */
  int mask_k=getenv("SG_SKIP_MASK")?atoi(getenv("SG_SKIP_MASK")):0,masked=mask_k>1&&(int)(f%(unsigned)mask_k)==mask_k-1;
  if(getenv("SG_SKIP_DRAW"))sg_set_skip_draw(masked);
  ok=sg_step(buttons,lx,ly,rx,ry,0,160,90);sg_present(pixels,320,180);
  if(getenv("SG_ENT_REPORT")&&mode==1&&(f==1790||f==2390)){
   sg_host_eval("local G={} for _,e in ipairs(ents) do local ks={} for k,v in pairs(e) do if type(k)=='string' then ks[#ks+1]=k end end table.sort(ks) local sig=table.concat(ks,',') local g=G[sig] if not g then g={n=0,dp=e.dp,upd=e.upd~=nil,dr=e.dr~=nil,sig=sig} G[sig]=g end g.n=g.n+1 end local a={} for _,g in pairs(G) do a[#a+1]=g end table.sort(a,function(x,y) return x.n>y.n end) for i=1,math.min(7,#a) do local g=a[i] print('ENTSTAT n='..g.n..' dp='..tostring(g.dp)..' upd='..tostring(g.upd)..' dr='..tostring(g.dr)..' keys='..g.sig:sub(1,150)) end");
  }
  if(f>=1500){sum_update+=sg_perf.update_us;sum_draw+=sg_perf.draw_us;timed_frames++;}
  if(!masked)h=fnv(h,pixels,320*180*4);
  if(mode==1&&f%400==399&&getenv("SG_DUMP_PPM")){char dn[512];snprintf(dn,sizeof(dn),"%s_%u.ppm",getenv("SG_DUMP_PPM"),f);FILE *o=fopen(dn,"wb");if(o){fprintf(o,"P6\n320 180\n255\n");for(int i=0;i<320*180;i++){unsigned char c[3]={pixels[i],pixels[i]>>8,pixels[i]>>16};fwrite(c,1,3,o);}fclose(o);}}
 }
 if(!ok)fprintf(stderr,"run mode=%d frame=%u error=%s\n",mode,f,sg_error());
 sg_replay_stop(&r,stdout);sg_set_save_redirect(NULL);sg_close();free(pixels);
 *frames_hash=h;*frames_run=f;return ok;
}
int main(int argc,char **argv){
 if(argc<2)return 2;const char *root=argv[1];char save[1024];snprintf(save,sizeof(save),"%s/save",root);
 uint64_t rec=0,rep=0;unsigned nrec=0,nrep=0;
 if(!run(root,1,&rec,&nrec)){puts("REPLAY_RECORD=failed");return 1;}
 int files_before=0,files_after=0;uint64_t before=tree_hash(save,0,&files_before);
 if(!run(root,2,&rep,&nrep)){puts("REPLAY_PLAYBACK=failed");return 1;}
 uint64_t after=tree_hash(save,0,&files_after);
 int replay_files=0;tree_hash(SG_REPLAY_DIR "/save",0,&replay_files);
 printf("frames recorded=%u replayed=%u hash_record=%016llx hash_replay=%016llx\n",nrec,nrep,(unsigned long long)rec,(unsigned long long)rep);
 printf("real_save files=%d->%d hash=%016llx->%016llx replay_save_files=%d\n",files_before,files_after,(unsigned long long)before,(unsigned long long)after,replay_files);
 int same=nrec==FRAMES&&nrep==FRAMES&&rec==rep,untouched=before==after&&files_before==files_after;
printf("lua_time_pc frames=%u update_ms=%.3f draw_ms=%.3f\n",timed_frames,timed_frames?sum_update/timed_frames/1000:0,timed_frames?sum_draw/timed_frames/1000:0);
 printf("REPLAY_DETERMINISTIC=%s\nREPLAY_REAL_SAVE_UNTOUCHED=%s\n",same?"passed":"failed",untouched?"passed":"failed");
 return same&&untouched?0:1;
}
