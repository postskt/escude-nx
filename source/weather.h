static void color_filter(unsigned char *out,const unsigned char *src,U mode){
 int mix=(mode>>29)&7;
 int strength=mix?((mix&1)*128+(mix&2)*32+(mix&4)*8):256;
 int gray=(77*src[0]+150*src[1]+29*src[2])>>8;
 for(int c=0;c<3;c++){
  int v=src[c],k=(mode>>(8*c))&255;
  if(mode&0x01000000)v=gray*k/255;
  if(mode&0x08000000)v=v*k/255;
  else if(mode&0x10000000)v=v<128?2*v*k/255:255-2*(255-v)*(255-k)/255;
  if(mode&0x02000000)v=255-v;
  out[c]=(v*strength+src[c]*(256-strength))>>8;
 }
}
static void draw_rain(U *p,const Rain *r,u64 ms){
 if(!r->id)return;
 for(U i=0;i<r->count;i++){
  U seed=(i+17)*2654435761u;seed^=seed>>16;
  int len=(r->id==1?24:12)*r->scale/100+1;
  int y=(seed%797+(ms*r->speed*(6+seed%5)/1000)%797)%797;
  int x=((seed>>9)%1280+(int)r->skew*y/100+2560)%1280;
  for(int j=0;j<len&&y+j<720;j++){
   int xx=x+(int)r->skew*j/100;if((unsigned)xx>=1280)continue;
   unsigned char *dst=(unsigned char*)(p+(y+j)*1280+xx);
   int a=(int)r->alpha*(j+1)/len;
   for(int c=0;c<3;c++)dst[c]=(dst[c]*(256-a)+((r->color>>(8*c))&255)*a)>>8;
  }
 }
}
