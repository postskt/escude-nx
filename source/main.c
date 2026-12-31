#include <switch.h>
#include <png.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "runtime.h"
#ifndef __SWITCH__
#include "options.h"
#endif

static U *title;
static unsigned char text_mask[1056*240];
typedef struct {int id,w,h;unsigned char *rgba;} Sprite;
static Sprite cache[256];
static int used;
static void cache_cg(void){
 FILE *f=fopen(ROOT "story.txt","r");
 if(!f)f=fopen(ROOT "backgrounds.txt","r");
 if(!f)return;
 char filename[80],path[128];int id;
 while(used<256&&fscanf(f,"%d %79s",&id,filename)==2){
  if(strpbrk(filename,"/\\:"))continue;
  snprintf(path,sizeof path,ROOT "%s",filename);
  png_image im={0};im.version=PNG_IMAGE_VERSION;
  if(archive_for_id(id))continue;
  im=(png_image){.version=PNG_IMAGE_VERSION};
  if(!png_image_begin_read_from_file(&im,path)){fprintf(logfile,"PNG_OPEN_FAIL id=%d\n",id);continue;}
  im.format=PNG_FORMAT_RGBA;
  if(im.width>4096||im.height>4096){png_image_free(&im);continue;}
  unsigned char *buf=malloc(PNG_IMAGE_SIZE(im));
  if(buf&&png_image_finish_read(&im,NULL,buf,0,NULL)){
   cache[used++]=(Sprite){id,im.width,im.height,buf};
   fprintf(logfile,"CG_CACHE %d %s %ux%u\n",id,filename,im.width,im.height);
  }else free(buf);
  png_image_free(&im);
 }
 fclose(f);fflush(logfile);
}
typedef struct {int id,face,image,dx,dy,opacity;} Part;
static Part parts[32768];
static int part_count;
#include "event_order.h"
#include "part_index.h"
static int external_multiply[4096],external_count;
static int external_mode(int image){
 for(int i=0;i<external_count;i++)if(external_multiply[i]==image)return 1;
 return 0;
}
static void load_parts(void){
 part_count=0;index_parts();
#ifdef FD_FULL
 FILE *modes=fopen(ARCHIVE_ROOT "multiply-r9.txt","r");
#else
 FILE *modes=fopen(ARCHIVE_ROOT "multiply.txt","r");
#endif
 external_count=0;
 if(modes){
  while(external_count<4096&&fscanf(modes,"%d",&external_multiply[external_count])==1)external_count++;
  fclose(modes);
 }
#ifdef FD_FULL
 const char *paths[]={ROOT "parts-r9.txt"};
#else
 const char *paths[]={ARCHIVE_ROOT "dlc-layers.txt",ROOT "media2/proc-layers.txt",ROOT "media2/layers.txt",ROOT "parts.txt"};
#endif
 for(int z=0;z<sizeof paths/sizeof paths[0];z++){
 FILE *in=fopen(paths[z],"r");if(!in)continue;
 while(part_count<32768){
  Part *q=&parts[part_count];
  if(fscanf(in,"%d%d%d%d%d%d",&q->id,&q->face,&q->image,&q->dx,&q->dy,&q->opacity)!=6)break;
  int duplicate=first_part(q->id,q->face)>=0;
  if(!duplicate&&q->opacity>=0&&q->opacity<=255)part_count++;
 }
 fclose(in);
 // Only previously completed files take precedence over this file.
 index_parts();
 }
 order_events();
 index_parts();
}
#include "media.h"
#include "weather.h"
#include "blend8.h"
static U current_filter;
#ifdef __SWITCH__
static Sprite ready_bg;
static U ready_mode,ready_used;
static int ready_opaque;
#endif
static int draw_sprite(U *dest,Sprite b,int64_t x,int64_t y,int center,int opacity,int zx,int zy,U mode){
 int w=(b.w*zx+50)/100,h=(b.h*zy+50)/100;
 if(w<=0||h<=0)return 1;
 if(center){x-=w/2;y-=h/2;}
 if(x>=1280||y>=720||x+w<=0||y+h<=0)return 1;
 int sx[1280];
 int x1=x<0?0:(int)x,x2=x+w>1280?1280:(int)(x+w);
 for(int k=x1;k<x2;k++)sx[k]=(int)((k-x)*b.w/w);
 for(int j=y<0?0:(int)y;j<720&&j<y+h;j++){
  unsigned char *row=b.rgba+4*((j-y)*b.h/h)*b.w;
#ifdef __SWITCH__
  if(b.rgba==ready_bg.rgba&&ready_opaque&&opacity==255&&w==b.w){
   memcpy(dest+j*1280+x1,row+4*sx[x1],4*(x2-x1));continue;
  }
#endif
  int k=x1;
#ifdef __aarch64__
  if(w==b.w&&opacity>0&&opacity<=255&&
     (!mode||mode==0x04000000||(mode>>24)==8)){
   int iy=(int)((j-y)*b.h/h);
   unsigned char *top=b.rgba+4*b.w*(iy>2?iy-3:0);
   unsigned char *bot=b.rgba+4*b.w*(iy+3<b.h?iy+3:b.h-1);
   for(;k+8<=x2;k+=8){
    int ix=sx[k];
    if(mode==0x04000000&&(ix<3||ix+10>=b.w))break;
    blend8((unsigned char*)&dest[j*1280+k],row+4*ix,opacity,mode,top+4*ix,bot+4*ix);
   }
  }
#endif
  for(;k<x2;k++){
   unsigned char *src=row+4*sx[k],*dst=(unsigned char*)&dest[j*1280+k];
   int a=(src[3]*opacity+127)/255;
   if(!a)continue;
   if(!mode&&a==255&&src[3]==255){memcpy(dst,src,4);continue;}
   unsigned char filtered[3],blur[3];
   if(mode){
    if(mode&0x04000000){
     int ix=sx[k],iy=(int)((j-y)*b.h/h);
     int lo=ix>2?ix-3:0,hi=ix+3<b.w?ix+3:b.w-1;
     int top=iy>2?iy-3:0,bot=iy+3<b.h?iy+3:b.h-1;
     for(int c=0;c<3;c++)blur[c]=(src[c]*4+row[lo*4+c]+row[hi*4+c]+b.rgba[(top*b.w+ix)*4+c]+b.rgba[(bot*b.w+ix)*4+c])/8;
     src=blur;
    }
    color_filter(filtered,src,mode);src=filtered;
   }
   for(int c=0;c<3;c++)dst[c]=(src[c]*a+dst[c]*(255-a)+127)/255;
  }
 }
 return 1;
}
static int scaled(U *dest,int id,int64_t x,int64_t y,int center,int opacity,int zx,int zy){
 int i=0;while(i<used&&cache[i].id!=id)i++;
 Sprite *image=i==used?media_image(id):cache+i;if(!image)return 0;
 Sprite b=*image;
 U mode=current_filter;
#ifdef __SWITCH__
 if(mode&&mode==ready_mode&&ready_bg.rgba&&ready_bg.id==id&&ready_bg.w==b.w&&ready_bg.h==b.h){
  b=ready_bg;mode=0;
  if(!ready_used++)fprintf(logfile,"FILTER_HIT %d\n",id);
 }
#endif
 return draw_sprite(dest,b,x,y,center,opacity,zx,zy,mode);
}
static int blit(U *dst,int id,int64_t x,int64_t y,int center,int opacity){
 return scaled(dst,id,x,y,center,opacity,100,100);
}
static int moving_frame;
#include "effects.h"
#ifdef __SWITCH__
#include "prefetch.h"
#endif
#include "portrait.h"
#include "camera.h"
#include "event_canvas.h"
#ifdef FD_FULL
#include "fd_em_data.h"
static void fd_em_draw(const Layer *l){
 unsigned st=(unsigned)l->id-200000;
 if(!l->em||st>=sizeof fd_anchor_rows)return;
 unsigned anchor=fd_anchor_rows[st];
 if(anchor&&l->variation>=0&&l->variation<=3)anchor+=l->variation;
 if(!anchor||anchor>=sizeof(fd_anchors)/sizeof(fd_anchors[0]))return;
 for(unsigned j=0;j<sizeof(fd_em)/sizeof(fd_em[0]);j++){
  const FdEm *e=fd_em+j;
  if(e->id!=l->em)continue;
  const short *point=fd_anchors[anchor]+2*e->anchor;
  int x=l->x+(point[0]+e->x+l->em_x)*l->zx/100;
  int y=l->y+(point[1]+e->y+l->em_y)*l->zy/100;
  if(!scaled(title,e->id,x,y,1,l->alpha*255/100,e->scale*l->zx/100,e->scale*l->zy/100))
   fprintf(logfile,"FD_EM_MISS id=%d layer=%d\n",e->id,l->id);
  return;
 }
}
#endif
static unsigned scene_serial;
static void compose(const Layer *view){
 static Layer last_view[16];
 if(scene_serial&&!memcmp(view,last_view,sizeof last_view))return;
 memcpy(last_view,view,sizeof last_view);
 scene_serial++;
 static U *previous;
 static Layer previous_layer;
 static int valid;
 if(!previous)previous=malloc(1280*720*4);
 int reuse=previous&&valid&&!memcmp(&previous_layer,view,sizeof(Layer));
 int keep=0;
 if(!reuse&&view[0].visible){
  int has_parts=has_image_parts(view[0].id);
  // The part list is authoritative. Do not decode a second full-size image just to test existence.
  keep=!has_parts&&!find_sprite(view[0].id);
 }
 if((keep||reuse)&&valid&&previous)memcpy(title,previous,1280*720*4);
 else for(int i=0;i<1280*720;i++)title[i]=RGBA8_MAXALPHA(0,0,0);
 for(int k=reuse?1:0;k<16;k++){
  if(k==1&&!reuse&&previous&&!keep&&view[0].visible&&view[0].id<100000){
   memcpy(previous,title,1280*720*4);previous_layer=view[0];valid=1;
  }
  Layer l=view[k];if(!l.visible||!l.alpha)continue;
  if(l.id==300014){
   if(!scaled(title,l.id,640,360,1,l.alpha*255/100,200,200))fprintf(logfile,"CG_MISS border %d\n",l.id);
   continue;
  }
  if(motion_kind(l.id)){
   Sprite *fx=find_sprite(l.id);
   int fog=motion_kind(l.id)==1;
   int ok=fx&&(l.id==300001?(fx->w==320&&fx->h==1080):(fx->w>=(fog?400:72)&&fx->h>=(fog?400:48)));
   fprintf(logfile,"%s slot=%d id=%d alpha=%d\n",ok?"MOTION":"CG_MISS",k,l.id,l.alpha);
   continue;
  }
  fit_event_camera(&l,k);
  if(k==0&&l.id>2&&l.id<100000){
   int key=l.face+256*(l.variation&255);
   if(first_part(l.id,key)>=0)l.face=key;
   EACH_PART(j,l.id,l.face){
    Part bg=parts[j];
    if(bg.dx==-672&&bg.dy==-392)fit_background(&l,672,392);
    if(bg.dx==-1344&&bg.dy==-784)fit_background(&l,1344,784);
    break;
   }
  }
  if(k==0&&l.id>=100000&&l.id<200000){
   int status=event_canvas(title,&l);
   if(status<0){fprintf(logfile,"CG_MISS canvas %d face=%d\n",l.id,l.face);scene_serial=0;}
   if(status)continue;
  }
  current_filter=l.filter;
  if(!moving_frame)fprintf(logfile,"DRAW id=%d filter=%x zoom=%d alpha=%d\n",l.id,(unsigned)current_filter,l.zx,l.alpha);
  int matched=0;int zx=l.zx,zy=l.zy;
  if(l.id>=200000&&l.id<300000){
   int key=(l.face&255)|((l.variation&255)<<8);
   if(first_part(l.id,key)>=0)l.face=key;
   else fprintf(logfile,"FACE_MISS id=%d face=%d variation=%d\n",l.id,l.face,l.variation);
  }
  EACH_PART(i,l.id,l.face){
   Part q=parts[i];
   int ok=scaled(title,q.image,l.x+(int64_t)q.dx*zx/100,l.y+(int64_t)q.dy*zy/100,0,q.opacity*l.alpha/100,zx,zy);
   if(!moving_frame)fprintf(logfile,"PART id=%d face=%d image=%d ok=%d\n",l.id,l.face,q.image,ok);
   if(!ok)fprintf(logfile,"CG_MISS slot=%d id=%d part=%d\n",k,l.id,q.image);
   matched++;
  }
  if(!matched&&!scaled(title,l.id,l.x,l.y,1,255*l.alpha/100,zx,zy))fprintf(logfile,"CG_MISS slot=%d id=%d\n",k,l.id);
  current_filter=0;
#ifdef FD_FULL
  fd_em_draw(&l);
#else
  if(l.em==300022||l.em==300047||l.em==300034||l.em==300035){
   int x=l.x+l.em_x+100*l.zx/100,y=l.y+l.em_y-580*l.zy/100;
   int z=l.variation==0?70:l.variation==1?100:125;
   int icon=l.em==300022?-940022:l.em==300047?-940047:-940034;
   if(l.em==300034)x-=200*l.zx/100;
   if(!scaled(title,icon,x,y,1,l.alpha*255/100,z,z))fprintf(logfile,"CG_MISS em %d\n",l.em);
  }
#endif
 }
}
typedef struct {Cue timing; U id,mid,name,cv,ms,flags; int pattern,alt; Layer scene[16];} Page;
static Page history[24576];
static unsigned char name_mask[360*36];
static int read_mask(U id,U mid,unsigned char *dst){
 char path[128];snprintf(path,sizeof path,ROOT "%u-%u.mask",id,mid);
 FILE *f=fopen(path,"rb");
 if(f){int ok=fread(dst,1,sizeof text_mask,f)==sizeof text_mask;fclose(f);if(ok)return 1;}
 snprintf(path,sizeof path,ROOT "lines/%u/%u.png",id,mid);
 png_image im={0};im.version=PNG_IMAGE_VERSION;int ok=0;
 if(png_image_begin_read_from_file(&im,path)&&im.width==1056&&im.height==240){
  im.format=PNG_FORMAT_GRAY;ok=png_image_finish_read(&im,NULL,dst,0,NULL);
 }
 png_image_free(&im);if(!ok){memset(dst,0,sizeof text_mask);fprintf(logfile,"MASK_FALLBACK %u/%u\n",id,mid);return 1;}return 1;
}
static int load_text(const Page *f,int cached){
    char path[96];
    memset(name_mask,0,sizeof name_mask);
    if(f->name){
        snprintf(path,sizeof path,ROOT "name%u.mask",f->name);
        FILE *n=fopen(path,"rb");
        if(n){if(fread(name_mask,1,sizeof name_mask,n)!=sizeof name_mask)memset(name_mask,0,sizeof name_mask);fclose(n);}
        else fprintf(logfile,"NAME_MISS %u\n",f->name);
    }
    return cached||read_mask(f->id,f->mid,text_mask);
}
static void draw_name(U *p,int x0,int y0){
 for(int pass=0;pass<2;pass++)for(int y=0;y<36;y++)for(int x=0;x<360;x++){
  int a=name_mask[y*360+x];if(!a)continue;
  unsigned char *d=(unsigned char*)&p[(y+y0+1-pass)*1280+x+x0+1-pass];
  for(int c=0;c<3;c++)d[c]=(d[c]*(255-a)+pass*a*(c==0?255:c==1?153:132))/255;
 }
}
static int smooth_weight(U elapsed,U duration){
 if(!duration||elapsed>=duration)return 256;
 int t=(int)((uint64_t)elapsed*256/duration);
 return (t*t*(768-2*t)+32768)>>16;
}
static void dissolve(U *dst,const U *src,int w){
 if(w>=256)return;
 for(int i=0;i<1280*720;i++){
  U a=src[i],b=dst[i];
  U rb=(((a&0xff00ff)*(256-w)+(b&0xff00ff)*w)>>8)&0xff00ff;
  U g=(((a&0xff00)*(256-w)+(b&0xff00)*w)>>8)&0xff00;
  dst[i]=0xff000000|rb|g;
 }
}
#include "wipe.h"
#include "special.h"
static int cache_shade;
static void shade(U *p,int frame_alpha){
 static U bottom[180*1280],saved_serial;
 static int saved_level=-1;
 int level=opt[window_option()];
 if(cache_shade&&frame_alpha==255&&saved_serial==scene_serial&&level==saved_level){
  memcpy(p+540*1280,bottom,sizeof bottom);return;
 }
 // The moving scene changes every frame, but the window's alpha mask does not.
 static unsigned char mask[180*1280];
 static int mask_level=-1,mask_alpha=-1;
 if(mask_level!=level||mask_alpha!=frame_alpha){
  Sprite *texture=find_sprite(-1);
  for(int y=0;y<180;y++){
   int strength=(level*255/100)*smooth_weight(y,54)/256;
   int a=strength*frame_alpha/255;
   if(!texture){memset(mask+y*1280,a,1280);continue;}
   const unsigned char *row=texture->rgba+4*(y*texture->h/180)*texture->w;
   for(int x=0;x<1280;x++)mask[y*1280+x]=a*row[4*(x*texture->w/1280)+3]/255;
  }
  mask_level=level;mask_alpha=frame_alpha;
 }
 U *dst=p+540*1280;
#ifdef __aarch64__
 for(int i=0;i<180*1280;i+=8){
  unsigned char *d=(unsigned char*)(dst+i);
  uint8x8x4_t b=vld4_u8(d);
  uint8x8_t a=vld1_u8(mask+i);
  for(int c=0;c<3;c++){
   uint8x8_t v=b.val[c];
   b.val[c]=vshrn_n_u16(vsubq_u16(vshll_n_u8(v,8),vmull_u8(v,a)),8);
  }
  b.val[3]=vdup_n_u8(255);vst4_u8(d,b);
 }
#else
 for(int i=0;i<180*1280;i++){
  U c=dst[i],m=256-mask[i];
  dst[i]=0xff000000|((((c&0xff00ff)*m)>>8)&0xff00ff)|((((c&0xff00)*m)>>8)&0xff00);
 }
#endif
 if(cache_shade&&frame_alpha==255){
  memcpy(bottom,p+540*1280,sizeof bottom);
  saved_serial=scene_serial;saved_level=level;
 }

}
#include "type.h"
#include "history_ui.h"
static void controls(U *p,U tick,int logmode){
 Sprite *icons=find_sprite(-2);
 if(!logmode){
  crop(p,icons,950,674,200,0,80,32,240,0);
  crop(p,icons,1030,674,0,0,40,32,240,0);
 }
 crop(p,icons,1070,674,320,logmode?96:0,40,32,245,0);
 crop(p,icons,1110,674,944,0,14,16,140+abs((int)(tick%100)-50)*2,0);
}
#include "story.h"
#include "panel.h"
#include "bar.h"
#include "files.h"
#include "ui_sound.h"
#include "config.h"
#include "boot.h"
#include "answers.h"
#include "album.h"
#ifdef FD_FULL
#include "fd_gallery.h"
#endif
#ifdef __SWITCH__
#include "cinema.h"
#endif
#include <sys/stat.h>
#include <errno.h>
#ifdef ESC_ROMFS
static void close_assets(void){
#ifndef NO_ROMFS
 (void)romfsExit();
#endif
}
#endif
#ifdef __SWITCH__
#include "touch.h"
#endif
int main(void){
    hidInitializeTouchScreen();
#ifdef ESC_ROMFS
    #ifndef NO_ROMFS
    if(R_FAILED(romfsInit()))return 1;
#endif
    atexit(close_assets);
#endif
    if(mkdir(WRITE_ROOT,0777)&&errno!=EEXIST)return 1;
#ifdef FACE_CHECK
    FILE *check=NULL;
#else
    FILE *check=fopen(WRITE_ROOT "perf-once.flag","r");
#endif
    int verify=check!=NULL;
    int verify_limit=20;
    if(check){
        int n=0;
        if(fscanf(check,"%d",&n)==1&&n>0&&n<=386)verify_limit=n;
        fclose(check);
        remove(WRITE_ROOT "perf-once.flag");
    }
#ifdef FACE_CHECK
    logfile=fopen(WRITE_ROOT "face-check.log","w");
#else
    logfile=fopen(verify?WRITE_ROOT "perf-canvas.log":WRITE_ROOT "trace.txt","w");
#endif
    if(!logfile)logfile=stderr;
    static char log_buffer[32768];if(logfile!=stderr)setvbuf(logfile,log_buffer,_IOFBF,sizeof log_buffer);
    fprintf(logfile,"BOOT STORY %s\n",ROOT);
    archive_sd_init();archive_audio_init();
    fprintf(logfile,"SD_INDEX %d images=%d audio=%d\n",archive_count,archive_map_count,archive_audio_count);
    padConfigureInput(1,HidNpadStyleSet_NpadStandard); PadState pad; padInitializeDefault(&pad);
#ifdef FD_TEST
    const char *required[]={ROOT "start.txt",ROOT "1.scene",ROOT "8.scene",
#ifdef FD_FULL
    ROOT "story.txt",ROOT "menu_text.png",ROOT "media2/-1500100.png",
    ROOT "parts-r9.txt",ARCHIVE_ROOT "proc-map-r9.txt",ARCHIVE_ROOT "multiply-r9.txt",
#endif
#ifndef FD_FULL
    ROOT "parts.txt",
#endif
    ARCHIVE_ROOT "archive-index.bin"};
#else
    const char *required[]={ROOT "start.txt",ROOT "1.scene",ROOT "14.scene",ROOT "14-0.mask",ROOT "story.txt",ROOT "parts.txt",ROOT "menu_text.png",ROOT "routes-proc.bin"};
#endif
    for(unsigned i=0;i<sizeof(required)/sizeof(*required);i++){
        FILE *in=fopen(required[i],"rb");
        if(in){fclose(in);continue;}
        consoleInit(NULL);
        printf("STORY - missing file\n%s\n\nPress + to exit.",required[i]);
        while(appletMainLoop()){
            padUpdate(&pad);if(padGetButtonsDown(&pad)&HidNpadButton_Plus)break;
            consoleUpdate(NULL);
        }
        consoleExit(NULL);return 1;
    }
    Framebuffer fb; if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),1280,720,PIXEL_FORMAT_RGBA_8888,2)))return 1; framebufferMakeLinear(&fb);
    title=malloc(1280*720*4); if(!title)return 1; for(int y=0;y<720;y++)for(int x=0;x<1280;x++){int v=(720-y)*34/720;title[y*1280+x]=RGBA8_MAXALPHA(16+v,24+v,36+v);}
    U pitch;U *first=framebufferBegin(&fb,&pitch);
    if(pitch==5120)memcpy(first,title,1280*720*4);
    framebufferEnd(&fb);fprintf(logfile,"FIRST_FRAME\n");
