// Cached coverage masks use 32px fullwidth cells on a 46px baseline grid.
enum { INK_W=792, INK_H=180, STEP_MS=110 };
static unsigned char ink[INK_H][INK_W],edge[INK_H][INK_W],name_edge[36][360];
static unsigned short onset[6][INK_W];
static U text_ms,text_end;
static int text_top,text_bottom;
static uint64_t text_clock;
static void outline(const unsigned char *src,unsigned char *dst,int w,int h){
 memset(dst,0,w*h);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  int v=src[y*w+x];if(!v)continue;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
   if((unsigned)(y+j)>=(unsigned)h||(unsigned)(x+i)>=(unsigned)w)continue;
   unsigned char *q=dst+(y+j)*w+x+i;
   int value=i&&j?v*3/4:v;
   if(value>*q)*q=value;
  }
 }
}
static void prepare_type(void){
 text_ms=text_end=text_clock=text_bottom=0;
 // Each output pixel covers 4x4 thirds of a source pixel.
 for(int y=0;y<INK_H;y++)for(int x=0;x<INK_W;x++){
  int i=x*4/3,j=y*4/3,a=3-x%3,b=3-y%3;
  const unsigned char *s=text_mask+j*1056+i;
  int v=((a*s[0]+(4-a)*s[1])*b+(a*s[1056]+(4-a)*s[1057])*(4-b)+8)/16;
  ink[y][x]=v;
  if(v)text_bottom=y+2;
 }
 if(text_bottom>INK_H)text_bottom=INK_H;
 text_top=583-(text_bottom>125?text_bottom-125:0);
 outline(&ink[0][0],&edge[0][0],INK_W,INK_H);
 outline(name_mask,&name_edge[0][0],360,36);
 int at=0;
 for(int r=0;r<6;r++){
  int first=(r*69+1)/2,last=((r+1)*69+1)/2;
  if(last>INK_H)last=INK_H;
  for(int x=0;x<INK_W;x+=24){
   int visible=0;
   for(int j=first;j<last&&!visible;j++)for(int i=x;i<x+24;i++)if(ink[j][i]){visible=1;break;}
   for(int i=x;i<x+24;i++)onset[r][i]=at;
   if(visible){at+=STEP_MS;text_end=at;}
  }
 }
}
static void type_tick(uint64_t ms,int pause){
 if(pause){text_clock=0;return;}
 if(!text_clock)text_clock=ms;
 if(text_ms>=text_end)return;
 // Show one complete cell per beat. Never catch up after a stalled frame.
 if(!text_ms||ms-text_clock>=(unsigned)(210-opt[SPEED]*2)){
  text_ms+=STEP_MS;
  text_clock=ms;
 }
}
static int finish_line(void){
 if(text_ms>=text_end)return 0;
 text_ms=text_end;return 1;
}
static void letter(U *p,int a,int b,int opacity,int name){
 unsigned char *d=(unsigned char*)p;
 int fg=a*opacity/255,bg=b*opacity/255;
 for(int c=0;c<3;c++){
  int color=name?(c==0?255:c==1?154:132):255;
  d[c]=(d[c]*(255-bg)/255*(255-fg)+color*fg+127)/255;
 }
}
static const U read_text_colors[]={0xffffffff,0xffffc6a0,0xffbaffbc,0xffffdcad,0xffbec5ff};
static void draw_text(U *p,int read,int dx,int dy,int frame_alpha){
 dx=bound_value(dx,-280,1280-286-INK_W);
 dy=bound_value(dy,42-text_top,720-text_top-text_bottom);
 if(frame_alpha)shade(p,frame_alpha);
 for(int y=0;y<36;y++)for(int x=0;x<360;x++)if(name_edge[y][x])
  letter(p+(text_top+dy-42+y)*1280+280+dx+x,name_mask[y*360+x],name_edge[y][x],255,1);
 for(int y=0;y<text_bottom;y++)for(int x=0;x<INK_W;x++){
  if(!edge[y][x])continue;
  int elapsed=(int)text_ms-onset[y*2/69][x];
  if(elapsed<=0)continue;
  U *pixel=p+(text_top+dy+y)*1280+286+dx+x;
  letter(pixel,ink[y][x],edge[y][x],255,0);
  if(read&&opt[READ_COLOR]){
   U tint=read_text_colors[opt[READ_COLOR]/25];
   unsigned char *channels=(unsigned char*)pixel;
   for(int c=0;c<3;c++)channels[c]=channels[c]*(255-ink[y][x]*(255-((tint>>(8*c))&255))/255)/255;
  }
 }
}
