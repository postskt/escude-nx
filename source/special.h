#include <math.h>
static U fx_source[1280*720];
static U fx_mix(U a,U b,int w){
 U rb=(((a&0xff00ff)*(256-w)+(b&0xff00ff)*w)>>8)&0xff00ff;
 U g=(((a&0xff00)*(256-w)+(b&0xff00)*w)>>8)&0xff00;
 return 0xff000000|rb|g;
}
static void special_draw(U *out,const U *old,int pattern,int t){
 if(t>=256)return;
 if(t<=0){memcpy(out,old,sizeof fx_source);return;}
 if(pattern>=-1||pattern<-18){dissolve(out,old,t);return;}
 memcpy(fx_source,out,sizeof fx_source);
 int k=-pattern,peak=t<128?t:256-t,step=1+peak/5;
 double theta=peak*0.012,co=cos(theta),si=sin(theta);
 for(int y=0;y<720;y++){
  int wave=(int)(sin(y*.075+t*.06)*peak*.5);
  for(int x=0;x<1280;x++){
   int i=y*1280+x,u=x,v=y,w=t,dx=x-640,dy=y-360;
   U seed=(x/32u+y/32u*41u)*2654435761u;
   switch(k){
    case 2:u=x/step*step;v=y/step*step;break;
    case 3:v=y/step*step;u+=((int)(seed>>24)-128)*peak/130;break;
    case 4:w=(int)(seed>>24)<t?256:0;break;
    case 5:w=(((U)i*2654435761u)>>24)<(U)t?256:0;break;
    case 6:u+=((y/24)&1?1:-1)*peak*4;break;
    case 7:{
     int off=peak/10;
     int a=y*1280+bound_value(x-off,0,1279),b=y*1280+bound_value(x+off,0,1279);
     out[i]=fx_mix(fx_mix(old[a],old[b],128),fx_mix(fx_source[a],fx_source[b],128),t);continue;
    }
    case 8:u+=wave;break;
    case 9:u=640+(int)(co*dx-si*dy);v=360+(int)(si*dx+co*dy);break;
    case 10:w=dx*dx+dy*dy+(int)(seed>>24)*140<t*2300?256:0;break;
    case 11:case 14:u=640+dx*128/(129-peak);w=t<128?0:256;break;
    case 15:v=360+dy*128/(129-peak);w=t<128?0:256;break;
    case 12:case 13:{
     double z=k==12?1+peak*.012:1-peak*.006;
     u=640+(int)((co*dx-si*dy)*z);v=360+(int)((si*dx+co*dy)*z);break;
    }
    case 16:case 17:u=x+(k==16?1:-1)*5*t;w=(unsigned)u>=1280?256:0;u=(u+1280)%1280;break;
    case 18:u=x+(x<640?1:-1)*t*640/256;if((x<640)!=(u<640)){u=x;w=256;}else w=0;break;
   }
   if((unsigned)u>=1280||(unsigned)v>=720)out[i]=(k==11||k==14||k==15)?0xff000000:fx_source[i];
   else out[i]=fx_mix(old[v*1280+u],fx_source[v*1280+u],w);
  }
 }
}

/* Normalized easing families selected by the low two bytes of PROC 50 argument 2. */
static double bounce_out(double x){
 if(x<1/2.75)return 7.5625*x*x;
 if(x<2/2.75){x-=1.5/2.75;return 7.5625*x*x+.75;}
 if(x<2.5/2.75){x-=2.25/2.75;return 7.5625*x*x+.9375;}
 x-=2.625/2.75;return 7.5625*x*x+.984375;
}
static double ease_in_curve(int family,double x){
 if(x<=0||x>=1)return x;
 switch(family){
 case 1:return x*x;
 case 2:return exp2(10*(x-1));
 case 3:return 1-sqrt(1-x*x);
 case 4:return 1-cos(1.57079632679*x);
 case 5:return x*x*(2.70158*x-1.70158);
 case 6:return 1-bounce_out(1-x);
 case 7:return -exp2(10*(x-1))*sin((10*x-10.75)*2.09439510239);
 default:return x;
 }
}
static int transition_weight(U ms,U total,U flags){
 if(!total||ms>=total)return 256;
 if(!(flags&8))return smooth_weight(ms,total);
 int kind=(flags>>8)&255,mode=(flags>>16)&255;
 double x=(double)ms/total;
 double weight=mode==1?1-ease_in_curve(kind,1-x):
  mode==2?(x<.5?.5*ease_in_curve(kind,2*x):1-.5*ease_in_curve(kind,2-2*x)):ease_in_curve(kind,x);
 return bound_value((int)(weight*256+.5),0,256);
}
static U transition_length(U ms,U flags,int first){
 return flags&8?ms:(first?650:480);
}