#ifdef FACE_CHECK
#include "face_check.inc"
#endif
#if defined(FD_TEST) && !defined(FD_FULL)
#include "fd_test.inc"
#endif
#ifdef SD_PROBE
#include "sd_probe.inc"
#endif
#if !defined(SMOKE) && !defined(PREVIEW)
    for(int slide=0;slide<3;slide++){
        if(!boot_read(slide))continue;
        u64 stamp=armGetSystemTick();
        U duration=slide?4600:2800;
        for(;;){
            if(!appletMainLoop()){boot_read(3);free(title);framebufferClose(&fb);return 0;}
            padUpdate(&pad);
            u64 down=padGetButtonsDown(&pad);
            if(down&HidNpadButton_Plus){slide=3;break;}
            U ms=armTicksToNs(armGetSystemTick()-stamp)/1000000ULL;
            if(touch_poll(-1,down!=0).kind==TAP||ms>=duration||(down&HidNpadButton_A))break;
            U stride;U *dst=framebufferBegin(&fb,&stride);
            if(stride==5120)boot_draw(dst,ms,duration);
            framebufferEnd(&fb);
        }
    }
    boot_read(3);
#endif
    bg_start();if(nhints)bg_plan(hints[0].sid,0);
    cache_cg();load_parts();load_portraits();album_art();heard_init();read_init();init_routes();music_map();audio_init();option_read();apply_options(); int state=0,has_text=0,frame=0,cursor=-1,count=0,hidden=0,finished=0;
    has_quick=quick(0)>0;has_auto=autosave(0)>0;has_manual=bookmark(0)>0;
    U *old=malloc(1280*720*4);U fade=0,playing_motion=0;u64 fade_start=0;
    int branch=0,title_music=0,menu=1,choice=1,target=0,notice=0,ttl=0;
