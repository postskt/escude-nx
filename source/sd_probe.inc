{
 int ids[]={67,-17};
 for(int i=0;i<2;i++){
  png_image im={0};unsigned char *buf=NULL;
  if(!archive_png(ids[i],&im,&buf)){fprintf(logfile,"SD_FAIL %d\n",ids[i]);return 1;}
  cache[used++]=(Sprite){ids[i],im.width,im.height,buf};
  fprintf(logfile,"SD_PNG %d %ux%u\n",ids[i],im.width,im.height);
 }
 int z=(128000+cache[0].w-1)/cache[0].w;
 if(z*cache[0].h<72000)z=(72000+cache[0].h-1)/cache[0].h;
 scaled(title,67,640,360,1,255,z,z);
 z=70000/cache[1].h;
 scaled(title,-17,640,370,1,255,z,z);
 audio_init();apply_options();int last=-1;
 u64 t=armGetSystemTick();
 while(appletMainLoop()){
  padUpdate(&pad);u64 press=padGetButtonsDown(&pad);
  if(press&HidNpadButton_Plus)break;
  int sec=armTicksToNs(armGetSystemTick()-t)/1000000000ULL;
  if(press&HidNpadButton_A){t=armGetSystemTick();sec=0;last=-1;}
  if(last!=sec){
   if(sec==0)audio_event(1,1);
   if(sec==2)audio_event(3,65537);
   last=sec;
  }
  audio_tick();U *dst=framebufferBegin(&fb,&pitch);
  if(pitch==5120)memcpy(dst,title,1280*720*4);
  framebufferEnd(&fb);
 }
 audio_close();framebufferClose(&fb);return 0;
}
