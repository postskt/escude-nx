static unsigned char answers[3][1056*240];
static int answer,selecting,answer_exit;
static Sprite answer_frame;
static int answer_w[3],answer_h[3];
static uint64_t answer_start;
static uint64_t answer_now(void){
#ifdef __SWITCH__
 return armTicksToNs(armGetSystemTick())/1000000ULL;
#else
 return 1000;
#endif
}
static void answer_art(void){
 if(answer_frame.rgba)return;
 file_art();
 png_image im={0};im.version=PNG_IMAGE_VERSION;
 if(png_image_begin_read_from_file(&im,ROOT "menu_frame.png")&&im.width==1038&&im.height==234){
  im.format=PNG_FORMAT_RGBA;
  unsigned char *data=malloc(PNG_IMAGE_SIZE(im));
  if(data&&png_image_finish_read(&im,NULL,data,0,NULL))answer_frame=(Sprite){0,1038,234,data};
  else free(data);
 }
 png_image_free(&im);
 if(!answer_frame.rgba)fprintf(logfile,"CHOICE_FRAME_MISS\n");
}
static int read_answers(void){
 if(!choice_count||choice_count>3)return 0;
 answer_art();
 for(U i=0;i<choice_count;i++){
  if(!read_mask(frames[depth].id,choices[i],answers[i]))return 0;
  int w=0,h=0;
  for(int y=0;y<240;y++)for(int x=0;x<1056;x++)if(answers[i][y*1056+x]){
   if(x>=w)w=x+1;
   h=y+1;
  }
  answer_w[i]=w;answer_h[i]=h;
 }
 answer_exit=answer=0;selecting=1;answer_start=answer_now();return 1;
}
static void draw_answers_at(U *p,int ms){
 memcpy(p,title,1280*720*4);
 int level=bound_value(ms,0,300)*255/300;
 crop(p,art+12,0,0,0,0,1280,720,answer_exit?255-level:level,0);
 for(int i=0;i<(int)choice_count;i++){
  int t=bound_value(ms-i*50,0,300);
  int alpha=(answer_exit?300-t:t)*255/300;
  int offset=(300-t)*(300-t)/900;
  int cx=640+(i%2?1:-1)*(answer_exit?offset-100:offset),cy=192+i*78;
  int row=answer==i?(answer_exit?2:1):0;
  if(answer_frame.rgba)crop(p,&answer_frame,cx-519,cy-39,0,row*78,1038,78,alpha,0);
  else for(int y=cy-28;y<cy+28;y++)for(int x=cx-500;x<cx+500;x++)
   p[y*1280+x]=row?0xff30115b:0xff190f15;
  int w=answer_w[i],h=answer_h[i];
  int scale=h>80?6000/h:75;
  int dw=w*scale/100,dh=h*scale/100;
  for(int y=0;y<dh;y++)for(int x=0;x<dw;x++){
   int a=answers[i][(y*100/scale)*1056+x*100/scale];
   if(a)letter(p+(cy-dh/2+y)*1280+cx-dw/2+x,a,0,alpha,0);
  }
 }
}
static void draw_answers(U *p){
#ifdef __SWITCH__
 draw_answers_at(p,opt[TRANSITIONS]?bound_value(answer_now()-answer_start,0,500):500);
#else
 draw_answers_at(p,500);
#endif
}
