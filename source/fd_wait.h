static int fd_wait_se(PadState *pad,U mask,int skip){
 uint64_t begin=music_now(),limit=0;
 for(int i=0;i<8;i++){
  int ch=7+i;
  if(!(mask&(1u<<i))||!ready||!playing[ch]||tracks[ch].loop){mask&=~(1u<<i);continue;}
  uint64_t ms=wave[ch].end_sample_offset/48+500;
  if(ms>limit)limit=ms;
 }
 while(mask&&ready){
  if(!appletMainLoop())return -1;
  padUpdate(pad);audio_tick();music_tick();
  int timeout=music_now()-begin>=limit;
  int cancel=skip||timeout||(padGetButtonsDown(pad)&(HidNpadButton_A|HidNpadButton_B));
  if(timeout)fprintf(logfile,"FD_SE_TIMEOUT mask=%u\n",mask);
  for(int i=0;i<8;i++)if(mask&(1u<<i)){
   int ch=7+i;
   if(cancel||wave[ch].state==AudioDriverWaveBufState_Done||!playing[ch]){
    if(cancel)audio_event(ch,-1);
    mask&=~(1u<<i);
   }
  }
  if(mask)svcSleepThread(4000000);
 }
 return 0;
}
#ifdef FD_FULL
static unsigned char *fd_credit_png(const char *path,int mask,int *length){
 png_image im={0};im.version=PNG_IMAGE_VERSION;
 unsigned char *data=NULL;
 if(png_image_begin_read_from_file(&im,path)&&im.width==1280&&
    (mask?(im.height>720&&im.height<=16000):im.height==720)){
  im.format=mask?PNG_FORMAT_GRAY:PNG_FORMAT_RGBA;
  data=malloc(PNG_IMAGE_SIZE(im));
  if(data&&!png_image_finish_read(&im,NULL,data,0,NULL)){free(data);data=NULL;}
  if(data&&mask)*length=im.height-720;
 }
 png_image_free(&im);return data;
}
static int fd_credit_screen(Framebuffer *fb,PadState *pad){
 int length=0,status=-1;
 U *bg=(U*)fd_credit_png(ROOT "cinema/fd-bg.png",0,NULL);
 unsigned char *fg=fd_credit_png(ROOT "cinema/fd-fg.png",0,NULL);
 unsigned char *staff=fd_credit_png(ROOT "cinema/fd-staff.png",1,&length);
 if(!bg||!fg||!staff)goto done;
 Sprite front={0,1280,720,fg};
 music_play(2,300,100);
 uint64_t start=music_now();
 status=0;
 while(1){
  if(!appletMainLoop()){status=-2;break;}
  U ms=music_now()-start;
  if(ms>=96000||cinema_input(pad,ms))break;
  music_tick();
  int offset=(int)((uint64_t)ms*length/96000);
  U pitch;U *dst=framebufferBegin(fb,&pitch);
  if(pitch==5120){
   memcpy(dst,bg,1280*720*4);
   for(int y=0;y<720;y++){
    unsigned char *row=staff+(offset+y)*1280;
    for(int x=0;x<1280;x++)if(row[x]){
     int at=y*1280+x;dst[at]=fx_mix(dst[at],0xff2c2c2c,row[x]);
    }
   }
   crop(dst,&front,0,0,0,0,1280,720,255,0);
  }
  framebufferEnd(fb);
 }
done:
 free(staff);free(fg);free(bg);
 fprintf(logfile,"FD_CREDITS status=%d\n",status);
 return status;
}
#endif
