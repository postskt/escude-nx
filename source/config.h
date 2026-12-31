#include "config_controls.h"
static uint64_t swap_buttons(uint64_t k,uint64_t a,uint64_t b){
 return (k&~(a|b))|((k&a)?b:0)|((k&b)?a:0);
}
static int config_open,section,item,reset_prompt,config_error;
#include "config_extra_labels.h"
static const int text_options[]={OPACITY,SPEED,AUTO_SPEED,SKIP_SPEED,KEEP_AUTO,KEEP_SKIP,SKIP_UNREAD,READ_COLOR,ALT_OPACITY};
static const int system_options[]={TRANSITIONS,SAVE_STAY,MOTION,SAVE_INFO,ALT_MODE,AUTO_FRAME,SAVE_ASK,LOAD_ASK,OVERWRITE_ASK,HISTORY_ASK,RESET_ASK};
static const int sound_options[]={MASTER,MUSIC,BGV_GAIN,AMBIENT,HSE_GAIN,SCENE_SE,UI_SE,CV,CUT_VOICE};
static const int shortcut_options[]={SWAP_LR,SWAP_XY,SWAP_Z,B_MENU};
static const int rows[]={9,11,9,10,4,1};
#include "role_help.h"
#include "config_nav.h"
#include "config_hints.h"
static Sprite widgets[8];
static int audition;
static void stop_audition(void){
 if(audition)audio_event(3,-1);
 audition=0;
}
static void role_input(int k){
 int row=item/4,col=item%4;
 if(k&(FL|FR|FU|FD)){
  int cols=row==2?2:4;
  if(k&(FL|FR))item=row*4+(col+cols+(k&FL?-1:1))%cols;
  else {row=(row+(k&FU?2:1))%3;item=row*4+col%(row==2?2:4);}
  stop_audition();ui_sound(SYS_CURSOR);return;
 }
 if(k&FA){audio_event(3,voice_samples[item]);audition=1;return;}
 if(k&FX)opt[ROLE_MUTE+item]=!opt[ROLE_MUTE+item]*100;
 else if(k&(FO|FQ)){
  int *v=opt+ROLE_GAIN+item;
  *v+=k&FO?5:-5;
  if(*v<0)*v=0;
  if(*v>100)*v=100;
 }else return;
#ifdef __SWITCH__
 refresh_mix();
#endif
 ui_sound(SYS_CLICK);
}
static void draw_roles(U *p){
 for(int i=0;i<10;i++){
  int x=27+307*(i%4),y=83+184*(i/4),mute=opt[ROLE_MUTE+i],v=opt[ROLE_GAIN+i];
  int focus=item==i&&adjusting?48:0;
  Sprite *s=widgets+2;
  if(widgets[5].rgba)crop(p,widgets+5,x,y,mute?0:302,i*182,302,182,255,0);
  else crop(p,s,x+130,y+20,(i+1)%10*19,144,19,25,255,0);
  crop(p,s,x+192,y+20,mute?240:192,focus,48,48,255,0);
  crop(p,s,x+240,y+20,96,focus,48,48,255,0);
  crop(p,s,x+19,y+115,0,focus,48,48,255,0);
  crop(p,s,x+183,y+115,48,focus,48,48,255,0);
  crop(p,s,x+64,y+132,0,170,126,31,255,0);
  crop(p,s,x+64,y+132,0,208,v+12,31,255,0);
  crop(p,s,x+60+v,y+110,126,169,32,34,255,0);
  if(item==i)for(int a=0;a<3;a++)for(int b=8;b<294;b++){
   U color=adjusting?0xff54caff:0xffdbbbff;
   p[(y+5+a)*1280+x+b]=color;p[(y+174-a)*1280+x+b]=color;
  }
  for(int j=0,t=v;j==0||t;j++,t/=10)crop(p,s,x+271-j*19,y+118,t%10*19,144,19,25,255,0);
 }
}
static void apply_options(void){
 animate=opt[TRANSITIONS];voice_level=opt[CV];
 skipask=(opt[SAVE_ASK]?0:4)|(opt[LOAD_ASK]?0:16);
#ifdef __SWITCH__
 refresh_mix();
#endif
}
static void open_config(void){
 static const char *names[]={"index","title","parts","button","labels","frame_voice","frame_text","frame_sound"};
 file_art();
 for(int i=0;i<8;i++)if(!widgets[i].rgba){
  char path[96];snprintf(path,sizeof path,ROOT "config/%s.png",names[i]);
  png_image im={0};im.version=PNG_IMAGE_VERSION;
  if(png_image_begin_read_from_file(&im,path)&&(i==5?(im.width==604&&im.height==1820):(im.width<=1800&&im.height<=1200))){
   im.format=PNG_FORMAT_RGBA;unsigned char *b=malloc(PNG_IMAGE_SIZE(im));
   if(b&&png_image_finish_read(&im,NULL,b,0,NULL))widgets[i]=(Sprite){0,im.width,im.height,b};
   else free(b);
  }
  png_image_free(&im);
  if(!widgets[i].rgba)fprintf(logfile,"CONFIG_MISS %s\n",path);
 }
 opt[SAVE_ASK]=(skipask&4)?0:100;opt[LOAD_ASK]=(skipask&16)?0:100;
 adjusting=0;bar=panel=-1;auto_mode=section=item=reset_prompt=config_error=0;config_open=1;
}
static int config_option(int tab,int row){
 if(tab==0)return text_options[row];
 if(tab==1)return system_options[row];
 return tab==2?sound_options[row]:shortcut_options[row];
}
static int is_switch(int n){return (n>=4&&n<=7)||n==12||n==HISTORY_ASK||n==KEEP_AUTO||n==KEEP_SKIP||n==SKIP_UNREAD||n==SAVE_STAY||n==OVERWRITE_ASK||(n>=SAVE_INFO&&n<=AUTO_FRAME);}
static void config_input(int k){
 if(!k)return;
 if(reset_prompt||(section==5&&!opt[RESET_ASK]&&(k&FA))){
  if(k&FA){int init[]=INITIAL_OPTIONS;memcpy(opt,init,sizeof init);apply_options();reset_prompt=0;ui_sound(SYS_YES);}
  else if(k&FB){reset_prompt=0;ui_sound(SYS_NO);}
  return;
 }
 if(k&(FB|FP|FN))stop_audition();
 if(k&FB){
  config_error=!option_save();config_open=config_error;ui_sound(config_error?SYS_NOTICE:SYS_CLICK);return;
 }
 if(k&(FP|FN)){section=(section+(k&FP?1:5))%6;item=0;ui_sound(SYS_CURSOR);return;}
 if(section==3){role_input(k);return;}
 if(section==5){if(k&FA){reset_prompt=1;ui_sound(SYS_CHECK);}return;}
 if(!rows[section])return;
 if(k&(FU|FD)){item=(item+rows[section]+(k&FU?-1:1))%rows[section];ui_sound(SYS_CURSOR);return;}
 int n=config_option(section,item);
 if(is_switch(n)&&(k&(FL|FR|FA)))opt[n]=k&FA?100-opt[n]:k&FR?100:0;
 else if(!is_switch(n)&&(k&(FL|FR))){
  int step=n==READ_COLOR?25:5;
  opt[n]+=k&FR?step:-step;
  if(opt[n]<0)opt[n]=0;
  if(opt[n]>100)opt[n]=100;
 }else return;
 if(n==ALT_MODE)opt[AUTO_FRAME]=0;
 apply_options();ui_sound(SYS_CLICK);
}
#include "config_pad.h"
static void option_label(U *p,int n,int x,int y){crop(p,widgets+4,x-550,y-22,0,n*44,1100,44,255,0);}
static void config_grid_label(U *p,int n,int x,int y){
 const unsigned char *mask=NULL;
 int width=0;
 switch(n){
 case AUTO_FRAME:mask=ctrl_AUTO_FRAME;width=400;break;
 case HSE_GAIN:mask=ctrl_HSE_GAIN;width=400;break;
 case BGV_GAIN:mask=ctrl_BGV_GAIN;width=400;break;
 case MASTER:mask=ctrl_MASTER;width=400;break;
 case AMBIENT:mask=ctrl_AMBIENT;width=400;break;
 case ALT_OPACITY:mask=ctrl_ALT_OPACITY;width=400;break;
 case SAVE_INFO:mask=ctrl_SAVE_INFO;width=400;break;
 case SWAP_LR:mask=ctrl_SWAP_LR;width=400;break;
 case SWAP_XY:mask=ctrl_SWAP_XY;width=400;break;
 case B_MENU:mask=ctrl_B_MENU;width=400;break;
 case ALT_MODE:mask=ctrl_ALT_MODE;width=400;break;
 case SWAP_Z:mask=ctrl_SWAP_Z;width=400;break;
 case RESET_ASK:mask=ctrl_RESET_ASK;width=400;break;

 case HISTORY_ASK:mask=history_setting;width=history_setting_width;break;
 case KEEP_AUTO:mask=keep_auto_label;width=keep_auto_label_width;break;
 case KEEP_SKIP:mask=keep_skip_label;width=keep_skip_label_width;break;
 case SKIP_UNREAD:mask=skip_unread_label;width=skip_unread_label_width;break;
 case READ_COLOR:mask=read_color_label;width=read_color_label_width;break;
 case SAVE_STAY:mask=ctrl_SAVE_STAY;width=400;break;
 case OVERWRITE_ASK:mask=overwrite_label;width=overwrite_label_width;break;
 }
 if(mask)history_label(p,mask,width,x,y-16);
 else option_label(p,n,x,y);
}
static void config_widget(U *p,int n,int x,int y,int focus){
 if(is_switch(n)){
  for(int j=0;j<2;j++)crop(p,widgets+3,x-151+j*154,y-27,j*148,(!!opt[n]==j)?108:0,148,54,255,0);
 }else if(n==READ_COLOR){
  int left=x-138;
  for(int j=0;j<5;j++){
   U color=read_text_colors[j];
   for(int row=y-18;row<y+18;row++)for(int col=left+j*57;col<left+j*57+47;col++)
    p[row*1280+col]=color;
   if(opt[n]/25==j)
    for(int col=left+j*57;col<left+j*57+47;col++)p[(y+21)*1280+col]=0xffffffff;
  }
 }else{
  Sprite *s=widgets+2;
  crop(p,s,x-138,y-24,0,focus?48:0,48,48,255,0);
  crop(p,s,x+57,y-24,48,focus?48:0,48,48,255,0);
  crop(p,s,x-83,y-7,0,170,126,31,255,0);
  crop(p,s,x-83,y-7,0,208,opt[n]+12,31,255,0);
  crop(p,s,x-87+opt[n],y-23,126,169,32,34,255,0);
  for(int j=0,v=opt[n];j==0||v;j++,v/=10)
   crop(p,s,x+154-j*19,y-13,v%10*19,144,19,25,255,0);
 }
}
static void config_draw(U *p){
 for(int i=0;i<1280*720;i++)p[i]=0xff000000;
 crop(p,art+14,0,0,0,0,1280,720,230,0);
 crop(p,widgets+1,10,5,0,0,278,67,255,0);
 crop(p,widgets,346,0,0,0,934,113,255,0);
 const int left[]={0,105,239,360,521,670,785};
 for(int i=0;i<6;i++){
  int x=395+left[i]+i*14;
  crop(p,widgets,x,7,left[i],i==section?209:113,left[i+1]-left[i],48,255,0);
 }
 if(section==3)draw_roles(p);
 if(section==0&&widgets[6].rgba){
  crop(p,widgets+6,0,75,0,0,1280,133,255,0);
  for(int j=0;j<2;j++){
   int x=20+629*j;
   crop(p,widgets+6,x,103,20,563,612,92,opt[j?ALT_OPACITY:OPACITY]*255/100,0);
   history_label(p,j?preview_alt:preview_main,192,x+306,133);
  }
 }
 else if(section==0){
  for(int y=100;y<186;y++)for(int x=110;x<1170;x++){
   unsigned char *c=(unsigned char*)&p[y*1280+x];
   for(int j=0;j<3;j++)c[j]=c[j]*(100-opt[OPACITY])/100;
  }
  option_label(p,21,640,143);
 }
 for(int i=0;i<rows[section]&&section<3;i++){
  int n=config_option(section,i),x=385,y=240+i*94;
  {
   int col=section==0?text_x[i]:i%3;
   int row=section==0?text_y[i]:i/3;

   x=212+col*425;
   y=(section==0?286:175)+row*125;
   if(section==1&&i>=6){
    x=125+(i-6)*251;
    int sy=511;
    for(int yy=sy-3;yy<sy+20;yy++)for(int xx=x-111;xx<x-82;xx++)
     p[yy*1280+xx]=opt[n]?0xff251576:0xff282628;
    if(opt[n])crop(p,widgets+2,x-110,sy,186,i==item?188:169,27,17,255,0);
    if(i==item)crop(p,widgets+2,x-114,sy-34,126,169,32,34,255,0);
    config_grid_label(p,n,x+15,sy+8);
    continue;
   }
   if(section!=2||!widgets[7].rgba)crop(p,widgets,x-194,y-34,0,41,388,22,i==item?255:115,0);
   if(i==item)crop(p,widgets+2,x-191,y-51,126,169,32,34,255,0);
   if(section==2&&widgets[7].rgba)
    crop(p,widgets+7,col*425,y-87,col*425,row*119,425,66,255,0);
   else config_grid_label(p,n,x,y-52);
   config_widget(p,n,x,y,i==item&&(adjusting||is_switch(n)));
  }
 }
 if(section==1){
  history_label(p,ctrl_SYSTEM_HELP,400,640,399);
  crop(p,widgets,170,427,0,41,934,22,255,0);
 }
 if(section==4){
  for(int i=0;i<4;i++){
   int y=163+i*98;
   if(i==item)crop(p,widgets+2,139,y-17,126,169,32,34,255,0);
   config_grid_label(p,shortcut_options[i],420,y);
   config_widget(p,shortcut_options[i],865,y,i==item);
   crop(p,widgets,159,y+23,0,41,934,22,i==item?255:100,0);
  }
  history_label(p,ctrl_SHORT_HELP,400,640,565);
 }
 if(section==5)option_label(p,reset_prompt?15:23,640,340);
 if(config_error)option_label(p,20,640,606);
 
 crop(p,art+6,22,645,0,0,42,65,255,0);history_label(p,adjusting?edit_hint:section==3?voice_hint:nav_hint,992,565,661);
 crop(p,art+13,1150,651,0,0,102,48,255,0);
}
