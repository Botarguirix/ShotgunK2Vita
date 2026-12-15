#include "audio.h"
#include "diagnostics.h"
#include "lauxlib.h"
#include "perf.h"
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include <math.h>
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"
/* Steam data.sgr ships Ogg Vorbis music; played directly, no conversion. */
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"
#ifdef SG_VITA
#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#include <malloc.h>
#endif

#define RATE 44100
#define ASSETS 256
#define CHANNELS 12
#define QUEUE 128
typedef struct {char key[96],path[1536];int16_t *pcm;uint32_t frames,rate;int channels,music;float volume;} Asset;
typedef struct {int asset,channel,type,loop;float volume,pan,pitch,fade;} Command;
typedef struct {int asset;uint64_t position;uint32_t step;float volume,pan;} Voice;
int sg_audio_debug_nomusic;
enum {PLAY_FX,PLAY_MUSIC,NEXT_MUSIC,FX_GAIN,MUSIC_GAIN,DELETE_FX,CHANNEL_VOLUME,CHANNEL_PAN};
static Asset assets[ASSETS];static int asset_count;
static Command queue[QUEUE];static _Atomic unsigned head,tail,dropped;
static Voice voices[CHANNELS];static float sfx_gain=1,music_gain=1,query_sfx=1,query_music=1;
/* Music: a decoder stage opens and decodes tracks into a ring of stereo frames,
 * the mixer only consumes it. Opening or reading a file never blocks the audio
 * thread (on Vita that caused 170-230 ms stalls). Host probes run the decoder
 * stage inline from sg_audio_mix. */
#define RING 65536u            /* frames, ~1.36 s at 48 kHz */
#define CHUNK 1024u
#define SEGMENTS 8u
#define FILE_BUFFER 65536
typedef struct {
 int open,ogg,channels,rate,id,loop;drmp3 mp3;stb_vorbis *vorbis;
 char io[FILE_BUFFER];
} Stream;
typedef struct {uint64_t start;int id,rate;unsigned gen;} Segment;
static Stream streams[2];static int current_stream;                    /* decoder only */
static int16_t ring[RING*2];static _Atomic uint64_t ring_write,ring_read;
static Segment segments[SEGMENTS];static _Atomic unsigned segment_head,segment_tail;
static _Atomic unsigned want_gen,next_seq;
static _Atomic int want_id=-1,want_loop,want_next=-1,want_next_loop;
static unsigned decoder_gen,decoder_next_seq;static int pending_next=-1;/* decoder only */
static Segment playing={0,-1,0,0};static uint32_t music_phase;          /* mixer only */
static int music_id=-1;                                                 /* requested track, mixer only */
static float fade_gain=1,fade_target=1,fade_step;static int stop_after_fade;
static char data_root[1024];static FILE *audio_log,*setup_log;
static _Atomic int quit;
static _Atomic unsigned music_starts,music_loops,music_failures,fx_starts,underruns;
#ifdef SG_VITA
static SceUID audio_thread=-1,decoder_thread=-1;
#endif

