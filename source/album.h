static Sprite album[3];
static int library_open,track_cursor,current_song=-1;
static void album_art(void){
 const char *names[]={"extra_title","music_disc","labels"};
 for(int i=0;i<3;i++)if(!album[i].rgba){
#ifdef FD_FULL
  if(i==1)continue;
#endif
  char path[100];snprintf(path,sizeof path,ROOT "jukebox/%s.png",names[i]);
  png_image im={0};im.version=PNG_IMAGE_VERSION;
  if(png_image_begin_read_from_file(&im,path)&&im.width<=1200&&im.height<=1024){
   im.format=PNG_FORMAT_RGBA;unsigned char *b=malloc(PNG_IMAGE_SIZE(im));
   if(b&&png_image_finish_read(&im,NULL,b,0,NULL))album[i]=(Sprite){0,im.width,im.height,b};
   else free(b);
  }
  png_image_free(&im);
 }
}
static void album_draw(U *p,U heard){
 for(int i=0;i<1280*720;i++)p[i]=0xff140912;
 crop(p,art+14,0,0,0,0,1280,720,200,0);
 crop(p,album,16,10,0,0,263,67,255,0);
#ifdef FD_FULL
 for(int i=0;i<3;i++)blit(p,-511-i,275,330,1,255);
#else
 crop(p,album+1,89,190,350,0,337,337,255,0);
#endif
 crop(p,album+2,-140,113,0,600,800,40,255,0);
 for(int i=0;i<15;i++){
  int y=42+i*40;
  for(int j=0;j<38;j++)for(int x=545;x<1190;x++){
   U *v=p+(y+j)*1280+x;
   *v=fx_mix(*v,i==track_cursor?0xff41119b:0xff150a12,i==track_cursor?210:165);
   if(i==current_song&&x<551)*v=0xff99ddff;
  }
  if(heard&(1u<<i))crop(p,album+2,555,y,0,i*40,623,40,255,0);
  else{
   crop(p,album+2,555,y,0,i*40,56,40,145,0);
   crop(p,album+2,275,y,0,720,800,40,150,0);
  }
 }
 crop(p,album+2,240,660,0,640,800,40,255,0);
}
