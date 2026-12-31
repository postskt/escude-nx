static int has_auto,has_manual;
typedef struct {uint16_t parent,last,next[3];} Route;
#ifdef FD_FULL
#include "fd_routes.h"
static const int fd_order[]={0,1,6,2,3,4,-1,5};
static const int fd_x[]={0,196,403,564,670,815,950,1213,1321};
static int fd_move(int choice,int delta){
 int i=0;while(i<8&&fd_order[i]!=choice)i++;
 do{i=(i+delta+8)%8;}while(fd_order[i]<0||(!fd_order[i]&&!has_auto));
 return fd_order[i];
}
#else
static Route routes[APPEND_NODE];
static int loaded_routes;
static int init_routes(void){
 FILE *f=fopen(ROOT "routes-proc.bin","rb");if(!f)return 0;
 int ok=fread(routes,sizeof routes,1,f)==1;fclose(f);
 if(!ok||routes[0].last!=1085)return 0;
 for(int i=0;i<APPEND_NODE;i++){
  if(i&&(routes[i].parent>=i||routes[routes[i].parent].last>=routes[i].last))return 0;
  for(int j=0;j<3;j++){
   int k=routes[i].next[j];if(k&&(k>=APPEND_NODE||routes[k].parent!=i))return 0;
  }
 }
 return loaded_routes=1;
}
#endif
static int append_available(void){
 FILE *f=fopen(ROOT STRINGIFY_ID(APPEND_SCENE) ".scene","rb");if(!f)return 0;fclose(f);
 return 1;
}
static int valid_route(unsigned code){
#ifdef FD_FULL
 unsigned node=code>>15,page=code&32767;
 return loaded_routes&&node>=4&&node<sizeof(fd_roots)&&page>routes[routes[node].parent].last&&page<=routes[node].last;
#else
 if(code<65536){
  unsigned page=code%2048,branch=code/2048;
  const unsigned maxpage[]={1085,1369,1359,1370};
  return branch<4&&page>0&&page<=maxpage[branch]&&(!branch||page>1085);
 }
 unsigned node=code>>15,page=code&32767;
 if(node==APPEND_NODE)return page>0&&page<=APPEND_END;
 return loaded_routes&&node>=4&&node<APPEND_NODE&&page>routes[routes[node].parent].last&&page<=routes[node].last;
#endif
}
static int route_page(int page,int node){
 if(node==APPEND_NODE)return node*32768+page;
 if(loaded_routes)while(node&&page<=routes[routes[node].parent].last)node=routes[node].parent;
 return node<4?page+node*2048:page+node*32768;
}
static unsigned route_guard(unsigned code){return code<=816?817-code:code<65536?65536-code:2147483647u-code;}
static int replay_choice(int node){
 if(!loaded_routes||!node||node==APPEND_NODE)return -1;
 while(node&&routes[routes[node].parent].last>pages)node=routes[node].parent;
 if(!node)return -1;
 Route r=routes[routes[node].parent];
 if(r.last!=pages)return -1;
 for(int i=0;i<3;i++)if(r.next[i]==node&&choose(i))return advance();
 return -1;
}
static int checked_record(const char *path,int page,int slot){
 FILE *f=fopen(path,page?"wb":"rb");
 if(!f)return 0;
 unsigned n=0;
 if(page){
  int ok=fprintf(f,"STORY1 %d %d\n",page,(int)route_guard(page))>0;
  if(fclose(f)||!ok)return 0;
  return page;
 }
 unsigned check=0;
 int ok=fscanf(f,"STORY1 %u %u",&n,&check)==2;
 fclose(f);return ok&&n>=1&&(slot?n<=200:valid_route(n))&&check==route_guard(n)?(int)n:0;
}

static int progress_file(const char *path,int page){return checked_record(path,page,0);}
static int latest_card(int slot){return checked_record(WRITE_ROOT "newcard.dat",slot,1);}
static int bookmark(int page){return progress_file(WRITE_ROOT "story-progress.dat",page);}
static int autosave(int page){return progress_file(WRITE_ROOT "story-auto.dat",page);}

static void menu_static(U *p,int choice){
 for(int i=0;i<1280*720;i++)p[i]=RGBA8_MAXALPHA(18,16,28);
 blit(p,-510,640,360,1,255);
 for(int i=0;i<3;i++)blit(p,-511-i,658,318,1,255);
 Sprite *atlas=find_sprite(-515);
#ifdef FD_FULL
 for(int i=0;i<8;i++){
  int item=fd_order[i],w=fd_x[i+1]-fd_x[i];
  int row=item<0||(!item&&!has_auto)?0:choice==item?2:1;
  crop(p,atlas,1253-w,118+i*59,fd_x[i],row*58,w,58,255,0);
 }
#else
 const int left[]={0,196,391,498,642,778,1039,1148};
 const int ys[]={151,210,328,387,446,505,564};
 const int map[]={0,1,2,3,4,-1,5};
 for(int i=0;i<7;i++){
  int disabled=map[i]<0||(i==0&&!has_auto);
  int row=disabled&&i!=3&&i!=5?0:(choice==map[i]?2:1);
  int w=left[i+1]-left[i];
  crop(p,atlas,1253-w,ys[i],left[i],row*58,w,58,disabled?110:255,0);
 }
#endif
 blit(p,-516,640,704,1,255);
 }
static void menu_draw(U *p,int choice,U tick,int msg){
 static U *base;
 static int last_choice=-1,last_auto=-1;
 if(!base)base=malloc(1280*720*sizeof(U));
 if(base){
  if(last_choice!=choice||last_auto!=has_auto){
   menu_static(base,choice);last_choice=choice;last_auto=has_auto;
  }
  memcpy(p,base,1280*720*sizeof(U));
 }else menu_static(p,choice);
 Sprite *light=find_sprite(-514);
 for(unsigned i=0;i<32;i++){
  U seed=2654435761u*(i+1);
  int x=(seed>>9)%1240+abs((int)((tick/4+seed)%96)-48);
  int y=725-(int)((tick/(3+i%5)+(seed>>16))%780);
  int opacity=40+abs((int)((tick/2+i*71)%180)-90);
  int big=i%7==0;
  crop(p,light,x,y,big?55:24,0,big?37:30,37,opacity,1);
 }

 if(msg)blit(p,-500-msg,640,630,1,255);
}

