enum { IMAGE_SLOTS=64, IMAGE_BUDGET=128*1024*1024 };
static Sprite recent[IMAGE_SLOTS];
static size_t image_bytes;
static unsigned image_misses;
static unsigned last_use[IMAGE_SLOTS],serial;
static void discard_image(int i){
 Sprite *s=&recent[i];
 last_use[i]=0;
 if(s->rgba){image_bytes-=(size_t)s->w*s->h*4;free(s->rgba);*s=(Sprite){0};}
}
static Sprite *cache_image(int slot,Sprite im){
 discard_image(slot);
 size_t bytes=(size_t)im.w*im.h*4;
 while(image_bytes+bytes>IMAGE_BUDGET){
  int old=-1;
  for(int j=0;j<IMAGE_SLOTS;j++)if(recent[j].rgba&&(old<0||last_use[j]<last_use[old]))old=j;
  if(old<0)break;
  discard_image(old);last_use[old]=0;
 }
 recent[slot]=im;last_use[slot]=++serial;image_bytes+=bytes;image_misses++;
 return recent+slot;
}
static Sprite *media_image(int id){
 if(!id||(id<0&&id>-20000&&!archive_for_id(id)))return NULL;
 int slot=0;
 for(int i=0;i<IMAGE_SLOTS;i++){
  if(recent[i].id==id&&recent[i].rgba){last_use[i]=++serial;return recent+i;}
  if(last_use[i]<last_use[slot])slot=i;
 }
 char path[96];snprintf(path,sizeof path,ROOT "media2/%d.png",id);
 png_image im={0};unsigned char *archive_buf=NULL;
 if(archive_png(id,&im,&archive_buf)){fprintf(logfile,"SD_IMAGE %d %ux%u\n",id,im.width,im.height);return cache_image(slot,(Sprite){id,im.width,im.height,archive_buf});}
 im.version=PNG_IMAGE_VERSION;
 if(!png_image_begin_read_from_file(&im,path))return NULL;
 if(im.width>4096||im.height>4096||(uint64_t)im.width*im.height>(2688ULL*1568)){png_image_free(&im);return NULL;}
 im.format=PNG_FORMAT_RGBA;
 discard_image(slot);last_use[slot]=0;
 unsigned char *b=malloc(PNG_IMAGE_SIZE(im));
 int ok=b&&png_image_finish_read(&im,NULL,b,0,NULL);
 if(ok)cache_image(slot,(Sprite){id,im.width,im.height,b});
 else free(b);
 png_image_free(&im);return ok?recent+slot:NULL;
}