static uint16_t u16(const unsigned char *p){return p[0]|(uint16_t)p[1]<<8;}
static uint32_t u32(const unsigned char *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static float clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static void push(Command c){
 unsigned h=atomic_load_explicit(&head,memory_order_relaxed),t=atomic_load_explicit(&tail,memory_order_acquire);
 if(h-t>=QUEUE){atomic_fetch_add(&dropped,1);return;}queue[h%QUEUE]=c;atomic_store_explicit(&head,h+1,memory_order_release);
}
static int find_asset(const char *key,int music){for(int i=0;i<asset_count;i++)if(assets[i].music==music&&!strcmp(assets[i].key,key))return i;return -1;}

static int load_wave(Asset *a){
 FILE *f=fopen(a->path,"rb");if(!f)return 0;
 unsigned char h[16];int good=0;long data=0;uint32_t bytes=0;int format=0,bits=0,align=0;
 if(fread(h,1,12,f)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4))goto done;
 while(fread(h,1,8,f)==8){uint32_t n=u32(h+4);long start=ftell(f);if(n>32*1024*1024)goto done;
  if(!memcmp(h,"fmt ",4)){if(n<16||fread(h,1,16,f)!=16)goto done;format=u16(h);a->channels=u16(h+2);a->rate=u32(h+4);align=u16(h+12);bits=u16(h+14);}
  else if(!memcmp(h,"data",4)){data=start;bytes=n;}
  if(fseek(f,start+n+(n&1),SEEK_SET))goto done;
 }
 if(format!=1||bits!=16||a->channels<1||a->channels>2||align!=2*a->channels||a->rate<8000||a->rate>96000||!data||!bytes||bytes>8*1024*1024||bytes%align)goto done;
 a->pcm=malloc(bytes);if(!a->pcm)goto done;
 if(fseek(f,data,SEEK_SET)||fread(a->pcm,1,bytes,f)!=bytes){free(a->pcm);a->pcm=NULL;goto done;}
 a->frames=bytes/align;good=1;
 done:fclose(f);return good;
}
static int register_asset(lua_State *L,int music){
 const char *name=luaL_checkstring(L,1),*key=luaL_optstring(L,2,name);
 if(asset_count==ASSETS)return luaL_error(L,"Audio asset limit");
 if(find_asset(key,music)>=0)return luaL_error(L,"Audio asset already registered: %s",key);
 while(!strncmp(name,"../",3))name+=3;
 if(name[0]=='/'||strchr(name,':')||strstr(name,".."))return luaL_error(L,"Invalid audio path");
 Asset *a=&assets[asset_count];snprintf(a->path,sizeof(a->path),"%s/%s",data_root,name);snprintf(a->key,sizeof(a->key),"%s",key);
 sg_diag_event(music?"music_register":"sfx_register",a->path);
 a->music=music;a->volume=clamp((float)luaL_optnumber(L,3,1),0,1);
 FILE *f=fopen(a->path,"rb");if(!f)return luaL_error(L,"Missing audio resource: %s",a->path);fclose(f);
 if(!music&&!load_wave(a)&&setup_log)fprintf(setup_log,"audio_fx_unsupported=%s (PCM16 WAV required)\n",name);
 asset_count++;lua_pushstring(L,key);return 1;
}
static int newfx(lua_State *L){return register_asset(L,0);}
static int newmusic(lua_State *L){return register_asset(L,1);}
static int playfx(lua_State *L){
 int id=lua_isnil(L,1)?-1:find_asset(luaL_checkstring(L,1),0);
 if(id<0&&!lua_isnil(L,1))return luaL_error(L,"Unknown sound: %s",lua_tostring(L,1));
 Command c={.type=id<0?DELETE_FX:PLAY_FX,.asset=id,.channel=luaL_optint(L,2,-1),.volume=clamp(luaL_optnumber(L,3,1),0,1),.pan=clamp(luaL_optnumber(L,4,0),-1,1),.pitch=clamp(luaL_optnumber(L,5,1),.125f,4)};
 push(c);lua_pushinteger(L,c.channel);return 1;
}
static int playmusic(lua_State *L){
 int id=lua_isnoneornil(L,1)?-1:find_asset(luaL_checkstring(L,1),1);
 if(id<0&&!lua_isnoneornil(L,1))return luaL_error(L,"Unknown music: %s",lua_tostring(L,1));
 if(sg_audio_debug_nomusic)return 0;
 push((Command){.type=PLAY_MUSIC,.asset=id,.loop=lua_toboolean(L,3),.fade=fmax(0,luaL_optnumber(L,4,0))});return 0;
}
static int nextmusic(lua_State *L){int id=find_asset(luaL_checkstring(L,1),1);if(id<0)return luaL_error(L,"Unknown queued music");push((Command){.type=NEXT_MUSIC,.asset=id,.loop=lua_toboolean(L,3)});return 0;}
static int volume(lua_State *L,int music){
 float *query=music?&query_music:&query_sfx;
 if(lua_gettop(L)){if(lua_gettop(L)>1&&!lua_isnil(L,2))return luaL_error(L,"Per-asset audio volume unsupported");
  *query=lua_isboolean(L,1)?(lua_toboolean(L,1)?0:1):clamp(luaL_checknumber(L,1),0,1);
  push((Command){.type=music?MUSIC_GAIN:FX_GAIN,.volume=*query});
 }lua_pushnumber(L,*query);return 1;
}
static int fxvol(lua_State *L){return volume(L,0);}
static int musvol(lua_State *L){return volume(L,1);}
static int delfx(lua_State *L){int id=find_asset(luaL_checkstring(L,1),0);push((Command){.type=DELETE_FX,.asset=id,.channel=-1});return 0;}
/* chnlfx(channel|{channels}, "volume"|"pan"|"speed", v) on the fx voices;
 * speed is not supported and ignored. Commands of one Lua frame are applied
 * together by the mixer, so lockaudio()/unlockaudio() need not do anything. */
