#pragma once
// Each encountered composite stores its part key and branch-qualified page.
typedef struct { unsigned id,key,code,guard; } FdMemory;
static FdMemory memories[1024];
static int memory_count,memory_at,memory_view,memory_clean,memory_replay;
static unsigned memory_guard(unsigned id,unsigned key,unsigned code){
 return 0x46444d31u^id^(key<<16)^code;
}
static int memory_known(unsigned id,unsigned key){
 for(int i=0;i<memory_count;i++)if(memories[i].id==id&&memories[i].key==key)return 1;
 return 0;
}
static void memory_init(void){
 FILE *in=fopen(WRITE_ROOT "fd-gallery-v1.bin","rb");
 if(!in)return;
 FdMemory m;
 while(memory_count<1024&&fread(&m,sizeof m,1,in)==1){
  if(m.id<100000||m.id>=200000||m.key>65535||!valid_route(m.code)||
     m.guard!=memory_guard(m.id,m.key,m.code)||first_part(m.id,m.key)<0||
     memory_known(m.id,m.key))continue;
  memories[memory_count++]=m;
 }
 fclose(in);
}
static void memory_remember(const Layer *l,unsigned code){
 if(!l->visible||!l->alpha||l->id<100000||l->id>=200000||memory_count>=1024||!valid_route(code))return;
 unsigned key=(l->face&255)|((l->variation&255)<<8);
 if(first_part(l->id,key)<0)key=l->face;
 if(key>65535||first_part(l->id,key)<0||memory_known(l->id,key))return;
 FdMemory m={l->id,key,code,memory_guard(l->id,key,code)};
 FILE *out=fopen(WRITE_ROOT "fd-gallery-v1.bin","ab");
 int ok=out&&fwrite(&m,sizeof m,1,out)==1;
 if(out&&fclose(out))ok=0;
 if(!ok)fprintf(logfile,"FD_GALLERY_WRITE_FAIL id=%u\n",m.id);
 memories[memory_count++]=m;
}
static void memory_draw(U *dst,int can_jump){
 int status=0;
 if(memory_count){
  FdMemory m=memories[memory_at];
  Layer l={.id=m.id,.face=m.key&255,.variation=m.key>>8,.x=640,.y=360,.zx=100,.zy=100,.alpha=100,.visible=1};
  status=event_canvas(dst,&l);
 }
 if(status!=1){
  for(int i=0;i<1280*720;i++)dst[i]=0xff140912;
  crop(dst,art+14,0,0,0,0,1280,720,210,0);
  crop(dst,album+2,240,330,0,memory_count?840:800,800,40,255,0);
 }
 if(memory_clean&&status==1)return;
 for(int i=660*1280;i<720*1280;i++)dst[i]=fx_mix(dst[i],0xff100811,195);
 crop(dst,album+2,240,670,0,can_jump&&memory_count?760:880,800,40,255,0);
}
