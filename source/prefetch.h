#include <stdatomic.h>
typedef struct {uint16_t sid,mid;int image;U mode;} BgHint;
#ifdef FD_FULL
static BgHint hints[65536];
static int fd_next,fd_limit;
static unsigned fd_requests,fd_cached,fd_completed,fd_late;
#else
static BgHint hints[4096];
#endif
static int nhints,worker_on,request_id;
static Thread bg_thread;
static LEvent bg_event;
static atomic_int job,quit_worker;
static Sprite completed,processed;
static U request_mode;
static int processed_opaque;
static Sprite prepare_filter(Sprite src,U mode){
 Sprite out={0};
 if(!src.rgba||mode!=0x04000000||src.w>1600||src.h>1000)return out;
 unsigned char *pixels=malloc((size_t)src.w*src.h*4);
 if(!pixels)return out;
 int opaque=1;
 for(int y=0;y<src.h;y++){
  const unsigned char *row=src.rgba+y*src.w*4;
  const unsigned char *top=src.rgba+(y>2?y-3:0)*src.w*4;
  const unsigned char *bot=src.rgba+(y+3<src.h?y+3:src.h-1)*src.w*4;
  for(int x=0;x<src.w;x++){
   int l=(x>2?x-3:0)*4,r=(x+3<src.w?x+3:src.w-1)*4;
   unsigned char *d=pixels+4*(y*src.w+x);
   for(int c=0;c<3;c++)d[c]=(4*row[4*x+c]+row[l+c]+row[r+c]+top[4*x+c]+bot[4*x+c])/8;
   d[3]=row[4*x+3];opaque&=d[3]==255;
  }
 }
 processed_opaque=opaque;
 return (Sprite){src.id,src.w,src.h,pixels};
}
static void bg_work(void *unused){
 (void)unused;
 // Never share a seek cursor with the renderer.
 FILE *streams[7]={0};
 for(;;){
  if(!leventWait(&bg_event,UINT64_MAX))continue;
  if(atomic_load(&quit_worker))break;
  // Wakeups alone do not grant ownership of the result buffers.
  int queued=1;
  if(!atomic_compare_exchange_strong(&job,&queued,3))continue;
  int id=request_id;
  char path[128];snprintf(path,sizeof path,ROOT "media2/%d.png",id);
  png_image im={.version=PNG_IMAGE_VERSION};
  Sprite out={.id=id};
  unsigned char *pixels=NULL;
  if(archive_png_stream(id,&im,&pixels,streams)){
   out=(Sprite){id,im.width,im.height,pixels};
  }else if(png_image_begin_read_from_file(&im,path)&&im.width<=4096&&im.height<=4096&&(uint64_t)im.width*im.height<=2688ULL*1568){
   im.format=PNG_FORMAT_RGBA;
   unsigned char *data=malloc(PNG_IMAGE_SIZE(im));
   if(data&&png_image_finish_read(&im,NULL,data,0,NULL))out=(Sprite){id,im.width,im.height,data};
   else free(data);
  }
  png_image_free(&im);
  processed=prepare_filter(out,request_mode);
  completed=out;
  atomic_store(&job,2);
 }
 for(int i=0;i<7;i++)if(streams[i])fclose(streams[i]);
}
static void bg_start(void){
#ifdef FD_FULL
 FILE *fp=fopen(ROOT "fd-plan-r10.bin","rb");
 if(!fp)return;
 nhints=fread(hints,sizeof *hints,sizeof hints/sizeof hints[0],fp);
 fclose(fp);
#else
 FILE *fp=fopen(ROOT "filter-plan.bin","rb");
 if(fp){nhints=fread(hints,sizeof *hints,4096,fp);fclose(fp);}
 else{
  fp=fopen(ROOT "bg-plan.bin","rb");if(!fp)return;
  while(nhints<4096&&fread(&hints[nhints],8,1,fp)==1)nhints++;
  fclose(fp);
 }
#endif
 if(!nhints)return;
 leventInit(&bg_event,false,true);
 Result rc=threadCreate(&bg_thread,bg_work,NULL,NULL,256*1024,0x32,-2);
 if(R_SUCCEEDED(rc)){
  rc=threadStart(&bg_thread);
  if(R_SUCCEEDED(rc))worker_on=1;else threadClose(&bg_thread);
 }
 fprintf(logfile,"PREFETCH_INIT count=%d result=%x\n",nhints,rc);
}
static void bg_collect(void){
 if(!worker_on||atomic_load(&job)!=2)return;
 Sprite s=completed;completed=(Sprite){0};
 if(processed.rgba){
  free(ready_bg.rgba);ready_bg=processed;processed=(Sprite){0};
  ready_mode=request_mode;ready_opaque=processed_opaque;ready_used=0;
  fprintf(logfile,"FILTER_READY %d opaque=%d\n",ready_bg.id,ready_opaque);
 }
 atomic_store(&job,0);
 if(!s.rgba){fprintf(logfile,"PREFETCH_FAIL %d\n",s.id);return;}
 int slot=0;
 for(int j=0;j<IMAGE_SLOTS;j++){
  if(recent[j].id==s.id&&recent[j].rgba){
#ifdef FD_FULL
   fd_late++;
#endif
   free(s.rgba);return;
  }
  if(last_use[j]<last_use[slot])slot=j;
 }
#ifdef FD_FULL
 fd_completed++;
#endif
 cache_image(slot,s);fprintf(logfile,"PREFETCH_READY %d\n",s.id);
}
#ifdef FD_FULL
// The main thread owns this range. The decoder only sees one immutable job.
static void fd_submit(void){
 if(!worker_on||atomic_load(&job))return;
 while(fd_next<fd_limit){
  int id=hints[fd_next++].image;
  if(!archive_for_id(id))continue;
  int found=0;
  for(int j=0;j<IMAGE_SLOTS;j++)if(recent[j].rgba&&recent[j].id==id){found=1;break;}
  if(found){fd_cached++;continue;}
  request_id=id;request_mode=0;fd_requests++;
  atomic_store(&job,1);leventSignal(&bg_event);break;
 }
}
static void bg_plan(unsigned scene,unsigned line){
 if(!worker_on)return;
 int lo=0,hi=nhints;
 while(lo<hi){
  int mid=lo+(hi-lo)/2;
  BgHint h=hints[mid];
  if(h.sid<scene||(h.sid==scene&&h.mid<line))lo=mid+1;else hi=mid;
 }
 fd_next=fd_limit=lo;
 while(fd_limit<nhints&&hints[fd_limit].sid==scene&&hints[fd_limit].mid==line)fd_limit++;
 fd_submit();
}
#else
static void bg_plan(unsigned scene,unsigned line){
 if(!worker_on||atomic_load(&job))return;
 for(int i=0;i<nhints;i++){
  BgHint h=hints[i];
  if(h.sid!=scene||h.mid<=line||h.image>-20000)continue;
  for(int j=0;j<IMAGE_SLOTS;j++)if(recent[j].id==h.image&&recent[j].rgba)return;
  if(ready_bg.rgba&&ready_bg.id==h.image&&ready_mode==h.mode)return;
  fprintf(logfile,"FILTER_REQUEST %d scene=%u line=%u\n",h.image,scene,line);
  request_id=h.image;request_mode=h.mode;atomic_store(&job,1);leventSignal(&bg_event);return;
 }
}
#endif
static void bg_stop(void){
 if(!worker_on)return;
 atomic_store(&quit_worker,1);leventSignal(&bg_event);
 threadWaitForExit(&bg_thread);threadClose(&bg_thread);free(completed.rgba);free(processed.rgba);free(ready_bg.rgba);
}
static int shift_scene(const Layer *view){
 if(!quake_time)return 0;
 int slot=-1;
 for(int j=0;j<16;j++){
  if(!view[j].visible||!view[j].alpha)continue;
  if(duration[j]||!(quake_mask&((1u<<j)|0x20000u))||motion_kind(view[j].id))return 0;
  slot=j+1;
 }
 return slot>0?slot:0;
}
static void shift_copy(U *p,const U *src,int x,int y){
 if(!x&&!y){memcpy(p,src,1280*720*4);return;}
 int w=1280-abs(x);
 for(int j=0;j<720;j++){
  U *row=p+j*1280;
  if((unsigned)(j-y)>=720||w<=0){for(int i=0;i<1280;i++)row[i]=0xff000000;continue;}
  const U *s=src+(j-y)*1280;
  memcpy(row+(x>0?x:0),s+(x<0?-x:0),w*4);
  for(int k=0;k<abs(x);k++)row[(x>0?0:w)+k]=0xff000000;
 }
}

