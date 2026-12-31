#include "gesture.h"
#define KEY(b) HidNpadButton_##b
static u64 touch_confirm(int x,int y,int *accept,int history_mode){
 if(y>=535&&y<616&&x>=480&&x<810)return history_mode?KEY(X):KEY(Up);
 if(y>=315&&y<=528&&(abs(x-520)<=105||abs(x-768)<=105)){
  *accept=x<640;return KEY(A);
 }
 return 0;
}
static u64 touch_config(int x,int y){
 adjusting=0;
 if(x>=1110&&y>=640)return KEY(B);
 if(reset_prompt)return abs(y-340)<45&&abs(x-640)<300?KEY(A):0;
 const int tabs[]={395,514,662,797,972,1135,1280};
 if(y<70){
  for(int i=0;i<6;i++)if(x>=tabs[i]&&x<tabs[i+1]){stop_audition();section=i;item=0;ui_sound(SYS_CURSOR);break;}
  return 0;
 }
 if(section==5)return abs(y-340)<45&&abs(x-640)<300?KEY(A):0;
 if(section==3){
  if(x<27||x>=1255||y<83)return 0;
  int i=(x-27)/307+4*((y-83)/184);
  if(i>=10)return 0;
  item=i;x=(x-27)%307;y=(y-83)%184;
  if(y>=16&&y<74&&x>=192)return x<240?KEY(X):KEY(A);
  if(y>=110&&y<170&&x>=14&&x<236)return x<125?KEY(Minus):KEY(Plus);
  return 0;
 }
 const int tx[]={0,0,1,1,2,0,2,2,1},ty[]={0,1,1,2,1,2,2,0,0};
 for(int i=0;i<rows[section];i++){
  if(section==1&&i>=6){
   if(abs(y-519)<30&&abs(x-125-(i-6)*251)<122){item=i;return KEY(A);}
   continue;
  }
  int cx=section==4?865:212+425*(section?i%3:tx[i]);
  int cy=section==4?163+i*98:section?175+125*(i/3):286+125*ty[i];
  if(abs(y-cy)>36||abs(x-cx)>160)continue;
  item=i;
  if(config_option(section,item)==READ_COLOR){
   opt[READ_COLOR]=25*bound_value((x-cx+138)/57,0,4);apply_options();return 0;
  }
  return x<cx?KEY(Left):KEY(Right);
 }
 return 0;
}
static u64 touch_files(int x,int y){
 if(modal)return asking()?touch_confirm(x,y,&yes,0):KEY(A);
 if(y>=650&&x>=1140)return KEY(B);
 if(y<80){
  if(x>=1144)return y<41?KEY(X):x<1209?KEY(L):KEY(R);
  int page=x>=377&&x<1036?(x-377)/66+(y>=41?10:0):x>=1036&&x<1101&&y>=41?20:-1;
  if(page>=0){tool=-1;tab=page;reload_cards();}
  return 0;
 }
 if(x>=12&&x<1272&&y>=84&&y<648){
  cell=(x-12)/252+5*((y-84)/282);tool=-1;
  int u=(x-12)%252-82,v=(y-84)%282;
  if(v>=223&&v<266&&u>=0&&u<150&&tab<20&&cards[cell].page&&swapfrom<0)tool=u/50;
  return KEY(A);
 }
 return 0;
}
static u64 touch_action(Gesture g,int menu,int *choice,int cursor,int reviewing,int review_target,int *accept){
 int x=g.x,y=g.y;
#ifdef FD_FULL
 if(library_open&&memory_view){
  if(g.kind==SW_LEFT)return KEY(Right);
  if(g.kind==SW_RIGHT)return KEY(Left);
  if(g.kind!=TAP)return 0;
  if(y>=660&&!memory_clean)return x<460?KEY(Left):x<630?KEY(Right):x<830?KEY(A):x<995?KEY(Y):KEY(B);
  return KEY(A);
 }
 if(library_open&&g.kind==TAP&&y>=646&&x<640)return KEY(X);
#endif
 if(g.kind!=TAP){
  if(reviewing&&!review_target)return g.kind==SW_UP?KEY(Down):g.kind==SW_DOWN?KEY(Up):KEY(B);
  if(config_open)adjusting=0;
  if(files||config_open||library_open)return g.kind==SW_LEFT?KEY(B):0;
  if(menu||selecting||reviewing||cursor<0)return 0;
  if(panel>=0||bar>=0)return KEY(B);
  return g.kind==SW_RIGHT?KEY(ZR):g.kind==SW_UP?KEY(ZL):g.kind==SW_DOWN?KEY(X):KEY(Y);
 }
 if(reviewing){
  if(review_target)return touch_confirm(x,y,accept,1);
  if(y>=650)return KEY(B);
  if(y>=42&&x>=94&&x<1186){
   int at=review_top+(y-42)/207;
   if(at<=cursor){review_select(at,cursor);return x<285?KEY(Y):KEY(A);}
  }
  return 0;
 }
 if(library_open){
  if(y>=646)return KEY(B);
  if(x>=545&&x<1190&&y>=42&&y<642){track_cursor=(y-42)/40;return KEY(A);}
  return 0;
 }
 if(selecting){
  if(!answer_exit&&x>=121&&x<1159&&y>=153&&(y-153)/78<(int)choice_count){
   answer=(y-153)/78;return KEY(A);
  }
  return 0;
 }
 if(config_open)return touch_config(x,y);
 if(files)return touch_files(x,y);
 if(menu){
#ifdef FD_FULL
  for(int i=0;i<8;i++)if(y>=118+i*59&&y<176+i*59&&x>=1253-(fd_x[i+1]-fd_x[i])-12&&x<1266){
   if(fd_order[i]<0||(!fd_order[i]&&!has_auto))return 0;
   *choice=fd_order[i];return KEY(A);
  }
#else
  const int ys[]={151,210,328,387,446,564},width[]={196,195,103,144,136,109};
  for(int i=0;i<6;i++)if(y>=ys[i]&&y<ys[i]+58&&x>=1253-width[i]-12&&x<1266){
   if(!i&&!has_auto)return 0;
   *choice=i;return KEY(A);
  }
#endif
  return 0;
 }
 if(cursor<0)return 0;
 if(panel>=0){
  const int cx[]={159,191,179,209,190,209,190,212},cy[]={118,166,214,265,497,547,595,645};
  for(int i=0;i<8;i++)if(abs(x-cx[i])<=99&&abs(y-cy[i])<=22){
   if(i==3&&!has_quick)return 0;
   panel=i;return KEY(A);
  }
  return KEY(B);
 }
 if(bar>=0){
  if(y>=672)for(int i=0;i<16;i++){
   int left=i==0?279:i<3?408+40*i:620+(i-3)*49;
   if(x>=left&&x<left+40){bar=i;return KEY(A);}
  }
  return KEY(B);
 }
 if(locked)return KEY(ZL);
 if(auto_mode){auto_mode=0;return 0;}
 return KEY(A);
}
#undef KEY
