#include <math.h>
// Mono 48 kHz approximation of the game's DirectSound presets 1..4.
static short fx_clip(float v){return v>32767?32767:v< -32768?-32768:(short)v;}
static void clip_effect(short *p,long n,unsigned fx){
#ifdef FD_FULL
 // FD sound table is indexed directly. Apply mono chorus before the TV EQ.
 if(fx==5){
  short delay[1024]={0};
  for(long i=0;i<n;i++){
   int d=768+(int)(76.8f*sinf(6.2831853f*1.1f*i/48000.f));
   float echo=delay[(i+1024-d)&1023];
   delay[i&1023]=fx_clip(p[i]+.25f*echo);
   p[i]=fx_clip(.9404763f*p[i]+.0595237f*echo);
  }
 }
 if(fx>=2&&fx<=5){
  static const float freq[]={16000,4344.286f,2828.095f,269.523f};
  static const float db[]={-15,-10.536f,-6.429f,-14.821f};
  float w=6.2831853f*freq[fx-2]/48000.f,gain=powf(10,db[fx-2]/40);
  float a=sinf(w)*sinhf(.34657359f*(fx==4?.96875f:3.f)*w/sinf(w));
  float b=-2*cosf(w),norm=1/(1+a/gain),x1=0,x2=0,y1=0,y2=0;
  for(long i=0;i<n;i++){
   float x=p[i],y=((1+a*gain)*x+b*(x1-y1)+(1-a*gain)*x2-(1-a/gain)*y2)*norm;
   x2=x1;x1=x;y2=y1;y1=y;p[i]=fx_clip(y);
  }
  if(fx==2||fx==5)return;
  int d=fx==3?10900:10329;
  float wet=fx==3?.11905f:.32143f,feedback=fx==3?.0119f:.30357f;
  float *ring=calloc(d,sizeof(float));if(!ring)return;
  for(long i=0;i<n;i++){
   float delayed=ring[i%d];ring[i%d]=p[i]+feedback*delayed;
   p[i]=fx_clip((1-wet)*p[i]+wet*delayed);
  }
  free(ring);fx=4;
 }else if(fx==1)fx=2;
 else return;
#else
 if(!fx||fx>4)return;
 if(fx>=3){
  float w=6.2831853f*(fx==3?16000:4344.286f)/48000;
  float gain=powf(10,(fx==3?-15:-10.536f)/40.f);
  float a=sinf(w)*sinhf(.34657359f*3*w/sinf(w)),b=-2*cosf(w),norm=1/(1+a/gain);
  float x1=0,x2=0,y1=0,y2=0;
  for(long i=0;i<n;i++){
   float x=p[i],y=((1+a*gain)*x+b*(x1-y1)+(1-a*gain)*x2-(1-a/gain)*y2)*norm;
   x2=x1;x1=x;y2=y1;y1=y;p[i]=fx_clip(y);
  }
  if(fx==3)return;
  for(long i=10900;i<n;i++)p[i]=fx_clip(.881f*p[i]+.119f*p[i-10900]);
 }
#endif
 const int delays[]={1559,1867,2053,2381};
 float wet=powf(10,(fx==1?-36.f:fx==2?-23.429f:-38.286f)/20.f);
 float rt=fx==1?1.821f:fx==2?2.018f:1.f;
 float *buf=calloc(4*2400,sizeof(float));if(!buf)return;
 float decay[4];for(int j=0;j<4;j++)decay[j]=powf(.001f,delays[j]/(48000*rt));
 for(long i=0;i<n;i++){
  float sum=0;
  for(int j=0;j<4;j++){
   float *cell=buf+j*2400+i%delays[j];sum+=*cell;*cell=p[i]+*cell*decay[j];
  }
  p[i]=fx_clip(p[i]+wet*.25f*sum);
 }
 free(buf);
}
