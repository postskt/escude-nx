#include <stdatomic.h>
// Signed keys separate dialogue (+) from effects (-). Cache unfiltered PCM
// so the same recording can be replayed with different scene presets.
enum { PCM_SLOTS=24,PCM_LIMIT=16*1024*1024,PCM_CLIP=4*1024*1024 };
typedef struct {uint16_t sid,mid;int key;} AudioHint;
typedef struct {int key;unsigned bytes,stamp;void *data;} Decoded;
static AudioHint audio_hints[65536];
static Decoded pcm[PCM_SLOTS],decoded;
static unsigned pcm_bytes,pcm_clock,pcm_hits,pcm_misses,pcm_evictions,pcm_errors;
static int audio_n,audio_at,audio_end,decoder_on,decoder_key;
static Thread decoder_thread;
static LEvent decoder_signal;
static atomic_int decoder_busy,decoder_exit;
static Decoded *pcm_find(int key){
 for(int i=0;i<PCM_SLOTS;i++)if(pcm[i].key==key&&pcm[i].data)return pcm+i;
 return NULL;
}
static void pcm_store(Decoded item){
 if(!item.data||!item.bytes||item.bytes>PCM_CLIP||pcm_find(item.key)){free(item.data);return;}
 for(;;){
  int empty=-1,oldest=-1;
  for(int i=0;i<PCM_SLOTS;i++){
   if(!pcm[i].data)empty=i;
   else if(oldest<0||pcm[i].stamp<pcm[oldest].stamp)oldest=i;
  }
  if(empty>=0&&pcm_bytes+item.bytes<=PCM_LIMIT){
   item.stamp=++pcm_clock;pcm[empty]=item;pcm_bytes+=item.bytes;return;
  }
  pcm_bytes-=pcm[oldest].bytes;free(pcm[oldest].data);pcm[oldest]=(Decoded){0};pcm_evictions++;
 }
}
static FILE *pcm_open(int key){
 Decoded *hit=pcm_find(key);
 if(!hit){pcm_misses++;return NULL;}
 FILE *fp=fmemopen(hit->data,hit->bytes,"rb");
 if(fp){hit->stamp=++pcm_clock;pcm_hits++;}
 return fp;
}
static void decode_worker(void *unused){
 (void)unused;
 FILE *banks[2]={fopen(ARCHIVE_ROOT "voc.bin","rb"),fopen(ARCHIVE_ROOT "snd.bin","rb")};
 void *raw=malloc(2*1024*1024),*scratch=malloc(PCM_CLIP);
 for(;;){
  if(!leventWait(&decoder_signal,UINT64_MAX))continue;
  if(atomic_load(&decoder_exit))break;
  int queued=1;
  if(!atomic_compare_exchange_strong(&decoder_busy,&queued,3))continue;
  int key=decoder_key;
  Decoded result={.key=key};
  const ArchiveEntry *e=audio_lookup(key<0?-key:key,key<0?4:3);
  FILE *in=banks[key<0];
  if(in&&e&&raw&&scratch&&e->size&&e->size<=2097152&&e->off<=2147483647&&
     !fseek(in,e->off,SEEK_SET)&&fread(raw,1,e->size,in)==e->size){
   FILE *f=fmemopen(raw,e->size,"rb");
   if(f){
    long n=decode_clip(f,scratch,PCM_CLIP);fclose(f);
    if(n>0&&n<=PCM_CLIP&&(result.data=malloc(n))){
     memcpy(result.data,scratch,n);result.bytes=n;
    }
   }
  }
  decoded=result;atomic_store(&decoder_busy,2);
 }
 for(int i=0;i<2;i++)if(banks[i])fclose(banks[i]);
 free(raw);free(scratch);
}
static void pcm_start(void){
 FILE *f=fopen(ROOT "audio-plan-r11.bin","rb");if(!f)return;
 audio_n=fread(audio_hints,sizeof(AudioHint),65536,f);fclose(f);
 if(!audio_n)return;
 leventInit(&decoder_signal,false,true);
 Result rc=threadCreate(&decoder_thread,decode_worker,NULL,NULL,256*1024,0x32,-2);
 if(R_SUCCEEDED(rc)){
  rc=threadStart(&decoder_thread);
  if(R_SUCCEEDED(rc))decoder_on=1;else threadClose(&decoder_thread);
 }
 fprintf(logfile,"PCM_PLAN count=%d rc=%x\n",audio_n,rc);
}
static void pcm_plan(U sid,U mid){
 int lo=0,hi=audio_n;
 while(lo<hi){
  int i=(lo+hi)/2;
  AudioHint h=audio_hints[i];
  if(h.sid<sid||(h.sid==sid&&h.mid<mid))lo=i+1;else hi=i;
 }
 audio_at=audio_end=lo;
 while(audio_end<audio_n&&audio_hints[audio_end].sid==sid&&audio_hints[audio_end].mid==mid)audio_end++;
}
static void pcm_tick(int cancel){
 if(!decoder_on)return;
 if(cancel)audio_at=audio_end;
 if(atomic_load(&decoder_busy)==2){
  if(!decoded.data)pcm_errors++;
  if(cancel)free(decoded.data);else pcm_store(decoded);
  decoded=(Decoded){0};atomic_store(&decoder_busy,0);
 }
 if(atomic_load(&decoder_busy))return;
 while(audio_at<audio_end){
  int key=audio_hints[audio_at++].key;
  if(!key||key==INT32_MIN||pcm_find(key))continue;
  decoder_key=key;atomic_store(&decoder_busy,1);leventSignal(&decoder_signal);break;
 }
}
static void pcm_shutdown(void){
 if(decoder_on){
  atomic_store(&decoder_exit,1);leventSignal(&decoder_signal);
  threadWaitForExit(&decoder_thread);threadClose(&decoder_thread);free(decoded.data);
 }
 for(int j=0;j<PCM_SLOTS;j++)free(pcm[j].data);
}