static int chnlfx(lua_State *L){
 const char *param=luaL_checkstring(L,2);float v=(float)luaL_checknumber(L,3);
 int type=!strcmp(param,"volume")?CHANNEL_VOLUME:!strcmp(param,"pan")?CHANNEL_PAN:-1;if(type<0)return 0;
 if(type==CHANNEL_VOLUME)v=clamp(v,0,1);else v=clamp(v,-1,1);
 if(lua_istable(L,1)){int n=(int)lua_objlen(L,1);for(int i=1;i<=n;i++){lua_rawgeti(L,1,i);push((Command){.type=type,.channel=(int)lua_tointeger(L,-1),.volume=v});lua_pop(L,1);}}
 else push((Command){.type=type,.channel=luaL_checkint(L,1),.volume=v});
 return 0;
}
static int audio_lock(lua_State *L){(void)L;return 0;}

static void stream_close(Stream *s){
 if(!s->open)return;
 if(s->ogg){stb_vorbis_close(s->vorbis);s->vorbis=NULL;}else drmp3_uninit(&s->mp3);
 s->open=0;
}
static int stream_open(Stream *s,int id,int loop){
 stream_close(s);if(id<0)return 0;
 const char *path=assets[id].path;size_t n=strlen(path);
 sg_diag_event("music_open",path);
 s->ogg=n>4&&!strcmp(path+n-4,".ogg");s->id=id;s->loop=loop;
 if(s->ogg){
  FILE *f=fopen(path,"rb");int error=0;
  if(f)setvbuf(f,s->io,_IOFBF,sizeof(s->io));
  /* stb_vorbis owns the FILE (close=1) and closes it in stb_vorbis_close. */
  s->vorbis=f?stb_vorbis_open_file(f,1,&error,NULL):NULL;
  if(!s->vorbis){if(f)fclose(f);goto failed;}
  {stb_vorbis_info info=stb_vorbis_get_info(s->vorbis);s->channels=info.channels;s->rate=(int)info.sample_rate;}
 }else{
  if(!drmp3_init_file(&s->mp3,path,NULL))goto failed;
  s->channels=(int)s->mp3.channels;s->rate=(int)s->mp3.sampleRate;
 }
 s->open=1;
 if(s->channels<1||s->channels>2||s->rate<8000||s->rate>96000){stream_close(s);goto failed;}
 return 1;
 failed:
 atomic_fetch_add(&music_failures,1);
 if(audio_log)fprintf(audio_log,"audio_music_open_failed=%s\n",path);
 return 0;
}
static unsigned stream_read(Stream *s,int16_t *out,unsigned frames){
 if(s->ogg)return (unsigned)stb_vorbis_get_samples_short_interleaved(s->vorbis,s->channels,out,(int)(frames*(unsigned)s->channels));
 return (unsigned)drmp3_read_pcm_frames_s16(&s->mp3,frames,out);
}
static void stream_rewind(Stream *s){
 if(s->ogg){stb_vorbis_seek_start(s->vorbis);return;}
 drmp3_seek_to_pcm_frame(&s->mp3,0);
}
static int publish(int id,int rate){
 unsigned h=atomic_load_explicit(&segment_head,memory_order_relaxed);
 if(h-atomic_load_explicit(&segment_tail,memory_order_acquire)>=SEGMENTS)return 0;
 segments[h%SEGMENTS]=(Segment){atomic_load_explicit(&ring_write,memory_order_relaxed),id,rate,decoder_gen};
 atomic_store_explicit(&segment_head,h+1,memory_order_release);return 1;
}
static void announce(const Stream *s){
 atomic_fetch_add(&music_starts,1);
 if(audio_log)fprintf(audio_log,"audio_music=%s hz=%d channels=%d\n",assets[s->id].key,s->rate,s->channels);
}
/* One unit of decoder work. Returns 0 when there is nothing to do. */
static int decode_step(void){
 unsigned gen=atomic_load_explicit(&want_gen,memory_order_acquire);
 if(gen!=decoder_gen){
  if(atomic_load_explicit(&segment_head,memory_order_relaxed)-atomic_load_explicit(&segment_tail,memory_order_acquire)>=SEGMENTS)return 0;
  decoder_gen=gen;decoder_next_seq=0;pending_next=-1;
  stream_close(&streams[0]);stream_close(&streams[1]);current_stream=0;
  int id=atomic_load(&want_id);
  if(stream_open(&streams[0],id,atomic_load(&want_loop))){publish(id,streams[0].rate);announce(&streams[0]);}
  else publish(-1,0);
  return 1;
 }
 Stream *s=&streams[current_stream];
 unsigned seq=atomic_load_explicit(&next_seq,memory_order_acquire);
 if(seq!=decoder_next_seq&&s->open){
  /* Open the queued track ahead of time so the switch is immediate. */
  decoder_next_seq=seq;pending_next=atomic_load(&want_next);
  Stream *n=&streams[1-current_stream];
  if(!stream_open(n,pending_next,atomic_load(&want_next_loop)))pending_next=-1;
  return 1;
 }
 if(!s->open)return 0;
 uint64_t w=atomic_load_explicit(&ring_write,memory_order_relaxed);
 uint64_t used=w-atomic_load_explicit(&ring_read,memory_order_acquire);
 if(used>RING-CHUNK)return 0;
 unsigned offset=(unsigned)(w%RING),room=RING-offset<CHUNK?RING-offset:CHUNK;
 static int16_t pcm[CHUNK*2];
 unsigned got=stream_read(s,pcm,room);
 if(!got){
  Stream *n=&streams[1-current_stream];
  if(pending_next>=0&&n->open){
   if(!publish(n->id,n->rate))return 0;
   stream_close(s);current_stream=1-current_stream;pending_next=-1;announce(n);
  }else if(s->loop){
   stream_rewind(s);atomic_fetch_add(&music_loops,1);
   if(!(got=stream_read(s,pcm,room))){publish(-1,0);stream_close(s);}
  }else{
   if(!publish(-1,0))return 0;
   stream_close(s);
  }
  if(!got)return 1;
 }
 for(unsigned i=0;i<got;i++){
  ring[2*(offset+i)]=pcm[i*(unsigned)s->channels];
  ring[2*(offset+i)+1]=pcm[i*(unsigned)s->channels+(s->channels==2)];
 }
 atomic_store_explicit(&ring_write,w+got,memory_order_release);
 return 1;
}
static void request_music(int id,int loop){
 music_id=id;
 atomic_store(&want_next,-1);atomic_fetch_add_explicit(&next_seq,1,memory_order_release);
 atomic_store(&want_id,id);atomic_store(&want_loop,loop);
 atomic_fetch_add_explicit(&want_gen,1,memory_order_release);
}
static void commands(void){
 unsigned t=atomic_load_explicit(&tail,memory_order_relaxed),h=atomic_load_explicit(&head,memory_order_acquire);
 while(t<h){Command c=queue[t++%QUEUE];
  if(c.type==PLAY_FX){int channel=c.channel;
   if(channel<0){for(channel=0;channel<CHANNELS;channel++)if(voices[channel].asset<0)break;if(channel==CHANNELS)channel=CHANNELS-1;}
   if(channel<CHANNELS&&assets[c.asset].pcm){Asset *a=&assets[c.asset];voices[channel]=(Voice){c.asset,0,(uint32_t)(a->rate*65536.0*c.pitch/RATE),c.volume,c.pan};atomic_fetch_add(&fx_starts,1);}
  }else if(c.type==DELETE_FX){for(int i=0;i<CHANNELS;i++)if((c.channel<0||c.channel==i)&&(c.asset<0||voices[i].asset==c.asset))voices[i].asset=-1;
  }else if(c.type==PLAY_MUSIC){
   if(c.asset<0){if(c.fade>0&&music_id>=0){fade_target=0;fade_step=-fade_gain/(c.fade*RATE);stop_after_fade=1;}else request_music(-1,0);}
   else {request_music(c.asset,c.loop);fade_gain=c.fade>0?0:1;fade_target=1;fade_step=c.fade>0?1/(c.fade*RATE):0;stop_after_fade=0;}
  }else if(c.type==NEXT_MUSIC){atomic_store(&want_next,c.asset);atomic_store(&want_next_loop,c.loop);atomic_fetch_add_explicit(&next_seq,1,memory_order_release);}
  else if(c.type==FX_GAIN)sfx_gain=c.volume;
  else if(c.type==MUSIC_GAIN)music_gain=c.volume;
  else if(c.type==CHANNEL_VOLUME&&c.channel>=0&&c.channel<CHANNELS)voices[c.channel].volume=c.volume;
  else if(c.type==CHANNEL_PAN&&c.channel>=0&&c.channel<CHANNELS)voices[c.channel].pan=c.volume;
 }atomic_store_explicit(&tail,t,memory_order_release);
}

