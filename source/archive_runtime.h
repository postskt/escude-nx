#ifdef LOCAL_ARCHIVES
#define ARCHIVE_ROOT ROOT "archives/"
#else
#define ARCHIVE_ROOT "sdmc:/escnx_archives/"
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct __attribute__((packed)) {uint8_t bank;uint64_t off,size;uint32_t w,h;char key[128];} ArchiveEntry;
static FILE *archive_file;static ArchiveEntry archive_cache[26000];static int archive_count;
static int archive_open(const char *path){
 archive_file=fopen(path,"rb");if(!archive_file)return 0;
 char magic[8];uint32_t n,sets,a;if(fread(magic,1,8,archive_file)!=8||memcmp(magic,"EARCIDX1",8))return 0;
 if(fread(&n,4,1,archive_file)!=1)return 0;fread(&sets,4,1,archive_file);fread(&a,4,1,archive_file);
 archive_count=0;
 for(uint32_t i=0;i<n&&archive_count<26000;i++){
  ArchiveEntry *e=&archive_cache[archive_count];uint16_t len;
  if(fread(&e->bank,1,1,archive_file)!=1||fread(&e->off,8,1,archive_file)!=1||fread(&e->size,8,1,archive_file)!=1||fread(&e->w,4,1,archive_file)!=1||fread(&e->h,4,1,archive_file)!=1||fread(&len,2,1,archive_file)!=1)break;
  if(len>=sizeof e->key){fseek(archive_file,len,SEEK_CUR);continue;}
  fread(e->key,1,len,archive_file);e->key[len]=0;archive_count++;
 }
 if(archive_count!=n){archive_count=0;return 0;}
 return archive_count>0;
}
static int archive_cmp(const void *a,const void *b){
 const ArchiveEntry *x=a,*y=b;
 return x->bank!=y->bank?x->bank-y->bank:strcmp(x->key,y->key);
}
static const ArchiveEntry *archive_find(const char *key,uint8_t bank){
 ArchiveEntry query={.bank=bank};snprintf(query.key,sizeof query.key,"%s",key);return bsearch(&query,archive_cache,archive_count,sizeof query,archive_cmp);
 return NULL;
}


static FILE *archive_banks[7];
static const char *const bank_names[]={"bg.bin","ev.bin","st.bin","voc.bin","snd.bin","gfx.bin","etc.bin"};
typedef struct {int id;const ArchiveEntry *entry;} ImageRef;
static ImageRef archive_map[4096];
static int archive_map_count;
static int image_cmp(const void *a,const void *b){
 int x=((const ImageRef*)a)->id,y=((const ImageRef*)b)->id;
 return (x>y)-(x<y);
}
static void archive_sd_init(void){
 int ok=archive_open(ARCHIVE_ROOT "archive-index.bin");
 if(archive_file){fclose(archive_file);archive_file=NULL;}
 if(!ok)return;
 qsort(archive_cache,archive_count,sizeof *archive_cache,archive_cmp);
 for(int i=0;i<5;i++){char p[96];snprintf(p,sizeof p,ARCHIVE_ROOT "%s",bank_names[i]);archive_banks[i]=fopen(p,"rb");}
#ifdef FD_FULL
 FILE *f=fopen(ARCHIVE_ROOT "proc-map-r9.txt","r");
#else
 FILE *f=fopen(ARCHIVE_ROOT "proc-map.txt","r");
#endif
 int id,bank;char key[128];archive_map_count=0;
 if(f){
  while(archive_map_count<4096&&fscanf(f,"%d%d%127s",&id,&bank,key)==3){
   if(bank<0||(bank>2&&bank!=5&&bank!=6))continue;
   const ArchiveEntry *entry=archive_find(key,bank);
   if(entry)archive_map[archive_map_count++]=(ImageRef){id,entry};
  }
  fclose(f);
 }
 qsort(archive_map,archive_map_count,sizeof *archive_map,image_cmp);
}
static const ArchiveEntry *archive_for_id(int id){
 ImageRef query={.id=id};
 const ImageRef *r=bsearch(&query,archive_map,archive_map_count,sizeof *archive_map,image_cmp);
 return r?r->entry:NULL;
}
static int archive_png_stream(int id,png_image *im,unsigned char **buf,FILE **streams){
 const ArchiveEntry *e=archive_for_id(id);
 if(!e||(e->bank>2&&e->bank!=5&&e->bank!=6)||!e->size||e->size>33554432||e->off>2147483647)return 0;
 FILE *fp=streams[e->bank];
 if(!fp){
  char path[96];snprintf(path,sizeof path,ARCHIVE_ROOT "%s",bank_names[e->bank]);
  fp=streams[e->bank]=fopen(path,"rb");if(!fp)return 0;
 }
 unsigned char *raw=malloc(e->size);if(!raw)return 0;
 if(fseek(fp,(long)e->off,SEEK_SET)||fread(raw,1,e->size,fp)!=e->size){free(raw);return 0;}
 im->version=PNG_IMAGE_VERSION;
 if(!png_image_begin_read_from_memory(im,raw,e->size)){free(raw);return 0;}
 if(im->width>4096||im->height>4096){png_image_free(im);free(raw);return 0;}im->format=PNG_FORMAT_RGBA;*buf=malloc(PNG_IMAGE_SIZE(*im));
 int ok=*buf&&png_image_finish_read(im,NULL,*buf,0,NULL);png_image_free(im);free(raw);if(!ok){free(*buf);*buf=NULL;}return ok;
}

