#include "clip_effect.h"
static U page_voice_fx;
#include "clip.h"
#ifdef FD_FULL
#include "fd_pcm.h"
#endif
#include <malloc.h>
static int script_cv_level=100;
static AudioDriver drv;
static AudioDriverWaveBuf wave[AUDIO_COUNT];
static void *pool[AUDIO_COUNT];
static int ready,created,initialized,playing[AUDIO_COUNT],reported[AUDIO_COUNT];
static int audio_result(const char *step,Result r){
 fprintf(logfile,"AUDREN %s %08x\n",step,r);fflush(logfile);
 return R_SUCCEEDED(r);
}
static void audio_init(void){
 static const AudioRendererConfig cfg={.output_rate=AudioRendererOutputRate_48kHz,.num_voices=24,.num_sinks=1,.num_mix_objs=1,.num_mix_buffers=2};
 static const u8 channels[]={0,1};
 if(!(initialized=audio_result("init",audrenInitialize(&cfg))))return;
 if(!(created=audio_result("create",audrvCreate(&drv,&cfg,2))))return;
 if(audrvDeviceSinkAdd(&drv,AUDREN_DEFAULT_DEVICE_NAME,2,channels)<0)return;
 ready=audio_result("update",audrvUpdate(&drv))&&audio_result("start",audrenStartAudioRenderer());
}
static int active_voice;
static float source_gain(int ch){
 if(ch==6)return opt[AMBIENT]*tracks[ch].level*0.00005f;
 #ifdef FD_FULL
 if(ch==3&&(active_voice&65535)==9998)return opt[CV]*role_level(active_voice)*0.00005f;
#endif
 if(ch==3)return opt[CV]*role_level(active_voice)*0.00005f*(script_cv_level/100.f);
 if(ch>=BGV_FIRST)return opt[BGV_GAIN]*tracks[ch].level*0.00005f;
 if(ch>=7)return opt[special_se(tracks[ch].id)?HSE_GAIN:SCENE_SE]*tracks[ch].level*0.00005f;
 int n=ch==0?MUSIC:ch==1?SCENE_SE:ch==3?CV:UI_SE;
 return opt[n]*(ch?0.005f:0.005f*track_level*music_level/10000.0f);
}
static float channel_gain(int ch){return source_gain(ch)*opt[MASTER]*0.01f;}
static void refresh_mix(void){
 if(ready)for(int ch=0;ch<AUDIO_COUNT;ch++)if(pool[ch])
  for(int i=0;i<2;i++)audrvVoiceSetMixFactor(&drv,ch,channel_gain(ch),0,i);
}
static void set_voice_level(int level){opt[CV]=level;refresh_mix();option_save();}
static void audio_event(int ch,int id){
 if(!ready)return;
 if(playing[ch]){audrvVoiceStop(&drv,ch);playing[ch]=0;audrvUpdate(&drv);}
 if(id<0)return;
 if(ch==3)active_voice=id;
 static int loaded[AUDIO_COUNT]={[0 ... AUDIO_COUNT-1]=-1};
 static U loaded_fx[AUDIO_COUNT];
 U fx=ch==3?page_voice_fx:(ch>=7&&ch<BGV_FIRST?proc.se_fx:0);
#ifdef FD_FULL
 if(ch==3&&(id&65535)==9998)fx=0;
#endif
 if(loaded[ch]!=id||loaded_fx[ch]!=fx){
  u64 load_begin=armGetSystemTick();
  // 192 s at 48 kHz mono PCM16 needs 18,432,000 bytes. Pools are lazy.
  const size_t size=(ch==3||ch>=BGV_FIRST)?12582912:(ch==1||ch>=6)?20971520:ch?2097152:33554432;
  char name[96];snprintf(name,sizeof name,ROOT "%s%d.pcm",(ch==3||ch>=BGV_FIRST)?"voice":ch>=2&&ch<6?"ui":ch?"se":"bgm",id);
  if(!ch&&id<256&&track_id[id])snprintf(name,sizeof name,ROOT "music/bgm%d.pcm",track_id[id]);
  if(!ch&&id==9000)snprintf(name,sizeof name,ROOT "cinema/opening.pcm");
  if(ch==6)snprintf(name,sizeof name,ROOT "amb%d.ogg",id);
  FILE *cached_music=NULL;
#ifdef FD_FULL
  // The title screen runs before the VM reads its game profile.
  if(!ch&&id>0&&id<256&&track_id[id]){
   cached_music=fopen(name,"rb");
  }
#else
  if(fd_profile&&!ch&&id>0&&id<256){
   snprintf(name,sizeof name,ROOT "music/bgm%d.pcm",id);
   cached_music=fopen(name,"rb");
  }
#endif
  FILE *cached_clip=NULL;
#ifdef FD_FULL
  if(id>0&&(ch==3||ch==1||(ch>=7&&ch<BGV_FIRST)))
   cached_clip=pcm_open(ch==3?id:-id);
#endif
  FILE *f=cached_clip?cached_clip:cached_music?cached_music:ch==0&&id!=9000?archive_audio_file(id,6):ch==6?archive_audio_file(id,7):(ch==1||ch==3||ch>=7)?archive_audio_file(id,(ch==3||ch>=BGV_FIRST)?3:4):NULL;
  int compressed=(f!=NULL&&!cached_music&&!cached_clip)||ch==6;
  if(cached_music)fprintf(logfile,"FD_PCM id=%d\n",id);
  else if(cached_clip){ /* memory-backed PCM */ }
  else if(f)fprintf(logfile,"SD_OGG ch=%d id=%d\n",ch,id);
  else f=fopen(name,"rb");
  if(f&&!compressed&&(ch==1||ch==3||ch>=7)){
   fseek(f,0,SEEK_END);long bytes=ftell(f);rewind(f);
   if(bytes<=0||(bytes&1)||(size_t)bytes>size){fclose(f);f=NULL;}
  }
  if(!f&&(ch==1||ch==3||ch>=7)){
   snprintf(name,sizeof name,ROOT "media2/%s%d.ogg",(ch==3||ch>=BGV_FIRST)?"voice":"se",id);
   f=fopen(name,"rb");compressed=1;
  }
  if(!f&&ch==3){
   snprintf(name,sizeof name,ROOT "config/voice%d.ogg",id);
   f=fopen(name,"rb");compressed=1;
  }
  if(!f){fprintf(logfile,"PCM_MISSING %s\n",name);return;}
  fseek(f,0,SEEK_END);long len=ftell(f);rewind(f);
  if(!compressed&&(len<=0||(size_t)len>size||(len&1))){fclose(f);return;}
  if(!pool[ch]){
   pool[ch]=memalign(4096,size);
   if(!pool[ch]){fclose(f);return;}
   int mp=audrvMemPoolAdd(&drv,pool[ch],size);
   if(mp<0){fclose(f);ready=0;return;}
   audrvMemPoolAttach(&drv,mp);
   if(!audio_result("attach",audrvUpdate(&drv))||!audrvVoiceInit(&drv,ch,1,PcmFormat_Int16,48000)){fclose(f);ready=0;return;}
   audrvVoiceSetDestinationMix(&drv,ch,AUDREN_FINAL_MIX_ID);
   for(int i=0;i<2;i++)audrvVoiceSetMixFactor(&drv,ch,channel_gain(ch),0,i);
  }
  void *ptr=pool[ch];loaded[ch]=-1;
  int ok;
  if(compressed){len=decode_clip(f,ptr,size);ok=len>0;}
  else ok=fread(ptr,1,len,f)==(size_t)len;
  fclose(f);if(!ok){fprintf(logfile,"CLIP_FAIL %d %d\n",ch,id);return;}
#ifdef FD_FULL
  // Retain short effects decoded on demand, before any channel-specific DSP.
  if(!cached_clip&&id>0&&(ch==1||(ch>=7&&ch<BGV_FIRST))&&len<=1048576&&!pcm_find(-id)){
   void *copy=malloc(len);
   if(copy){memcpy(copy,ptr,len);pcm_store((Decoded){-id,(unsigned)len,0,copy});}
  }
#endif
  if(fx){clip_effect(ptr,len/2,fx);fprintf(logfile,"CLIP_FX ch=%d fx=%u\n",ch,fx);}
  loaded_fx[ch]=fx;
  armDCacheFlush(ptr,(len+63)&~63L);memset(&wave[ch],0,sizeof wave[ch]);
  wave[ch].data_raw=ptr;wave[ch].size=len;wave[ch].end_sample_offset=len/2;wave[ch].is_looping=!ch&&id!=9000;
  u64 audio_ms=armTicksToNs(armGetSystemTick()-load_begin)/1000000ULL;
  if(!ch||audio_ms>=50)fprintf(logfile,"%s ch=%d id=%d ms=%llu\n",audio_ms>=50?"SLOW_AUDIO":"LOAD_AUDIO",ch,id,(unsigned long long)audio_ms);
  loaded[ch]=id;
 }
 if(ch>=6)wave[ch].is_looping=tracks[ch].loop;
 if(ch==3||ch>=6)for(int i=0;i<2;i++)audrvVoiceSetMixFactor(&drv,ch,channel_gain(ch),0,i);
 if(!audrvVoiceAddWaveBuf(&drv,ch,&wave[ch])){fprintf(logfile,"QUEUE_FAIL %d\n",ch);return;}
 audrvVoiceStart(&drv,ch);playing[ch]=1;reported[ch]=0;
 fprintf(logfile,"PCM_START ch=%d id=%d\n",ch,id);
}
static void audio_tick(void){
 if(!ready)return;
 Result r=audrvUpdate(&drv);if(R_FAILED(r)){ready=audio_result("tick",r);return;}
 for(int i=0;i<AUDIO_COUNT;i++)if(playing[i]&&!reported[i]){
  U count=audrvVoiceGetPlayedSampleCount(&drv,i);
  if(count){fprintf(logfile,"PCM_PROGRESS ch=%d samples=%u\n",i,count);fflush(logfile);reported[i]=1;}
 }
}
static void audio_close(void){
 if(created)audrvClose(&drv);
 if(initialized)audrenExit();
 for(int i=0;i<AUDIO_COUNT;i++)free(pool[i]);
}
