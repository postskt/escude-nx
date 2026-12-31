#include "event_modes.h"
// Mode 3: apply RGB modulation at native resolution, retaining destination alpha.
static void multiply_patch(U *dst,const Sprite *im,int x,int y,int opacity){
 int x0=x<0?-x:0,y0=y<0?-y:0;
 int x1=im->w<1280-x?im->w:1280-x,y1=im->h<720-y?im->h:720-y;
 for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
  const unsigned char *s=im->rgba+4*(j*im->w+i);
  unsigned char *d=(unsigned char*)(dst+(y+j)*1280+x+i);
  unsigned a=(s[3]*opacity+127)/255;
  if(!a)continue;
  for(int c=0;c<3;c++)
   d[c]=(d[c]*(65025u-a*(255u-s[c]))+32512u)/65025u;
 }
}
/* Compose base and patches in native coordinates, transform only the result. */
static int event_canvas(U *dst,const Layer *l){
 static U *pixels;
 static int valid,id,face;
 int key=(l->face&255)|((l->variation&255)<<8);
 if(first_part(l->id,key)<0){
  key=l->face;
  if(first_part(l->id,key)<0)return 0;
 }
 if(!pixels)pixels=malloc(1280*720*sizeof(U));
 if(!pixels)return -1;
 if(!valid||id!=l->id||face!=key){
  valid=0;
  int n=0;
  EACH_PART(i,l->id,key){
   Part q=parts[i];
   Sprite *im=find_sprite(q.image);
   if(!im)return -1;
   if(!n){
    if(im->w!=1280||im->h!=720||q.dx!=-640||q.dy!=-360||q.opacity!=255)return -1;
    for(int j=0;j<1280*720;j++)pixels[j]=0xff000000u;
   }
   if(n&&(event_multiply(q.image)||external_mode(q.image)))multiply_patch(pixels,im,640+q.dx,360+q.dy,q.opacity);
   else draw_sprite(pixels,*im,640+q.dx,360+q.dy,0,q.opacity,100,100,0);
   n++;
  }
  id=l->id;face=key;valid=1;
 }
 if(l->zx==100&&l->zy==100&&l->alpha==100&&!l->filter){
  memcpy(dst,pixels,1280*720*sizeof(U));return 1;
 }
 return draw_sprite(dst,(Sprite){id,1280,720,(unsigned char*)pixels},l->x-640*l->zx/100,l->y-360*l->zy/100,0,l->alpha*255/100,l->zx,l->zy,l->filter);
}
