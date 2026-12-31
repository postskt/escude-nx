static Sprite splash;
static const char *boot_names[]={"logo","caution","caution_copyright"};
static int boot_read(int index){
 free(splash.rgba);splash=(Sprite){0};
 if((unsigned)index>=3)return 0;
 char path[100];snprintf(path,sizeof path,ROOT "boot/%s.png",boot_names[index]);
 png_image im={0};im.version=PNG_IMAGE_VERSION;
 if(png_image_begin_read_from_file(&im,path)&&im.width==1280&&im.height==720){
  im.format=PNG_FORMAT_RGBA;unsigned char *buf=malloc(PNG_IMAGE_SIZE(im));
  if(buf&&png_image_finish_read(&im,NULL,buf,0,NULL))splash=(Sprite){0,1280,720,buf};
  else free(buf);
 }
 png_image_free(&im);fprintf(logfile,"SPLASH %s ok=%d\n",boot_names[index],!!splash.rgba);
 return !!splash.rgba;
}
static void boot_draw(U *dst,U elapsed,U duration){
 U t=elapsed>duration?0:duration-elapsed;if(t>elapsed)t=elapsed;
 if(t>=300){memcpy(dst,splash.rgba,1280*720*4);return;}
 for(int i=0;i<1280*720;i++)dst[i]=0xff000000;
 crop(dst,&splash,0,0,0,0,1280,720,t*255/300,0);
}
