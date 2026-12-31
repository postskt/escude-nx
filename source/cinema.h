#include <turbojpeg.h>
static int cinema_input(PadState *pad,U ms){
 padUpdate(pad);audio_tick();
#ifdef SMOKE
 return ms>=1200;
#else
 return !!(padGetButtonsDown(pad)&(HidNpadButton_A|HidNpadButton_B|HidNpadButton_Plus));
#endif
}
#include "fd_wait.h"
static int movie_screen(Framebuffer *fb,PadState *pad){
 FILE *index=fopen(ROOT "cinema/opening.idx","rb"),*stream=fopen(ROOT "cinema/opening.mjpg","rb");
 static U offsets[14401];
 int status=-1,shown=0,last=-1;
 unsigned char *jpg=NULL;U *rgb=NULL;
 tjhandle decoder=NULL;
 if(!index||!stream)goto done;
 int frames=(int)fread(offsets,4,14401,index)-1;
 if(frames<1||offsets[0])goto done;
 decoder=tjInitDecompress();jpg=malloc(2097152);rgb=malloc(960*540*4);
 if(!decoder||!jpg||!rgb)goto done;
 uint64_t start_ms=0;
 for(;;){
  if(!appletMainLoop()){status=-2;break;}
  U ms=start_ms?(U)(music_now()-start_ms):0;
  #if defined(SMOKE) && defined(TEST_END)
  audio_tick();
#else
  if(cinema_input(pad,ms)){status=1;break;}
#endif
  int n=(int)(ms*24ULL/1000);
  if(n>=frames){status=0;break;}
  if(n==last){svcSleepThread(2000000);continue;}
  U size=offsets[n+1]-offsets[n];
  if(!size||size>2097152||fseek(stream,offsets[n],SEEK_SET)||fread(jpg,1,size,stream)!=size)break;
  int w,h,sub,cs;
  if(tjDecompressHeader3(decoder,jpg,size,&w,&h,&sub,&cs)||w!=960||h!=540)break;
  if(tjDecompress2(decoder,jpg,size,(unsigned char*)rgb,960,0,540,TJPF_RGBA,TJFLAG_FASTDCT|TJFLAG_FASTUPSAMPLE))break;
  if(!start_ms){music_play(9000,0,100);start_ms=music_now();}
  U pitch;U *dst=framebufferBegin(fb,&pitch);
  if(pitch==5120)for(int y=0;y<720;y++)for(int x=0;x<1280;x++)dst[y*1280+x]=rgb[y*3/4*960+x*3/4];
  framebufferEnd(fb);last=n;shown++;
 }
done:
 if(index)fclose(index);
 if(stream)fclose(stream);
 if(decoder)tjDestroy(decoder);
 free(jpg);free(rgb);
 fprintf(logfile,"MOVIE status=%d frames=%d last=%d\n",status,shown,last);
 return status;
}
static int credit_screen(Framebuffer *fb,PadState *pad,int number){
#ifdef FD_FULL
 return fd_credit_screen(fb,pad);
#else
 png_image im={0};im.version=PNG_IMAGE_VERSION;
 if(!png_image_begin_read_from_file(&im,ROOT "cinema/credits.png"))return -1;
 if(im.width!=536||im.height>32012){png_image_free(&im);return -1;}
 im.format=PNG_FORMAT_GRAY;int h=im.height;
 unsigned char *mask=malloc(PNG_IMAGE_SIZE(im));
 if(!mask||!png_image_finish_read(&im,NULL,mask,0,NULL)){free(mask);png_image_free(&im);return -1;}
 png_image_free(&im);
 U *back=calloc(1280*720,4);
 if(!back){free(mask);return -1;}
 memset(&im,0,sizeof im);im.version=PNG_IMAGE_VERSION;
 if(png_image_begin_read_from_file(&im,ROOT "cinema/back.png")&&im.width==1280&&im.height==720){
  im.format=PNG_FORMAT_RGBA;png_image_finish_read(&im,NULL,back,0,NULL);
 }
 png_image_free(&im);
 music_play(number==1?3:15,300,100);
 uint64_t stamp=music_now();int status=0;
 for(;;){
  if(!appletMainLoop()){status=-2;break;}
  U ms=music_now()-stamp;
  if(cinema_input(pad,ms)){status=1;break;}
  if(ms>=96000)break;
  int top=746-(int)((uint64_t)(h+330)*ms/96000);
  U pitch;U *dst=framebufferBegin(fb,&pitch);
  if(pitch==5120){
   memcpy(dst,back,1280*720*4);
   for(int y=0;y<720;y++)if((unsigned)(y-top)<(U)h)for(int x=0;x<536;x++){
    int a=mask[(y-top)*536+x];if(a)dst[y*1280+x+743]=fx_mix(dst[y*1280+x+743],0xffffffff,a);
   }
  }
  framebufferEnd(fb);
 }
 free(mask);free(back);fprintf(logfile,"CREDITS variant=%d status=%d\n",number,status);return status;
#endif
}
