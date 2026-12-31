static unsigned char wipe_mask[1280*720];
static int wipe_active;
static int wipe_load(int pattern,U flags){
 wipe_active=0;
 if(pattern<=0||pattern>99)return 0;
 char path[96];snprintf(path,sizeof path,ROOT "wipe/wipe%02d.png",pattern);
 png_image im={0};im.version=PNG_IMAGE_VERSION;
 if(!png_image_begin_read_from_file(&im,path)||!im.width||!im.height||im.width>2048||im.height>1280){
  png_image_free(&im);fprintf(logfile,"WIPE_MISS %d\n",pattern);return 0;
 }
 im.format=PNG_FORMAT_GRAY;
 unsigned char *data=malloc(PNG_IMAGE_SIZE(im));
 if(data&&png_image_finish_read(&im,NULL,data,0,NULL)){
  for(int y=0;y<720;y++)for(int x=0;x<1280;x++){
   int j=(flags&2?719-y:y)*im.height/720;
   int i=(flags&1?1279-x:x)*im.width/1280;
   int v=data[j*im.width+i];
   wipe_mask[y*1280+x]=(flags&4)?255-v:v;
  }
  wipe_active=pattern;
 }
 free(data);png_image_free(&im);return wipe_active;
}
static void wipe_draw(U *dst,const U *prev,int progress){
 if(!wipe_active){dissolve(dst,prev,progress);return;}
 if(progress>=256)return;
 int threshold=progress*319/256;
 for(int i=0;i<1280*720;i++){
  int w=(threshold-wipe_mask[i])*4;
  if(w<=0){dst[i]=prev[i];continue;}
  if(w>=256)continue;
  U a=prev[i],b=dst[i];
  U rb=(((a&0xff00ff)*(256-w)+(b&0xff00ff)*w)>>8)&0xff00ff;
  U g=(((a&0xff00)*(256-w)+(b&0xff00)*w)>>8)&0xff00;
  dst[i]=0xff000000|rb|g;
 }
}