static int archive_png(int id,png_image *im,unsigned char **buf){
 return archive_png_stream(id,im,buf,archive_banks);
}
typedef struct {int id,bank,ordinal;const ArchiveEntry *entry;} AudioRef;
static AudioRef refs[22000];
static int archive_audio_count;
static int compare_audio(const void *l,const void *r){
 const AudioRef *a=l,*b=r;
 if(a->bank!=b->bank)return a->bank-b->bank;
 if(a->id!=b->id)return (a->id>b->id)-(a->id<b->id);
 return a->ordinal-b->ordinal;
}
static const ArchiveEntry *audio_lookup(int id,int bank){
 int lo=0,hi=archive_audio_count;
 while(lo<hi){
  int mid=lo+(hi-lo)/2;
  if(refs[mid].bank<bank||(refs[mid].bank==bank&&refs[mid].id<id))lo=mid+1;
  else hi=mid;
 }
 if(lo>=archive_audio_count||refs[lo].bank!=bank||refs[lo].id!=id)return NULL;
 return refs[lo].entry;
}
static void archive_audio_init(void){
 archive_audio_count=0;
 FILE *f=fopen(ARCHIVE_ROOT "audio-map.txt","r");if(!f)return;
 char id[32],key[128];int bank;
 while(archive_audio_count<22000&&fscanf(f,"%31s%d%127s",id,&bank,key)==3){
  if(bank!=3&&bank!=4)continue;
  int kind=bank==4&&id[0]=='M'?6:bank==4&&id[0]=='A'?7:bank;
  char *end,*num=id+(id[0]=='S'||kind>=6);long n=strtol(num,&end,10);
  if(num==end||*end||n<0||n>2147483647L)continue;
  const ArchiveEntry *e=archive_find(key,bank);
  if(e){int j=archive_audio_count++;refs[j]=(AudioRef){(int)n,kind,j,e};}
 }
 fclose(f);
 qsort(refs,archive_audio_count,sizeof *refs,compare_audio);
}
static FILE *archive_audio_file(int id,int bank){
 const ArchiveEntry *e=audio_lookup(id,bank);
 if(!e)return NULL;
 FILE *in=archive_banks[e->bank];
  if(!in||!e->size||e->size>33554432||fseek(in,e->off,SEEK_SET))return NULL;
  // Synchronous decode finishes and closes the stream before the next request.
  static unsigned char *data;
  static size_t capacity;
  if(e->size>capacity){
   unsigned char *next=realloc(data,e->size);if(!next)return NULL;
   data=next;capacity=e->size;
  }
  if(fread(data,1,e->size,in)!=e->size)return NULL;
  return fmemopen(data,e->size,"rb");
}