/* Mixer side: move to the segment of the requested track once it is published. */
static void follow_segments(void){
 unsigned gen=atomic_load_explicit(&want_gen,memory_order_relaxed);
 unsigned t=atomic_load_explicit(&segment_tail,memory_order_relaxed),h=atomic_load_explicit(&segment_head,memory_order_acquire);
 uint64_t r=atomic_load_explicit(&ring_read,memory_order_relaxed);
 while(t!=h){
  Segment seg=segments[t%SEGMENTS];
  if(seg.gen==gen){
   if(playing.gen!=gen){r=seg.start;music_phase=0;}
   else if(r<seg.start)break;
   playing=seg;
  }
  t++;
 }
 atomic_store_explicit(&ring_read,r,memory_order_release);
 atomic_store_explicit(&segment_tail,t,memory_order_release);
}
void sg_audio_mix(int16_t *out,unsigned frames){
 commands();
#ifndef SG_VITA
 while(decode_step()){}
#endif
 follow_segments();
 int live=music_id>=0&&playing.gen==atomic_load_explicit(&want_gen,memory_order_relaxed)&&playing.id>=0;
 int active=live;
 if(!active)for(int i=0;i<CHANNELS;i++)if(voices[i].asset>=0){active=1;break;}
 if(!active){memset(out,0,(size_t)frames*2*sizeof(*out));return;}
 uint64_t r=atomic_load_explicit(&ring_read,memory_order_relaxed);
 uint64_t w=atomic_load_explicit(&ring_write,memory_order_acquire);
 int starved=0;
 for(unsigned n=0;n<frames;n++){
  int left=0,right=0;
  if(live){
   /* A queued track begins at its own segment. */
   if(atomic_load_explicit(&segment_head,memory_order_acquire)!=atomic_load_explicit(&segment_tail,memory_order_relaxed)){
    atomic_store_explicit(&ring_read,r,memory_order_release);follow_segments();
    r=atomic_load_explicit(&ring_read,memory_order_relaxed);
    if(playing.id<0||playing.gen!=atomic_load(&want_gen))live=0;
   }
  }
  if(live){
   if(r>=w)w=atomic_load_explicit(&ring_write,memory_order_acquire);
   if(r<w){
    float gain=music_gain*assets[playing.id].volume*fade_gain;
    left=(int)(ring[2*(r%RING)]*gain);right=(int)(ring[2*(r%RING)+1]*gain);
    music_phase+=(uint32_t)(((uint64_t)playing.rate<<16)/RATE);r+=music_phase>>16;music_phase&=65535;
    if(r>w)r=w;
   }else starved=1;
  }
  if(fade_step){fade_gain+=fade_step;if((fade_step>0&&fade_gain>=fade_target)||(fade_step<0&&fade_gain<=fade_target)){fade_gain=fade_target;fade_step=0;if(stop_after_fade){atomic_store_explicit(&ring_read,r,memory_order_release);request_music(-1,0);live=0;}}}
  for(int i=0;i<CHANNELS;i++){
   Voice *v=&voices[i];if(v->asset<0)continue;Asset *a=&assets[v->asset];uint32_t pos=v->position>>16;
   if(pos>=a->frames){v->asset=-1;continue;}
   unsigned next=pos+1<a->frames?pos+1:pos,frac=v->position&65535;
   int l0=a->pcm[pos*a->channels],l1=a->pcm[next*a->channels],r0=a->pcm[pos*a->channels+(a->channels==2)],r1=a->pcm[next*a->channels+(a->channels==2)];
   float gain=v->volume*a->volume*sfx_gain;
   left+=(int)((l0+(int64_t)(l1-l0)*frac/65536)*gain*(v->pan>0?1-v->pan:1));
   right+=(int)((r0+(int64_t)(r1-r0)*frac/65536)*gain*(v->pan<0?1+v->pan:1));v->position+=v->step;
  }
  out[2*n]=left<-32768?-32768:left>32767?32767:left;out[2*n+1]=right<-32768?-32768:right>32767?32767:right;
 }
 if(starved)atomic_fetch_add(&underruns,1);
 atomic_store_explicit(&ring_read,r,memory_order_release);
}

