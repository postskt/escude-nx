#include <time.h>
typedef struct {U magic,page,guard,lock,date,clock; U thumb[90][160];unsigned char line[68][210];} Card;
static Card cards[10],scratch;
static int files,tab,cell,modal,yes,tool=-1,swapfrom=-1,latest=-1,skipask,checkmark;
static Sprite art[15];
static void file_art(void){
 const char *names[]={"save_bg","load_bg","save_title","load_title","index","parts","sys_help","sys_quit","notice_frame","information","confirm_parts","labels","sys_shadow","sys_back","sys_bg"};
 for(int i=0;i<15;i++){
  if(art[i].rgba)continue;
  char path[120];snprintf(path,sizeof path,ROOT "slots/%s.png",names[i]);
  png_image im={0};im.version=PNG_IMAGE_VERSION;
  if(png_image_begin_read_from_file(&im,path)&&im.width<=1600&&im.height<=1200){
   im.format=PNG_FORMAT_RGBA;unsigned char *b=malloc(PNG_IMAGE_SIZE(im));
   if(b&&png_image_finish_read(&im,NULL,b,0,NULL))art[i]=(Sprite){0,im.width,im.height,b};
   else free(b);
  }
  if(!art[i].rgba)fprintf(logfile,"FILE_UI_MISS %s\n",names[i]);
  png_image_free(&im);
 }
}
static void cardpath(char *s,int n,const char *suffix){snprintf(s,100,WRITE_ROOT "card%03d%s",n+1,suffix);}
static int readcard(int n,Card *c){
 char s[100];cardpath(s,n,".bin");FILE *f=fopen(s,"rb");
 if(!f){char b[100];cardpath(b,n,".bak");if(!rename(b,s))f=fopen(s,"rb");}
 memset(c,0,sizeof *c);if(!f)return 0;
 int ok=fread(c,sizeof *c,1,f)==1&&c->magic==0x534c5431&&c->page&&valid_route(c->page)&&c->guard==route_guard(c->page);
 fclose(f);if(!ok){memset(c,0,sizeof *c);c->lock=1;return -1;}return 1;
}
static int putcard(int n,Card *c){
 char s[100],t[100],b[100];cardpath(s,n,".bin");cardpath(t,n,".tmp");cardpath(b,n,".bak");
 FILE *f=fopen(t,"wb");if(!f)return 0;
 int ok=fwrite(c,sizeof *c,1,f)==1;if(fclose(f)||!ok)return 0;
 FILE *old=fopen(s,"rb");if(old){fclose(old);remove(b);if(rename(s,b))return 0;}
 if(rename(t,s)){rename(b,s);return 0;}remove(b);return 1;
}
static void reload_cards(void){
 memset(cards,0,sizeof cards);
 if(tab==20){cards[0].page=quick(0);cards[1].page=bookmark(0);return;}
 for(int i=0;i<10;i++)readcard(tab*10+i,cards+i);
}
static void file_open(int mode){
 file_art();files=mode;modal=0;tool=swapfrom=-1;bar=panel=-1;auto_mode=0;
 latest=latest_card(0)-1;
 if(latest>=200)latest=-1;
 tab=latest<0?0:latest/10;cell=latest<0?0:latest%10;reload_cards();
}
static int snapshot(int n,int page){
 if(!valid_route(page))return 0;
 Card *c=&scratch;memset(c,0,sizeof *c);
 c->magic=0x534c5431;c->page=page;c->guard=route_guard(page);
 time_t now=time(NULL);struct tm *v=localtime(&now);
 if(v){c->date=(1900+v->tm_year)*10000+(v->tm_mon+1)*100+v->tm_mday;c->clock=v->tm_hour*10000+v->tm_min*100+v->tm_sec;}
 for(int y=0;y<90;y++)for(int x=0;x<160;x++)c->thumb[y][x]=title[y*8*1280+x*8];
 // Reflow the rendered dialogue mask into four short lines.
 int row=0;
 for(int y=0;y<240&&row<4;){
  int a=y;
  while(y<240&&!memchr(text_mask+y*1056,255,1056))y++;
  if(y>=240)break;
  a=y;int w=0;
  while(y<240&&y-a<36){
   int r=1056;while(r&&!text_mask[y*1056+r-1])r--;
   if(!r)break;
   if(r>w)w=r;
   y++;
  }
  for(int x=0;x<w&&row<4;x+=315,row++)
   for(int j=0;j<17&&a+j*3/2<y;j++)for(int i=0;i<210&&x+i*3/2<w;i++)
    c->line[row*17+j][i]=text_mask[(a+j*3/2)*1056+x+i*3/2];
 }
 if(!putcard(n,c))return 0;
 latest=n;latest_card(n+1);has_manual=1;return 1;
}
static void label(U *p,int id,int x,int y){crop(p,art+11,x-360,y-15,0,id*30,720,30,255,0);}
static void history_draw_confirmation(U *p,int yes_selected,int no_more){
 for(int i=0;i<1280*720;i++)p[i]=((p[i]>>1)&0x7f7f7f)|0xff000000;
 if(!art[8].rgba||!art[9].rgba||!art[10].rgba){
  for(int y=180;y<420;y++)
   for(int x=320;x<960;x++)p[y*1280+x]=0xff251f31;
  history_label(p,history_question,history_question_width,640,216);
  return;
 }
 crop(p,art+8,0,0,0,0,1280,417,255,0);
 crop(p,art+9,595,88,0,0,90,90,255,0);
 history_label(p,history_question,history_question_width,640,198);
 for(int j=0;j<2;j++)
  crop(p,art+10,401+j*247,309,(yes_selected==1-j)*234,j*234,234,234,255,0);
 int row=468+no_more*78;
 crop(p,art+10,289,527,0,row,265,78,255,0);
 for(int i=0;i<11;i++)crop(p,art+10,554+i*20,527,485,row,20,78,255,0);
 crop(p,art+10,774,527,485,row,217,78,255,0);
 label(p,10,657,567);
}
static void digits(U *p,int x,int y,U value,int count,int small){
 int w=small?7:12;
 while(count--){crop(p,art+5,x+w*count,y,280+(value%10)*w,small?903:889,w,small?11:14,255,0);value/=10;}
}
static int asking(void){return modal==2||modal==3||modal==4||modal==8||modal==13||modal==14||modal==20;}
static void file_draw(U *p){
 for(int i=0;i<1280*720;i++)p[i]=0xff000000;
 #define CUT(i,x,y,u,v,w,h) crop(p,art+(i),x,y,u,v,w,h,255,0)
 CUT(files-1,0,0,0,0,1280,720);CUT(files+1,5,4,0,0,211,67);
 for(int i=0;i<20;i++)CUT(4,377+i%10*66,2+i/10*39,i%10*65,i/10*114+(tab==i?76:0),65,38);
 CUT(4,1036,41,0,228+(tab==20?76:0),65,38);
 CUT(4,1144,2,files==1?195:325,228,130,38);CUT(4,1144,41,65,228,130,38);
 for(int i=0;i<10;i++){
  int x=12+i%5*252,y=84+i/5*282,n=tab*10+i;
  Card *c=cards+i;
  CUT(5,x,y,(i%2)*250,swapfrom==n?560:i==cell?280:0,250,280);
  digits(p,x+22,y+31,n+1,3,0);
  if(!c->page)continue;
  if(tab==20){label(p,12,x+125,y+150);digits(p,x+110,y+175,c->page,3,0);continue;}
  for(int j=0;j<90;j++)memcpy(p+(y+22+j)*1280+x+70,c->thumb[j],640);
  for(int j=0;j<68;j++)for(int k=0;k<210;k++){
   unsigned char *d=(unsigned char*)&p[(y+122+j)*1280+x+20+k];
   for(int m=0;m<3;m++)d[m]=d[m]*(255-c->line[j][k])/255;
  }
  if(n==latest)CUT(5,x+46,y,196,840,84,29);
  CUT(5,x+84,y+196,325,840,117,14);
  int l=x+83;
  digits(p,l,y+213,c->date/10000,4,1);digits(p,l+35,y+213,c->date/100%100,2,1);digits(p,l+56,y+213,c->date%100,2,1);
  for(int j=0;j<2;j++){CUT(5,l+28+j*21,y+213,350,903,7,11);CUT(5,l+91+j*21,y+213,357,903,7,11);}
  digits(p,l+77,y+213,c->clock/10000,2,1);digits(p,l+98,y+213,c->clock/100%100,2,1);digits(p,l+119,y+213,c->clock%100,2,1);
  for(int j=0;j<3;j++)CUT(5,x+82+j*50,y+228,49*(j+(j==2&&c->lock)),840+32*(i==cell&&tool==j?2:1),49,32);
 }
 CUT(6,22,645,0,0,42,65);label(p,swapfrom>=0?9:files-1,160,680);
 label(p,tool>=0?19:18,555,680);
 CUT(7,849,638,0,0,431,96);
 for(int j=0;j<3;j++)CUT(7,910+j*118,663,j*108,96+(tool==3+j?48:0),108,48);
 if(modal){
  for(int i=0;i<1280*720;i++)p[i]=((p[i]>>1)&0x7f7f7f)|0xff000000;
  CUT(8,0,0,0,0,1280,417);CUT(9,595,88,0,0,90,90);label(p,modal,640,214);
  if(asking()){
   for(int j=0;j<2;j++)CUT(10,401+j*247,309,(yes==1-j)*234,j*234,234,234);
   if(modal==2||modal==4){
    int sy=468+checkmark*78;
    CUT(10,289,527,0,sy,265,78);
    for(int i=0;i<11;i++)CUT(10,554+i*20,527,485,sy,20,78);
    CUT(10,774,527,485,sy,217,78);
    label(p,10,657,567);
   }
  }
 }
 #undef CUT
}
enum {FA=1,FB=2,FX=4,FY=8,FL=16,FR=32,FU=64,FD=128,FP=256,FN=512,FQ=1024,FO=2048};
static int file_input(int k,int page){
 if(!k)return 0;
 int n=tab*10+cell;
 Card *c=cards+cell;
 if(!modal){
  if(k&FB){if(tool>=0||swapfrom>=0)tool=swapfrom=-1;else files=0;return 0;}
  if(k&FO){tool=tool>=3?-1:3;return 0;}
  if(k&FY){tool=tool>=0?-1:(tab<20&&c->page&&swapfrom<0?0:-1);return 0;}
  if(tool>=0){
   int base=tool>=3?3:0;
   if(k&(FL|FR))tool=base+(tool-base+(k&FL?2:1))%3;
   if(!(k&FA))return 0;
   int op=tool;tool=-1;
   if(op==5){files=0;return 0;}
   if(op>=3)modal=op+10;
   else if(op==2){c->lock=!c->lock;if(!putcard(n,c))modal=17;reload_cards();return 0;}
   else if(c->lock)modal=7;
   else if(op==0){swapfrom=n;return 0;}
   else modal=8;
  }else{
   if(k&(FP|FN|FQ)){
    tab=k&FQ?(tab==20?0:20):(tab+(k&FP?1:19))%20;reload_cards();return 0;
   }
   if(k&FX){if(page&&swapfrom<0)files=3-files;return 0;}
   if(k&FL)cell=(cell+9)%10;
   if(k&FR)cell=(cell+1)%10;
   if(k&(FU|FD))cell=(cell+5)%10;
   if(!(k&FA))return 0;
   if(swapfrom>=0)modal=tab==20||c->lock?7:20;
   else if(files==2)modal=c->page?4:11;
   else modal=tab==20||!page?16:c->lock?7:c->page?3:2;
  }
  int overwrite_without_prompt=modal==3&&!opt[OVERWRITE_ASK];
  yes=modal==2||modal==4||overwrite_without_prompt;checkmark=0;
  if(!overwrite_without_prompt&&(!yes||!(skipask&(1<<modal))))return 0;
 }else{
  if(!asking()&&(k&(FA|FB))){
   if(modal==5&&!opt[SAVE_STAY])files=0;
   modal=0;
   return 0;
  }
  if(k&FB){modal=0;return 0;}
  if(!asking())return 0;
  if(k&(FL|FR))yes=!yes;
  if(k&(FU|FD))checkmark=!checkmark;
  if(!(k&FA))return 0;
 }
 int op=modal;modal=0;if(!yes)return 0;
 if(checkmark&&(op==2||op==4))skipask|=1<<op;
 if(op==4){files=0;return c->page;}
 if(op==13||op==14){files=0;return op==13?-1:-2;}
 if(op==8){
  char s[100];cardpath(s,n,".bin");modal=remove(s)?17:15;
  if(modal==15&&latest==n){latest=-1;remove(WRITE_ROOT "newcard.dat");}
 }else if(op==20){
  modal=17;
  if(swapfrom==n)modal=0;
  else if(readcard(swapfrom,&scratch)==1&&!scratch.lock&&putcard(n,&scratch)){
   int ok;
   if(c->page)ok=putcard(swapfrom,c);
   else{char s[100];cardpath(s,swapfrom,".bin");ok=!remove(s);}
   if(!ok){if(c->page)putcard(n,c);}
   else{
    modal=15;
    if(latest==n||latest==swapfrom){latest=latest==n?swapfrom:n;latest_card(latest+1);}
   }
  }
  swapfrom=-1;
 }else{
  modal=snapshot(n,page)?5:6;
  if(modal==5&&!opt[SAVE_INFO]){
   modal=0;
   if(!opt[SAVE_STAY])files=0;
  }
 }
 reload_cards();return 0;
}
