static Sprite *find_sprite(int id){
 for(int i=0;i<used;i++)if(cache[i].id==id)return &cache[i];
 return media_image(id);
}
static int motion_kind(int id){
 if(id==300008)return 5;
 if(id==300003)return 4;
 if(id==300001)return 3;
 if(id==300013)return 1;
 if(id==300015)return 2;
 return 0;
}
static void crop(U *p,Sprite *im,int x,int y,int sx,int sy,int w,int h,int opacity,int add){
 if(!im||sx<0||sy<0||sx+w>im->w||sy+h>im->h)return;
 int left=x<0?-x:0,right=x+w>1280?1280-x:w;
 int top=y<0?-y:0,bottom=y+h>720?720-y:h;
 if(left>=right||top>=bottom||opacity<=0)return;
 for(int j=top;j<bottom;j++){
  const unsigned char *src=im->rgba+4*((sy+j)*im->w+sx+left);
  unsigned char *dst=(unsigned char*)(p+(y+j)*1280+(x+left));
  int n=right-left;
#ifdef __aarch64__
  if(!add&&opacity<=255)for(;n>=8;n-=8,src+=32,dst+=32){
   uint8x8x4_t a=vld4_u8(src);
   if(!vmaxv_u8(a.val[3]))continue;
   uint8x8_t alpha=a.val[3];
   if(opacity<255){
    // crop uses floor for opacity, unlike draw_sprite's rounded alpha.
    uint16x8_t v=vmull_u8(alpha,vdup_n_u8(opacity));
    v=vaddq_u16(v,vdupq_n_u16(1));
    alpha=vshrn_n_u16(vaddq_u16(v,vshrq_n_u16(v,8)),8);
   }
   uint8x8x4_t b=vld4_u8(dst);
   for(int c=0;c<3;c++)
    b.val[c]=rounded255(vmlal_u8(vmull_u8(a.val[c],alpha),b.val[c],vmvn_u8(alpha)));
   vst4_u8(dst,b);
  }
#endif
  for(;n>0;n--,src+=4,dst+=4){
   int a=src[3]*opacity/255;
   if(!a)continue;
   for(int c=0;c<3;c++){
    int v=(src[c]*a+dst[c]*(add?255:255-a)+127)/255;
    dst[c]=v>255?255:v;
   }
  }
 }
}
static void glow_border(U *p,const Sprite *im,int opacity,U tick){
 if(!im||im->w!=320||im->h!=1080)return;
 U phase=tick%60,frame=phase/10,next=(frame+1)%6,blend=phase%10;
 for(int y=0;y<720;y++){
  const unsigned char *a=im->rgba+4*320*(frame*180+y/4);
  const unsigned char *b=im->rgba+4*320*(next*180+y/4);
  for(int x=0;x<320;x++,a+=4,b+=4){
   int v=(a[0]*a[3]*(10-blend)+b[0]*b[3]*blend)*opacity/255000;
   if(!v)continue;
   unsigned char *d=(unsigned char*)(p+1280*y+x*4);
   for(int j=0;j<4;j++,d+=4)for(int c=0;c<3;c++)d[c]+=((255-d[c])*v+127)/255;
  }
 }
}
// Scroll the grayscale streaks across the viewport using screen blending.
static void speed_lines(U *p,const Sprite *im,int opacity,U tick){
 if(!im||im->w!=421||im->h!=320)return;
 for(int y=0;y<720;y++){
  int index=(int)((tick*13u+y*421u/720)%421);
  for(int x=0;x<1280;x+=4){
   int v=im->rgba[4*((319-x/4)*421+index)]*opacity/100;
   unsigned char *d=(unsigned char*)(p+y*1280+x);
   for(int j=0;j<4;j++,d+=4)for(int c=0;c<3;c++)d[c]+=((255-d[c])*v+127)/255;
  }
 }
}
static void motion(U *p,const Layer *scene,U tick){
 for(int k=0;k<16;k++){
  Layer l=scene[k];int kind=motion_kind(l.id);
  if(!l.visible||!l.alpha||!kind)continue;
  Sprite *im=find_sprite(l.id);if(!im)continue;
  if(kind==5){
   if(im->w!=421||im->h!=320)continue;
   for(int y=0;y<720;y++)for(int x=0;x<1280;x++){
    int v=im->rgba[4*((y*320/720)*421+(tick*13u+x*421u/1280)%421)]*l.alpha/100;
    unsigned char *d=(unsigned char*)(p+y*1280+x);
    for(int c=0;c<3;c++)d[c]+=((255-d[c])*v+127)/255;
   }
   continue;
  }
  if(kind==4){speed_lines(p,im,l.alpha,tick);continue;}
  if(kind==3){glow_border(p,im,l.alpha,tick);continue;}
  if(kind==1){
   for(int i=0;i<8;i++){
    int x=(tick/3+i*413)%1680-400;
    int y=30+(i*191)%480+abs((int)((tick/4+i*23)%100)-50)/2;
    crop(p,im,x,y,0,0,400,400,l.alpha*2,0);
   }
  }else{
   for(U i=0;i<50;i++){
    U seed=(i+1)*2654435761u+k*2246822519u;
    int age=(tick+(seed>>12))%240;
    int fade=age<120?age:240-age;
    int x=(int)(seed%1240)+abs((int)((tick+i*19)%96)-48)/3+age*(int)((seed>>9)%5)/16;
    int y=(int)((seed>>16)%720)+90-age*3/4;
    int wide=i%4==0;
    crop(p,im,x,y,wide?24:0,0,wide?48:24,wide?48:24,l.alpha*fade/48,1);
   }
  }
 }
}