#ifdef SG_VITA
static int decoder_entry(SceSize size,void *arg){
 (void)size;(void)arg;
 while(!atomic_load_explicit(&quit,memory_order_acquire))if(!decode_step())sceKernelDelayThread(5000);
 return 0;
}
static int audio_entry(SceSize size,void *arg){
 (void)size;(void)arg;const unsigned frames=2048;int16_t *buffers=memalign(64,2*frames*2*sizeof(int16_t));
 if(!buffers)return -1;
 int port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,frames,RATE,SCE_AUDIO_OUT_MODE_STEREO);
 if(audio_log){fprintf(audio_log,"audio_port_rc=%d rate=%d block=%u\n",port,RATE,frames);fflush(audio_log);}
 if(port<0){free(buffers);return port;}
 int volume[2]={16384,16384};int rc=sceAudioOutSetVolume(port,SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH,volume);
 unsigned active=0;uint64_t blocks=0,max_fill=0,late=0;
 while(rc>=0&&!atomic_load_explicit(&quit,memory_order_acquire)){
  int16_t *p=buffers+active*frames*2;uint64_t start=sg_now_us();sg_audio_mix(p,frames);uint64_t fill=sg_now_us()-start;
  if(fill>max_fill)max_fill=fill;if(fill>(uint64_t)frames*1000000/RATE)late++;
  rc=sceAudioOutOutput(port,p);active^=1;blocks++;sg_diag_audio((unsigned)blocks,rc);
  if(audio_log&&blocks%120==0){fprintf(audio_log,"audio_blocks=%llu fill_max_us=%llu late_blocks=%llu underruns=%u queue_drops=%u rc=%d\n",(unsigned long long)blocks,(unsigned long long)max_fill,(unsigned long long)late,atomic_load(&underruns),atomic_load(&dropped),rc);fflush(audio_log);}
 }
 sceAudioOutOutput(port,NULL);sceAudioOutReleasePort(port);free(buffers);
 if(audio_log){fprintf(audio_log,"audio_stop_rc=%d blocks=%llu\n",rc,(unsigned long long)blocks);fflush(audio_log);}return rc;
}
#endif

