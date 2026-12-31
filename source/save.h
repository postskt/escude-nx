/* Independent engine slots. No native game saves are accessed. */
typedef struct {
 U magic,version,level,page,checksum;
 int music;
 Layer scene[16];
 U vars[4096];
 struct {U id,pc,bp,sp,ret,mid,len,n,stack[2048];} frame[8];
} Snapshot;
static Snapshot snap;
static U save_hash(void){
 U h=2166136261u;
 const unsigned char *data=(const unsigned char*)&snap;
 for(size_t i=0;i<sizeof snap;i++)h=(h^data[i])*16777619u;
 return h;
}
static int save_game(int manual){
 memset(&snap,0,sizeof snap);
 snap.magic=0x31584345;snap.version=1;snap.level=depth;snap.page=pages;snap.music=audio_bgm;
 memcpy(snap.vars,globals,sizeof globals);memcpy(snap.scene,layers,sizeof layers);
 for(U i=0;i<=depth;i++){
  Frame *f=&frames[i];
  snap.frame[i].id=f->id;snap.frame[i].pc=f->pc;snap.frame[i].bp=f->bp;snap.frame[i].sp=f->sp;
  snap.frame[i].ret=f->ret;snap.frame[i].mid=f->mid;snap.frame[i].len=f->len;snap.frame[i].n=f->n;
  memcpy(snap.frame[i].stack,f->s,sizeof f->s);
 }
 snap.checksum=save_hash();
 const char *path=manual?WRITE_ROOT "manual.esv":WRITE_ROOT "auto.esv";
 const char *backup=manual?WRITE_ROOT "manual.bak":WRITE_ROOT "auto.bak";
 FILE *out=fopen(WRITE_ROOT "pending.tmp","wb");if(!out)return 0;
 int ok=fwrite(&snap,1,sizeof snap,out)==sizeof snap;
 if(fclose(out)||!ok)return 0;
 FILE *old=fopen(path,"rb");
 if(old){fclose(old);remove(backup);if(rename(path,backup))return 0;}
 if(rename(WRITE_ROOT "pending.tmp",path)){rename(backup,path);return 0;}
 return 1;
}
static int read_slot(const char *path){
 FILE *in=fopen(path,"rb");if(!in)return 0;
 int ok=fread(&snap,1,sizeof snap,in)==sizeof snap;fclose(in);
 U check=snap.checksum;snap.checksum=0;
 if(!ok||snap.magic!=0x31584345||snap.version!=1||snap.level>=8||!snap.page||check!=save_hash())return 0;
 static Frame old[8];memcpy(old,frames,sizeof old);U prev=depth;
 memset(frames,0,sizeof frames);
 for(depth=0;depth<=snap.level;depth++){
  U i=depth;
  if(!loadscene(snap.frame[i].id))goto fail;
  Frame *f=&frames[i];
  if(f->len!=snap.frame[i].len||f->n!=snap.frame[i].n||snap.frame[i].pc>=f->len||snap.frame[i].bp>2048||snap.frame[i].sp>2048)goto fail;
  f->pc=snap.frame[i].pc;f->bp=snap.frame[i].bp;f->sp=snap.frame[i].sp;f->ret=snap.frame[i].ret;f->mid=snap.frame[i].mid;
  memcpy(f->s,snap.frame[i].stack,sizeof f->s);
 }
 depth=snap.level;
 if(frames[depth].mid>=frames[depth].n)goto fail;
 for(int i=0;i<8;i++)free(old[i].code);
 pages=snap.page;audio_bgm=snap.music;memcpy(globals,snap.vars,sizeof globals);memcpy(layers,snap.scene,sizeof layers);
 audio_event(1,-1);audio_event(0,audio_bgm);return 1;
fail:
 for(int i=0;i<8;i++)free(frames[i].code);
 memcpy(frames,old,sizeof old);depth=prev;return 0;
}
static int read_game(int manual){
 return read_slot(manual?WRITE_ROOT "manual.esv":WRITE_ROOT "auto.esv")||read_slot(manual?WRITE_ROOT "manual.bak":WRITE_ROOT "auto.bak");
}