#ifdef FD_FULL
    if(ready)pcm_start();
    memory_init();
    int episodes=0,episode=0;
#endif
    int pending_choice_mode=0;
    while(appletMainLoop()){
        static int shift_slot;int shift_x=0,shift_y=0;
        u64 frame_start=armGetSystemTick();
        bg_collect();
#ifdef FD_FULL
        pcm_tick(target||auto_mode==2);
        if(!target&&auto_mode!=2)fd_submit();
#endif
        unsigned misses_at_start=image_misses;
        int resume_choice_mode=0;
        music_tick();audio_tick();padUpdate(&pad); u64 k=padGetButtonsDown(&pad);
if(verify){
            static int next_press=8;
            if(k || pages>=verify_limit || selecting || (menu && pages)){
                fprintf(logfile,"VERIFY_OFF pages=%d\n",pages);
                verify=0;
            }
            else if(frame>=next_press&&!fade&&!playing_motion){
                if(!menu)finish_line();
                k=HidNpadButton_A;
                next_press=frame+(verify_limit>20 && pages!=36 && pages!=60 && pages!=367 ? 3 : 16);
            }
        }
#ifdef PREVIEW
        if(frame%65==0 && pages<20 && !(k&HidNpadButton_B)) k|=HidNpadButton_A;
#elif defined(SMOKE)
        k=0;
        if(frame>1200||(pages>=20&&!fade&&!playing_motion))break;
        if(frame>3&&!fade&&!playing_motion){finish_line();k=HidNpadButton_A;}
        static int logtest;
        if(pages==6&&!fade&&!playing_motion&&logtest<4){
            const u64 seq[]={HidNpadButton_X,HidNpadButton_Up,HidNpadButton_A,HidNpadButton_B};
            k=seq[logtest++];
            fprintf(logfile,"LOG_TEST step=%d cursor=%d selected=%d\n",logtest,cursor,review_at);
        }
#endif
        static int reviewing, review_target, review_yes, review_no_more;
        int context=reviewing?10+!!review_target:library_open?12:selecting?13:
            config_open?20+section+10*reset_prompt:files?50+modal:menu?1:panel>=0?2:bar>=0?3:100+cursor;
#ifdef FD_FULL
        if(library_open&&memory_view)context=91;
        if(episodes)context=90;
#endif
        Gesture gesture=touch_poll(context,k!=0||target||answer_exit);
#ifdef FD_FULL
        if(episodes){
            if(gesture.kind==TAP){
                if(gesture.y>=620&&gesture.y<680&&gesture.x>=190&&gesture.x<1090){
                    episode=(gesture.x-190)/300;k=HidNpadButton_A;
                }else k=HidNpadButton_B;
            }
            if(k&HidNpadButton_B){episodes=0;continue;}
            if(k&(HidNpadButton_Left|HidNpadButton_Up))episode=(episode+2)%3;
            if(k&(HidNpadButton_Right|HidNpadButton_Down))episode=(episode+1)%3;
            if(k&HidNpadButton_A){
                if(menu)memory_replay=0;
                episodes=0;target=route_page(FD_SHARED+1,4+episode);
                title_music=0;music_play(-1,0,0);audio_event(1,-1);audio_bgm=-1;
                cursor=-1;count=state=hidden=finished=reviewing=ttl=menu=0;
                ui_sound(TIT_START);continue;
            }
            U stride;U *dst=framebufferBegin(&fb,&stride);
            if(stride==5120){
                if(menu)menu_draw(dst,choice,frame,0);else memcpy(dst,title,1280*720*4);
                Sprite *labels=find_sprite(-1500100);
                for(int i=0;i<3;i++)crop(dst,labels,190+i*300,620,0,60*(i+(episode==i?6:0)),300,60,255,0);
            }
            framebufferEnd(&fb);continue;
        }
#endif
        int touched=gesture.kind!=0;
        if(touched)k=touch_action(gesture,menu,&choice,cursor,reviewing,review_target,&review_yes);
        if(reviewing){
            int jump=0;
            if(review_target){
                if(k & (HidNpadButton_Left | HidNpadButton_Right)){
                    review_yes=!review_yes;
                    ui_sound(SYS_CURSOR);
                }
                if(k & (HidNpadButton_X | HidNpadButton_Up | HidNpadButton_Down)){
                    review_no_more=!review_no_more;
                    ui_sound(SYS_CLICK);
                }
                if(k & (HidNpadButton_B | HidNpadButton_Plus)){
                    review_target=0;
                    ui_sound(SYS_NO);
                }else if(k & HidNpadButton_A){
                    if(review_yes){
                        jump=review_target;
                        if(review_no_more){
                            opt[HISTORY_ASK]=0;
                            if(!option_save()){
                                opt[HISTORY_ASK]=100;
                                fprintf(logfile,"HISTORY_OPTION_SAVE_FAILED\n");
                            }
                        }
                        ui_sound(SYS_YES);
                    }else ui_sound(SYS_NO);
                    review_target=0;
                }
            }else if(k & (HidNpadButton_X | HidNpadButton_B | HidNpadButton_Plus)){
                reviewing=0;
                audio_event(3,-1);
                k=0;
            }else{
                int delta=(k&HidNpadButton_Up)?-1:(k&HidNpadButton_Down)?1:
                    (k&(HidNpadButton_Left|HidNpadButton_L))?-3:(k&(HidNpadButton_Right|HidNpadButton_R))?3:0;
                if(delta)review_select(review_at+delta,cursor);
                if((k & HidNpadButton_Y) && review_at<cursor){
                    int destination=route_page(review_at+1,branch);
                    if(!valid_route(destination))ui_sound(SYS_NO);
                    else if(!opt[HISTORY_ASK])jump=destination;
                    else{
                        review_target=destination;
                        review_yes=1;
                        review_no_more=0;
                        file_art();
                        ui_sound(SYS_CHECK);
                    }
                }else if((k & HidNpadButton_A) && history[review_at].cv){
                    page_voice_fx=history[review_at].timing.cv_fx;audio_event(3,history[review_at].cv);
                }
            }
            if(jump){
                target=jump;
                cursor=-1;
                count=finished=reviewing=state=hidden=menu=fade=locked=0;
                playing_motion=auto_mode=title_music=ttl=0;
                music_play(-1,0,0);
                audio_event(1,-1);
                audio_event(3,-1);
                audio_bgm=-1;
                fprintf(logfile,"HISTORY_JUMP target=%d\n",target);
                continue;
            }
            if(reviewing){
                U stride;
                U *dst=framebufferBegin(&fb,&stride);
                if(stride==5120){
                    memcpy(dst,title,1280*720*4);
                    log_page(dst,cursor);
                    controls(dst,frame,1);
                    if(review_target)history_draw_confirmation(dst,review_yes,review_no_more);
                    history_draw_shortcuts(dst,review_target!=0);
                }
                framebufferEnd(&fb);
                frame++;
                text_clock=0;
                continue;
            }
        }
        if(library_open){
#ifdef FD_FULL
            if((k&HidNpadButton_X)||(memory_view&&(k&HidNpadButton_B))){
                memory_view=!memory_view;memory_clean=0;current_song=-1;
                music_play(-1,0,0);ui_sound(SYS_CLICK);continue;
            }
            if(memory_view&&!(k&HidNpadButton_Plus)){
                if(memory_count){
                    int delta=(k&HidNpadButton_Right?1:0)-(k&HidNpadButton_Left?1:0);
                    if(delta){memory_at=(memory_at+memory_count+delta)%memory_count;ui_sound(SYS_CURSOR);}
                    if(k&HidNpadButton_A)memory_clean=!memory_clean;
                    if((k&HidNpadButton_Y)&&cursor<0){
                        target=memories[memory_at].code;
                        memory_replay=1;memory_view=memory_clean=library_open=menu=0;
                        count=state=hidden=finished=reviewing=ttl=title_music=0;
                        music_play(-1,0,0);audio_bgm=-1;continue;
                    }
                }
                U stride;U *dst=framebufferBegin(&fb,&stride);
                if(stride==5120)memory_draw(dst,cursor<0);
                framebufferEnd(&fb);continue;
            }
            memory_view=0;
#endif
            if(k&(HidNpadButton_B|HidNpadButton_Plus)){
                library_open=0;current_song=-1;title_music=0;music_play(-1,0,0);continue;
            }
            if(k&(HidNpadButton_Up|HidNpadButton_Down)){
                track_cursor=(track_cursor+(k&HidNpadButton_Up?14:1))%15;ui_sound(SYS_CURSOR);
            }
            if(k&HidNpadButton_A){
                if(!(heard_tracks&(1u<<track_cursor)))ui_sound(SYS_NO);
                else{
                    current_song=current_song==track_cursor?-1:track_cursor;
                    music_play(current_song<0?-1:current_song+3,200,100);
                }
            }
            U pitch;U *dst=framebufferBegin(&fb,&pitch);
            if(pitch==5120)album_draw(dst,heard_tracks);
            framebufferEnd(&fb);frame++;continue;
        }
        if(selecting){
            if(!answer_exit&&(k&(HidNpadButton_Up|HidNpadButton_Down))){
                answer=(answer+(k&HidNpadButton_Up?choice_count-1:1))%choice_count;ui_sound(SYS_CURSOR);
            }
            if(!answer_exit&&(k&HidNpadButton_A)&&routes[branch].next[answer]){
                answer_exit=1;answer_start=answer_now();ui_sound(SYS_YES);
            }
            if(answer_exit&&(!opt[TRANSITIONS]||answer_now()-answer_start>=300+50*(choice_count-1))&&choose(answer)){
                branch=routes[branch].next[answer];selecting=answer_exit=0;k=HidNpadButton_A;
                resume_choice_mode=pending_choice_mode;pending_choice_mode=0;
            }else{
                U stride;U *dst=framebufferBegin(&fb,&stride);
                if(stride==5120)draw_answers(dst);
                framebufferEnd(&fb);continue;
            }
        }
        if(!config_open&&!files&&!menu){
            if(k&(HidNpadButton_ZR|HidNpadButton_ZL))ui_sound(SYS_CLICK);
            else if(panel>=0||bar>=0){
                if(k&(HidNpadButton_A|HidNpadButton_B))ui_sound(SYS_CLICK);
                else if((panel>=0&&(k&(HidNpadButton_Up|HidNpadButton_Down)))||
                        (bar>=0&&(k&(HidNpadButton_Left|HidNpadButton_Right))))ui_sound(SYS_CURSOR);
            }else if(cursor>=0&&(k&(HidNpadButton_R|HidNpadButton_L)))ui_sound(SYS_CLICK);
        }
        if(ttl>0)ttl--;
        if(config_open||files||menu)text_clock=0;
        if(config_open||files){
            int keys=0;
            const u64 buttons[]={HidNpadButton_A,HidNpadButton_B,HidNpadButton_X,HidNpadButton_Y,HidNpadButton_Left,HidNpadButton_Right,HidNpadButton_Up,HidNpadButton_Down,HidNpadButton_R,HidNpadButton_L,HidNpadButton_Minus,HidNpadButton_Plus};
            for(int i=0;i<12;i++)if(k&buttons[i])keys|=1<<i;
            if(config_open){
                if(touched)config_input(keys);else config_pad(keys);
                if(config_open){
                    U stride;U *dst=framebufferBegin(&fb,&stride);
                    if(stride==5120)config_draw(dst);
                    framebufferEnd(&fb);frame++;
                }
                continue;
            }
            int result=file_controls(keys,menu?0:route_page(cursor+1,branch));
            if(result==-2)break;
            if(result==-1){menu=1;reviewing=locked=0;}
            if(result>0){
#ifdef FD_FULL
                memory_replay=0;
#endif
                target=result;cursor=-1;count=finished=reviewing=state=hidden=menu=fade=locked=0;
                title_music=0;music_play(-1,0,0);audio_event(1,-1);audio_event(3,-1);audio_bgm=-1;
            }
            if(files){
                U pitch;U *dst=framebufferBegin(&fb,&pitch);
                if(pitch==5120)file_draw(dst);
                framebufferEnd(&fb);frame++;
            }
            continue;
        }
        if(!menu&&(k&HidNpadButton_Plus)){
            bar=panel=-1;auto_mode=locked=0;menu=1;reviewing=0;hidden=0;ttl=0;k=0;
        }
        if(menu){
            read_flush();
            if(!title_music&&title_track>=0){silence_scene();music_play(title_track,450,100);title_music=1;}
            if(playing[3])audio_event(3,-1);
            if(k&(HidNpadButton_Up|HidNpadButton_Left|HidNpadButton_Down|HidNpadButton_Right))ui_sound(TIT_CURSOR);
#ifdef FD_FULL
            k&=~(HidNpadButton_Y|HidNpadButton_Plus);
            if(k&(HidNpadButton_Up|HidNpadButton_Left))choice=fd_move(choice,-1);
            if(k&(HidNpadButton_Down|HidNpadButton_Right))choice=fd_move(choice,1);
            if(choice==6&&(k&HidNpadButton_A)){episodes=1;episode=0;continue;}
#else
            if(k&(HidNpadButton_Up|HidNpadButton_Left))choice=(choice+5)%6;
            if(k&(HidNpadButton_Down|HidNpadButton_Right))choice=(choice+1)%6;
#endif
            if((k&HidNpadButton_B)&&cursor>=0){menu=0;k=0;title_music=0;restore_scene();music_play(audio_bgm,300,script_level);}
            if(k&HidNpadButton_Plus){
                if(!append_available()){notice=5;ttl=180;continue;}
                ui_sound(TIT_START);target=route_page(1,APPEND_NODE);
                title_music=0;music_play(-1,0,0);audio_event(1,-1);audio_bgm=-1;
                cursor=-1;count=state=hidden=finished=reviewing=ttl=0;
                menu=0;k=0;
            }else if(k&(HidNpadButton_A|HidNpadButton_Y)){
                if(choice!=1&&!(k&HidNpadButton_Y))ui_sound(TIT_CLICK);
                if(choice==2&&!(k&HidNpadButton_Y)){file_open(2);continue;}
                if(choice==3&&!(k&HidNpadButton_Y)){open_config();continue;}
                if(choice==4&&!(k&HidNpadButton_Y)){file_art();library_open=1;music_play(-1,0,0);continue;}
                if(choice==5&&!(k&HidNpadButton_Y))break;
#ifdef FD_FULL
                target=choice==0?autosave(0):route_page(1,4);
                if(target)memory_replay=0;
                if(choice==1)ui_sound(TIT_START);
#else
                target=(k&HidNpadButton_Y)?94:choice==0?autosave(0):choice==1?1:bookmark(0);
                if(target==1&&(choice==1||k&HidNpadButton_Y))ui_sound(TIT_START);
#endif
                if(!target){notice=4;ttl=100;}
                else{
                    title_music=0;music_play(-1,0,0);audio_event(1,-1);audio_bgm=-1;
                    cursor=-1;count=state=hidden=finished=reviewing=ttl=0;
                    menu=0;k=0;
                }
            }
            if(menu){
                static u64 interval,draw_ns,wait_ns;
                static unsigned samples;
                u64 begin=armGetSystemTick();
                if(!interval)interval=begin;
                U pitch;U *dst=framebufferBegin(&fb,&pitch);
                u64 ready_at=armGetSystemTick();
                if(pitch==5120)menu_draw(dst,choice,frame,ttl?notice:0);
                u64 drawn=armGetSystemTick();
                framebufferEnd(&fb);frame++;
                u64 end=armGetSystemTick();
                draw_ns+=armTicksToNs(drawn-ready_at);
                wait_ns+=armTicksToNs(ready_at-begin)+armTicksToNs(end-drawn);
                samples++;
                u64 span=armTicksToNs(end-interval);
                if(span>=3000000000ULL){
                 fprintf(logfile,"MENU fps_x10=%u frames=%u draw_us=%u present_us=%u\n",
                   (unsigned)(samples*10000000000ULL/span),samples,(unsigned)(draw_ns/samples/1000),(unsigned)(wait_ns/samples/1000));
                 fflush(logfile);interval=end;samples=0;draw_ns=wait_ns=0;
                }
                continue;
            }
        }
        if(target&&!count){
            silence_scene();
            audio_event(1,-1);audio_event(3,-1);
#ifdef FD_FULL
            if(!valid_route(target)){target=0;menu=1;notice=5;ttl=180;continue;}
            fd_route=fd_roots[target>>15];
#endif
            int base=target>=65536?32768:2048;
            branch=target/base;target%=base;append_route=(branch==APPEND_NODE);
            fade=playing_motion=locked=auto_mode=pending_choice_mode=0;
        }
        if(target>1&&count<target-1){
            // Keep the last presented frame while reconstructing VM state.
            if(!count){fade=0;auto_mode=locked=0;fprintf(logfile,"RESTORE target=%d\n",target);}
            replaying=1;
            int stop=count+24;if(stop>target-1)stop=target-1;
            while(count<stop){
                int step=(!count&&!start())?-1:advance();
#ifdef FD_FULL
                while(step==2||step==3)step=step==2?replay_choice(branch):advance();
#else
                if(step==2)step=replay_choice(branch);
#endif
                if(step!=1){target=0;menu=1;notice=5;ttl=180;cursor=-1;break;}
                Page *pg=&history[count++];pg->id=frames[depth].id;pg->mid=frames[depth].mid;pg->name=speaker;pg->timing=cue;pg->cv=voice?voice:cue.clip;pg->ms=transition_ms;pg->pattern=transition_pattern;pg->flags=transition_flags;
                pg->alt=layers[0].id>=100000;memcpy(pg->scene,layers,sizeof layers);
            }
            replaying=0;
            if(menu||count<target-1)continue;
            restore_scene();if(audio_bgm>=0)music_play(audio_bgm,250,script_level);
            cursor=count-1;k=HidNpadButton_A;
        }
        int restoring=target>1;
        target=0;
        if(cursor>=0&&!reviewing){
            static u64 last_step;
            if(!touched&&!restoring&&!locked&&bar<0&&panel<0){
                if(k&HidNpadButton_Minus){opt[ALT_MODE]=(opt[AUTO_FRAME]?!history[cursor].alt:!opt[ALT_MODE])*100;opt[AUTO_FRAME]=0;auto_mode=0;k=0;}
                if(opt[SWAP_LR])k=swap_buttons(k,HidNpadButton_L,HidNpadButton_R);
                if(opt[SWAP_XY])k=swap_buttons(k,HidNpadButton_X,HidNpadButton_Y);
                if(opt[B_MENU]&&(k&HidNpadButton_B))k=HidNpadButton_ZR;
                else if(!touched&&opt[SWAP_Z])k=swap_buttons(k,HidNpadButton_ZL,HidNpadButton_ZR);
            }else if(!touched&&opt[SWAP_Z])k=swap_buttons(k,HidNpadButton_ZL,HidNpadButton_ZR);
            if((k&HidNpadButton_ZL)&&bar<0)auto_mode=0;
            int ui=bar_input(!!(k&HidNpadButton_ZL),!!(k&HidNpadButton_ZR),!!(k&HidNpadButton_B),!!(k&HidNpadButton_Left),!!(k&HidNpadButton_Right),!!(k&HidNpadButton_A));
            int action=-1;
            if(ui!=-1){
                if(bar==0&&(k&(HidNpadButton_Up|HidNpadButton_Down))){
                    voice_level+=(k&HidNpadButton_Up)?10:-10;
                    if(voice_level<0)voice_level=0;
                    if(voice_level>100)voice_level=100;
                    set_voice_level(voice_level);
                }
                k=0;hidden=0;last_step=armGetSystemTick();
                switch(ui){
                 case 0:panel=0;break;
                 case 1:k=HidNpadButton_B;break;
                 case 2:k=HidNpadButton_A;break;
                 case 3:action=0;break;
                 case 4:action=1;break;
                 case 5:action=2;break;
                 case 6:action=3;break;
                 case 7:action=4;break;
                 case 8:k=HidNpadButton_X;break;
                 case 9:case 10:auto_mode=auto_mode==ui-8?0:ui-8;
                     if(auto_mode==2&&!opt[SKIP_UNREAD]&&!already_read(history+cursor)){auto_mode=0;finish_line();}
                     break;
                 case 12:if(history[cursor].cv)audio_event(3,history[cursor].cv);break;
                 case 13:notice=progress_file(WRITE_ROOT "star.dat",route_page(cursor+1,branch))?3:6;ttl=90;break;
                 case 14:target=progress_file(WRITE_ROOT "star.dat",0);
                     if(target){cursor=-1;count=finished=state=hidden=auto_mode=0;title_music=0;music_play(-1,0,0);audio_bgm=-1;continue;}
                     notice=4;ttl=90;break;
                 case 15:locked=!locked;auto_mode=0;break;
                }
            }else{
                action=panel_input(!!(k&HidNpadButton_ZR),!!(k&HidNpadButton_B),!!(k&HidNpadButton_Up),!!(k&HidNpadButton_Down),!!(k&HidNpadButton_A));
                if(action!=-1||k)auto_mode=0;
                if(locked&&action==-1)k=0;
                if(auto_mode&&!locked&&!fade&&!(cursor>=0&&history[cursor].timing.click_wait)&&(auto_mode==2||text_ms>=text_end)&&(!finished||cursor+1<count)&&armTicksToNs(armGetSystemTick()-last_step)>(auto_mode==1?(8000-70*opt[AUTO_SPEED])*1000000ULL:(650-6*opt[SKIP_SPEED])*1000000ULL)){
                    k=HidNpadButton_A;last_step=armGetSystemTick();
                }
            }
            if(action!=-1){k=0;hidden=0;}
            if(action==0)k=HidNpadButton_R;
            if(action==1)k=HidNpadButton_L;
            if(action==2){ui_sound(SYS_NOTICE);notice=quick(route_page(cursor+1,branch))?3:6;has_quick=quick(0)>0;ttl=100;}
            if(action==3){
                target=quick(0);
                if(target){cursor=-1;count=finished=state=0;title_music=0;music_play(-1,0,0);audio_bgm=-1;continue;}
                notice=4;ttl=100;
            }
            if(action==4){open_config();continue;}
            if(action==5){auto_mode=locked=0;menu=1;continue;}
            if(action==6)break;
        }
        if(fade&&panel<0&&(k&(HidNpadButton_A|HidNpadButton_Right))){fade=0;k=0;}
        else if(!restoring&&!hidden&&!reviewing&&cursor>=0&&auto_mode!=2&&
                (k&(HidNpadButton_A|HidNpadButton_Right))&&finish_line())k=0;
        if(k&HidNpadButton_Y)hidden=!hidden;
        int before=cursor,cached=0;
        if(cursor>=0&&(k&(HidNpadButton_R|HidNpadButton_L))){
            file_open(k&HidNpadButton_R?1:2);ttl=0;continue;
        }
        if(finished&&cursor==count-1&&(k&HidNpadButton_A)){notice=7;ttl=100;}
        if((k&HidNpadButton_X)&&cursor>=0){
            auto_mode=0;reviewing=1;hidden=0;fade=0;review_select(cursor,cursor);continue;
        }
        if(cursor>=0&&!restoring&&has_text&&text_ms>=text_end&&!hidden&&
           (k&(HidNpadButton_A|HidNpadButton_Right)))if(!verify)mark_read(history+cursor);
        if(cursor<0 || (k&(HidNpadButton_A|HidNpadButton_Right))){
            if(hidden&&cursor>=0)hidden=0;
            else if(cursor+1<count)cursor++;
            else if(!finished&&count<24576){
#ifdef FD_FULL
                if(count==FD_SHARED&&!restoring){
                    auto_mode=locked=0;episodes=1;episode=fd_route?fd_route-1:0;continue;
                }
#endif
                u64 entry=armGetSystemTick();
                int result=(count||start())?advance():-1;
                if(!count){
                 u64 after=armGetSystemTick();
                 fprintf(logfile,"ENTRY before=%llu script=%llu\n",armTicksToNs(entry-frame_start)/1000000ULL,armTicksToNs(after-entry)/1000000ULL);
                }
                for(;;){
                    if(result==2&&restoring)result=replay_choice(branch);
                    if(result==4){
                        if(!restoring&&fd_wait_se(&pad,fd_resume_se,auto_mode==2)<0)goto shutdown;
                        k=0;result=advance();continue;
                    }
                    if(result!=3)break;
                    if(!restoring&&auto_mode!=2){
                        silence_scene();reset_tracks();music_play(-1,0,0);audio_event(1,-1);audio_event(3,-1);audio_event(4,-1);
                        int status=cinema_event==3?movie_screen(&fb,&pad):cinema_event<=2?credit_screen(&fb,&pad,cinema_event):-1;
                        music_play(-1,0,0);
                        if(status==-2)goto shutdown;
                        if(status<0)fprintf(logfile,"CINEMA_MISS event=%d\n",cinema_event);
                        padUpdate(&pad);k=0;
                    }
                    result=advance();
                }
                if(result==2){
                    pending_choice_mode=(auto_mode==1&&opt[KEEP_AUTO])||(auto_mode==2&&opt[KEEP_SKIP])?auto_mode:0;
                    auto_mode=0;
                    if(!append_route&&loaded_routes&&routes[branch].last==pages&&read_answers())continue;
                    finished=1;notice=7;ttl=120;continue;
                }
                if(result==1){
                    Page *page=&history[count];
                    page->id=frames[depth].id;page->mid=frames[depth].mid;page->name=speaker;page->timing=cue;page->cv=voice?voice:cue.clip;page->ms=transition_ms;page->pattern=transition_pattern;page->flags=transition_flags;
                    page->alt=layers[0].id>=100000;memcpy(page->scene,layers,sizeof layers);
                    if(!part_count&&count&&page->scene[0].id>=100000){
                        fprintf(logfile,"EVENT_PENDING %d\n",page->scene[0].id);
                        page->scene[0]=history[count-1].scene[0];
                    }
                    if(!read_mask(page->id,page->mid,text_mask)){
                        finished=1;notice=5;ttl=180;auto_mode=0;
                        if(cursor<0||restoring){menu=1;cursor=-1;}
                        continue;
                    }
                    cached=1;cursor=count++;state=1;
                    if(count>=24576)finished=1;
                }else{
                    if(result==0&&!append_route&&loaded_routes&&branch>0&&branch<APPEND_NODE&&pages==routes[branch].last){
                        FILE *flag=fopen(WRITE_ROOT "main-clear.flag","wb");
                        if(flag){fputc('1',flag);fclose(flag);}
                    }
                    finished=1;menu=1;notice=5;ttl=result==0?0:180;cursor=-1;auto_mode=0;continue;}
            }
        }else if((k&(HidNpadButton_B|HidNpadButton_Left))&&cursor>0){cursor--;hidden=0;}
        if(cursor!=before&&cursor>=0){
            u64 loaded_at=armGetSystemTick();
            if(resume_choice_mode)auto_mode=resume_choice_mode;
            if(auto_mode==2&&!opt[SKIP_UNREAD]&&!already_read(&history[cursor]))auto_mode=0;
            page_voice_fx=history[cursor].timing.cv_fx;script_cv_level=history[cursor].timing.level;
#ifdef FD_FULL
            if(auto_mode==2){
                if(playing[3])audio_event(3,-1);
                audio_at=audio_end;
            }else
#endif
            if(history[cursor].cv||(opt[CUT_VOICE]&&!(history[cursor].timing.auto_flags&2))) { audio_event(3,history[cursor].cv?(int)history[cursor].cv:-1); }
            has_text=load_text(&history[cursor],cached);if(!has_text){menu=1;notice=5;ttl=180;cursor=-1;continue;}
            prepare_type();if(reviewing||auto_mode==2||cursor<before)finish_line();
            u64 prepared_at=armGetSystemTick();
            int change=before<0||memcmp(history[before].scene,history[cursor].scene,sizeof layers);
            fade=0;
            if(animate&&old&&!reviewing&&auto_mode!=2&&change&&(!anim_end||(history[cursor].flags&8))&&!restoring){
                if(before<0)memset(old,0,1280*720*4);
                else memcpy(old,title,1280*720*4);
                wipe_load(history[cursor].pattern,history[cursor].flags);
                fade=transition_length(history[cursor].ms,history[cursor].flags,before<0);
                fprintf(logfile,"DISSOLVE page=%d ms=%u wipe=%d\n",cursor+1,fade,wipe_active);
            }
            playing_motion=cached&&!restoring&&!reviewing&&opt[MOTION]&&auto_mode!=2?anim_end:0;
            shift_slot=playing_motion?shift_scene(history[cursor].scene):0;
            if(playing_motion){
                fprintf(logfile,"ANIM page=%d duration=%u quake=%u pattern=%d\n",cursor+1,playing_motion,quake_time,history[cursor].pattern);
                Layer first_pose[16];sample_moves(first_pose,history[cursor].scene,0);
                if(shift_slot){
                 int j=shift_slot-1;Layer *base=history[cursor].scene;compose(base);
                 shift_x=first_pose[j].x-base[j].x;shift_y=first_pose[j].y-base[j].y;
                 fprintf(logfile,"SHIFT page=%d\n",cursor+1);
                }else compose(first_pose);
            }
            else compose(history[cursor].scene);
#ifdef FD_FULL
            if(auto_mode!=2){
                pcm_plan(history[cursor].id,history[cursor].mid);
                pcm_tick(0);
            }
            if(auto_mode==2){fd_next=fd_limit;}else
#endif
            bg_plan(history[cursor].id,history[cursor].mid);
            u64 composed_at=armGetSystemTick();
#ifdef FD_FULL
            if(!verify&&!reviewing&&!memory_replay&&cursor==count-1)
                memory_remember(history[cursor].scene,route_page(cursor+1,branch));
            if(!memory_replay)
#endif
            if(!verify&&!reviewing&&cursor==count-1&&autosave(route_page(cursor+1,branch)))has_auto=1;
            fade_start=armGetSystemTick();
            fprintf(logfile,"PAGE_COST %d vm=%llu text_audio=%llu compose=%llu save=%llu scene=%u\n",cursor+1,
             armTicksToNs(loaded_at-frame_start)/1000000ULL,armTicksToNs(prepared_at-loaded_at)/1000000ULL,
             armTicksToNs(composed_at-prepared_at)/1000000ULL,armTicksToNs(fade_start-composed_at)/1000000ULL,scene_serial);
            fprintf(logfile,"READ %d/%d\n",cursor+1,count);fflush(logfile);
        }
        if(playing_motion&&cursor>=0&&cursor==before){
            U ms=armTicksToNs(armGetSystemTick()-fade_start)/1000000ULL;
            Layer live[16];sample_moves(live,history[cursor].scene,ms);
            if(shift_slot){
             int j=shift_slot-1;Layer *base=history[cursor].scene;
             shift_x=live[j].x-base[j].x;shift_y=live[j].y-base[j].y;
            }else{moving_frame=ms>0;compose(live);moving_frame=0;}
            if(ms>=playing_motion){
#ifdef SMOKE
                fprintf(logfile,"ANIM_DONE page=%u x=%d scale=%d\n",pages,live[1].x,live[1].zx);
#endif
                playing_motion=0;
            }
        }
        u64 update_end=armGetSystemTick();
        U stride; U *p=framebufferBegin(&fb,&stride); if(stride!=5120){framebufferEnd(&fb);break;}
        if(!state)memcpy(p,title,1280*720*4); else{shift_copy(p,title,shift_x,shift_y);if(opt[MOTION])motion(p,history[cursor].scene,frame);
            cache_shade=!fade&&!playing_motion;
            if(opt[MOTION])for(int j=0;j<16;j++){
                Layer *v=history[cursor].scene+j;
                if(v->visible&&motion_kind(v->id))cache_shade=0;
            }
            if(fade){
                U elapsed=armTicksToNs(armGetSystemTick()-fade_start)/1000000ULL;
                if(elapsed>=fade)fade=0;
                else if(history[cursor].pattern<0)special_draw(p,old,history[cursor].pattern,transition_weight(elapsed,fade,history[cursor].flags));
                else wipe_draw(p,old,transition_weight(elapsed,fade,history[cursor].flags));
            }
            Cue timing=history[cursor].timing;
            u64 age=armTicksToNs(armGetSystemTick()-fade_start)/1000000ULL;
            if(opt[MOTION]&&(timing.rain.id||age<timing.flashes*180ULL))cache_shade=0;
            if(opt[MOTION])draw_rain(p,&timing.rain,armTicksToNs(armGetSystemTick())/1000000ULL);
            int delay=!reviewing&&!restoring&&auto_mode!=2&&text_ms<text_end&&age<timing.wait_ms;
            if(opt[MOTION]&&!reviewing&&auto_mode!=2&&age<timing.flashes*180ULL){
                unsigned weight=(180-age%180)*160/180;
                for(int i=0;i<1280*720;i++){
                    unsigned char *rgb=(unsigned char*)(p+i);
                    for(int c=0;c<3;c++)rgb[c]=(rgb[c]*(256-weight)+((timing.flash_rgb>>(16-8*c))&255)*weight)>>8;
                }
            }
            type_tick(armTicksToNs(armGetSystemTick())/1000000ULL,delay||fade||hidden||reviewing||panel>=0||bar>=0);
            if(has_text&&!hidden&&!fade&&!delay){
                page_alt=history[cursor].alt;
                int alpha=timing.frame_ms&&age<timing.frame_ms?(int)(255*age/timing.frame_ms):255;
                draw_text(p,already_read(history+cursor),timing.dx,timing.dy,timing.hide_frame?255-alpha:alpha);
                if(!timing.hide_frame)portrait_draw(p,&timing);
                
            }}
        if(panel>=0)popup(p);
        else if(bar>=0)draw_bar(p);
        if(ttl)blit(p,-500-notice,640,82,1,255);
#ifdef SMOKE
        if((k&HidNpadButton_A)||frame==5||frame==41||frame==66||frame==91||frame==1050||frame==1060){U h=2166136261u;for(int i=0;i<1280*720;i++)h=(h^p[i])*16777619;fprintf(logfile,"RENDER page=%u mask=%d cached=%d ",pages,has_text,used);fprintf(logfile,"frame %d state %d pixels %08x\n",frame,state,h);fflush(logfile);}
#endif
        u64 draw_end=armGetSystemTick();
        framebufferEnd(&fb);frame++;
        u64 now=armGetSystemTick();
        static u64 elapsed_ns;
        static unsigned frames_in_span;
        elapsed_ns+=armTicksToNs(now-frame_start);frames_in_span++;
        if(elapsed_ns>3000000000ULL){
         fprintf(logfile,"GAME page=%d fps_x10=%u\n",cursor+1,(unsigned)(frames_in_span*10000000000ULL/elapsed_ns));
#ifdef FD_FULL
         fprintf(logfile,"AUDIO_CACHE hits=%u misses=%u evictions=%u errors=%u KB=%u\n",
                 pcm_hits,pcm_misses,pcm_evictions,pcm_errors,pcm_bytes>>10);
         fprintf(logfile,"FD_PLAN requests=%u ready=%u cached=%u late=%u MB=%u\n",
                 fd_requests,fd_completed,fd_cached,fd_late,(unsigned)(image_bytes>>20));
#endif
         frames_in_span=0;elapsed_ns=0;fflush(logfile);
        }
        if(armTicksToNs(now-frame_start)>150000000ULL){
         fprintf(logfile,"STALL page=%d update=%llu draw=%llu present=%llu images=%u MB=%u\n",cursor+1,
          armTicksToNs(update_end-frame_start)/1000000ULL,armTicksToNs(draw_end-update_end)/1000000ULL,armTicksToNs(now-draw_end)/1000000ULL,image_misses-misses_at_start,(unsigned)(image_bytes>>20));
         fflush(logfile);
        }
    }
shutdown:
#ifdef FD_FULL
    pcm_shutdown();
#endif
    bg_stop();
    read_flush();
    fprintf(logfile,"exit %d\n",frame); audio_close();free(answer_frame.rgba);for(int i=0;i<IMAGE_SLOTS;i++)free(recent[i].rgba);for(int i=0;i<used;i++)free(cache[i].rgba); free(old);free(title); framebufferClose(&fb); return 0;
}