int sg_audio_start(FILE *log){
 (void)log;
#ifdef SG_VITA
 audio_log=sg_diag_open("audio.log");
 if(!audio_log){char path[1536];snprintf(path,sizeof(path),"%s/audio.log",data_root);audio_log=fopen(path,"a");}
 if(audio_log)setvbuf(audio_log,NULL,_IOLBF,4096);
 decoder_thread=sceKernelCreateThread("SG music decoder",decoder_entry,0x100000E8,0x20000,0,SCE_KERNEL_CPU_MASK_USER_1|SCE_KERNEL_CPU_MASK_USER_2,NULL);
 if(decoder_thread>=0&&sceKernelStartThread(decoder_thread,0,NULL)<0){sceKernelDeleteThread(decoder_thread);decoder_thread=-1;}
 if(decoder_thread<0&&log)fprintf(log,"music_decoder_thread_failed=%d\n",decoder_thread);
 audio_thread=sceKernelCreateThread("SG native audio",audio_entry,0x100000E0,0x40000,0,SCE_KERNEL_CPU_MASK_USER_2,NULL);
 int rc=audio_thread<0?audio_thread:sceKernelStartThread(audio_thread,0,NULL);
 if(rc>=0)sg_diag_thread(SG_THREAD_AUDIO,audio_thread);
 if(log){fprintf(log,"audio_thread=%d start_rc=%d log=audio.log\n",audio_thread,rc);fflush(log);}
 if(rc<0&&audio_thread>=0){sceKernelDeleteThread(audio_thread);audio_thread=-1;}return rc>=0;
#else
 return 1; /* Host tests explicitly drive sg_audio_mix; no device output. */
#endif
}
static void reg(lua_State *L,const char *name,lua_CFunction fn){lua_pushcfunction(L,fn);lua_setglobal(L,name);}
SgAudioStats sg_audio_stats(void){return (SgAudioStats){atomic_load(&music_starts),atomic_load(&music_loops),atomic_load(&music_failures),atomic_load(&fx_starts),atomic_load(&dropped),atomic_load(&underruns)};}
void sg_audio_init(lua_State *L,const char *root,FILE *log){
 snprintf(data_root,sizeof(data_root),"%s",root);setup_log=log;
 for(int i=0;i<CHANNELS;i++)voices[i].asset=-1;
 reg(L,"newsfx",newfx);reg(L,"newmus",newmusic);reg(L,"sfx",playfx);reg(L,"music",playmusic);reg(L,"mus",playmusic);
 reg(L,"musvol",musvol);reg(L,"sfxvol",fxvol);reg(L,"nxtmusic",nextmusic);reg(L,"delsfx",delfx);
 reg(L,"chnlfx",chnlfx);reg(L,"lockaudio",audio_lock);reg(L,"unlockaudio",audio_lock);
}
void sg_audio_close(void){
 atomic_store_explicit(&quit,1,memory_order_release);
#ifdef SG_VITA
 if(audio_thread>=0){sceKernelWaitThreadEnd(audio_thread,NULL,NULL);sg_diag_thread(SG_THREAD_AUDIO,-1);sceKernelDeleteThread(audio_thread);audio_thread=-1;}
 if(decoder_thread>=0){sceKernelWaitThreadEnd(decoder_thread,NULL,NULL);sceKernelDeleteThread(decoder_thread);decoder_thread=-1;}
#endif
 stream_close(&streams[0]);stream_close(&streams[1]);if(audio_log)fclose(audio_log);audio_log=NULL;setup_log=NULL;for(int i=0;i<asset_count;i++)free(assets[i].pcm);memset(assets,0,sizeof(assets));asset_count=0;
 atomic_store(&head,0);atomic_store(&tail,0);atomic_store(&dropped,0);atomic_store(&quit,0);
 sfx_gain=music_gain=query_sfx=query_music=1;fade_step=0;fade_gain=1;stop_after_fade=0;
 current_stream=0;decoder_gen=decoder_next_seq=0;pending_next=-1;playing=(Segment){0,-1,0,0};music_phase=0;music_id=-1;
 atomic_store(&ring_write,0);atomic_store(&ring_read,0);atomic_store(&segment_head,0);atomic_store(&segment_tail,0);
 atomic_store(&want_gen,0);atomic_store(&next_seq,0);atomic_store(&want_id,-1);atomic_store(&want_next,-1);atomic_store(&underruns,0);
 atomic_store(&music_starts,0);atomic_store(&music_loops,0);atomic_store(&music_failures,0);atomic_store(&fx_starts,0);
}
