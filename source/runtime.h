#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game_profile.h"
typedef uint32_t U;
typedef struct {U id,pc,bp,sp,ret,len,n,mid; unsigned char *code; U s[2048];} Frame;
static Frame frames[8];
typedef struct {U id,count,speed,scale,alpha,color;int skew;} Rain;
typedef struct {Rain rain;U se_fx,cv_fx,auto_flags,voice_level,frame;int who,face;unsigned char body[10],mouth[10];unsigned hide_frame,frame_ms;unsigned char scenes[128];} ProcState;
static ProcState proc;

typedef struct { Rain rain; int who,face,body,mouth;U click_wait,hide_frame,frame_ms; U cv_fx,auto_flags; U wait_ms,flash_rgb,flashes,clip,level; int dx,dy; } Cue;
static Cue cue;
static U speaker,voice,transition_ms,transition_flags;
static int transition_pattern;
static U script_transition_time(int pattern,U ms){
 if(!pattern||pattern < -18)return 0;
 if(ms!=UINT32_MAX)return ms>60000?60000:ms;
 if(pattern>=-2||pattern==-12||pattern==-13)return 1000;
 if(pattern>=-11)return 2000;
 return pattern>=-15?1500:800;
}
static U globals[4096],depth,calls,returns,jumps,steps,pages;
typedef struct {int id,variation,face,x,y,zx,zy,alpha,visible,anchor_x,anchor_y,rotation,initialized; U filter;int em,em_x,em_y,auto_kill;} Layer;
static Layer layers[16];
#include "moves.h"
#include "script_profile.h"
#include "archive_runtime.h"
static int audio_bgm=-1,audio_se=-1;
#define ARG(i) f->s[f->sp-2-(i)]
static FILE *logfile;
typedef struct {int id,level,loop;} Track;
enum {BGV_FIRST=15,AUDIO_COUNT=23};
static Track tracks[AUDIO_COUNT];
static int se_channel(U n){return n>=1&&n<=8?6+n:0;}
static void reset_tracks(void){memset(tracks,0,sizeof tracks);}
static int replaying,cinema_event;
static U fd_resume_se;
static void fd_finish_trans(void){
 for(int i=0;i<16;i++)if(layers[i].auto_kill){
  if(move_count[i])moves[i][move_count[i]-1].to.auto_kill=1;
  layers[i]=(Layer){.zx=100,.zy=100,.alpha=100};
  fd_names[i]=fd_owner[i]=0;
 }

}
#ifdef __SWITCH__
#include "options.h"
#include "music.h"
#include "mix.h"
#include "music_driver.h"
#include "scene_audio.h"
#else
#define audio_event(ch,id) ((void)0)
static int script_level=100;
#define music_play(id,ms,vol) ((void)0)
#define music_ramp(vol,ms,stop) ((void)0)
#endif
static U word(const unsigned char *p){U v;memcpy(&v,p,4);return v;}
static int loadscene(U id){
 char path[128];snprintf(path,sizeof path,ROOT "%u.scene",id);
 FILE *in=fopen(path,"rb");if(!in)return 0;
 Frame *f=&frames[depth];free(f->code);memset(f,0,sizeof *f);
 f->id=id; f->mid=UINT32_MAX;
 U h[2];int ok=fread(h,4,2,in)==2&&h[0]&&h[0]<=4000000&&h[1]<=100000;
 if(ok){
  f->len=h[0];f->n=h[1];size_t len=f->len+4*f->n;
  f->code=malloc(len);ok=f->code&&fread(f->code,1,len,in)==len;
 }
 fclose(in);fprintf(logfile,"scene %u bytes %u messages %u ok %d\n",id,f->len,f->n,ok);return ok;
}
static U choices[16],choice_ids[16],choice_count,choice_pending;
static int append_route;
static int start(void){

 fd_resume_se=0;
 choice_count=choice_pending=0;
 FILE *in=fopen(ROOT "start.txt","r");if(!in)return 0;
 U id;int ok=fscanf(in,"%u",&id)==1;
 if(ok)ok=read_script_profile(in);
 fclose(in);
 memset(fd_names,0,sizeof fd_names);memset(fd_owner,0,sizeof fd_owner);
 proc=(ProcState){.voice_level=100};
 reset_tracks();script_level=100;speaker=voice=0;depth=calls=returns=jumps=steps=pages=0;memset(layers,0,sizeof layers);memset(globals,0,sizeof globals);
 return ok&&loadscene(append_route?APPEND_SCENE:id);
}
#define CHECK(x) do{if(!(x)){fprintf(logfile,"stop id=%u pc=%u op=%u reason=%s\n",f->id,pc,op,#x);fflush(logfile);return -1;}}while(0)
#define PUSH(v) do{U tmp=(v);CHECK(f->sp<2048);f->s[f->sp++]=tmp;}while(0)
#define POP() f->s[--f->sp]
static int choose(U index){
 if(!choice_pending||index>=choice_count)return 0;
 frames[depth].ret=choice_ids[index];
 globals[21]=choice_ids[index]; /* proc_menu result used directly by scene 25 */
 choice_count=choice_pending=0;
 return 1;
}
#ifdef __SWITCH__
#define VM_TRACE(...) do{if(!replaying)fprintf(logfile,__VA_ARGS__);}while(0)
#else
#define VM_TRACE(...) fprintf(logfile,__VA_ARGS__)
#endif
static int advance(void){
 if(choice_pending)return 2;

 if(!fd_resume_se){
 cue=(Cue){.level=proc.voice_level};
 reset_moves();transition_pattern=0;transition_flags=0;transition_ms=0;speaker=voice=0;
 }
 fd_resume_se=0;
 for(int budget=0;budget<100000;budget++){
  Frame *f=frames+depth;U pc=f->pc,op=0,a=0,b=0,t=0;
  CHECK(pc<f->len);op=f->code[f->pc++];steps++;
  if(op==2||op==4||op==5||(op>=7&&op<=13)||(op>=15&&op<=17)||op==40||op==41||op==44||op==45){
   CHECK(f->pc+4<=f->len);a=word(f->code+f->pc);f->pc+=4;
  }
  switch(op){
  case 1:case 2:if(op==1)a=1;CHECK(a<=f->sp);f->sp-=a;break;
  case 3:CHECK(f->sp);f->ret=POP();break;
  case 4:PUSH(a);break;
  case 7:CHECK(fd_profile&&f->id<FD_SCENE_COUNT&&a<fd_string_counts[f->id]);PUSH(0x70000000u|a);break;
  case 6:PUSH(f->ret);break;
  case 9:case 11:CHECK(a<4096);if(op==9)PUSH(globals[a]);else{CHECK(f->sp);globals[a]=f->s[f->sp-1];}break;
  case 10:case 12:a+=f->bp;CHECK(a<f->sp);if(op==10)PUSH(f->s[a]);else f->s[a]=f->s[f->sp-1];break;
  case 13:PUSH(f->bp);f->bp=f->sp;CHECK(a<=2048-f->sp);memset(f->s+f->sp,0,a*4);f->sp+=a;break;
  case 14:CHECK(f->bp&&f->bp<=f->sp+1&&f->bp<=2048);f->sp=f->bp;f->bp=POP();break;
  case 15:case 16:case 17:
   CHECK(a<f->len);
   if(op==16){CHECK(f->sp);if(POP())break;}
   if(op==17){PUSH(f->pc);calls++;}else jumps++;
   f->pc=a;break;
  case 18:if(!f->sp){if(!depth)return 0;depth--;break;}
   f->pc=POP();returns++;break;
  case 21:case 25:case 39:CHECK(f->sp);a=POP();PUSH(op==21?!a:op==25?~a:0u-a);break;
  case 40:speaker=a;break;case 43:{
    CHECK(f->sp&&choice_count<16&&f->pc+8<=f->len);
    U msg=word(f->code+f->pc),flags=word(f->code+f->pc+4);f->pc+=8;
    CHECK(msg<f->n);
    choices[choice_count]=msg;choice_ids[choice_count++]=POP();
    VM_TRACE("OPTION index=%u flags=%u id=%u\n",msg,flags,choice_ids[choice_count-1]);break;
   }case 41:CHECK(a<f->n);f->mid=a;
   VM_TRACE("TEXT id=%u pc=%u index=%u offset=%u\n",f->id,pc,a,word(f->code+f->len+4*a));break;
  case 42:pages++;if(fd_profile)fd_finish_trans();
   cue.who=proc.who>0?proc.who:0;cue.face=proc.face;
   U actor=profile_actor(speaker);
   if(!proc.who&&actor){
    for(int j=0;j<16;j++)if(layers[j].visible&&layers[j].id==200000+actor){
     cue.who=actor;cue.face=layers[j].face&255;break;
    }
   }
   cue.body=proc.body[cue.who]?proc.body[cue.who]:1;
   cue.mouth=proc.mouth[cue.who]?proc.mouth[cue.who]:1;
   cue.hide_frame=proc.hide_frame&&proc.frame_ms!=0;proc.hide_frame=0;cue.frame_ms=proc.frame_ms;proc.frame_ms=0;
   cue.rain=proc.rain;cue.auto_flags=proc.auto_flags;cue.cv_fx=proc.cv_fx;VM_TRACE("CUE %u %u %u %u\n",f->id,f->mid,speaker,voice);VM_TRACE("PAGE %u pc=%u steps=%u calls=%u returns=%u jumps=%u\n",pages,pc,steps,calls,returns,jumps);if(!replaying)fflush(logfile);return 1;
  case 44:{
   U source_proc=a;
   CHECK(f->sp);t=f->s[f->sp-1];CHECK(t<f->sp);f->ret=0;
   VM_TRACE("PROC %u argc=%u\n",a,t);
   if(fd_profile){
    if(a==73){
     CHECK(t==1);
     U track=ARG(0);
     if(!replaying){fd_resume_se=track>=1&&track<=8?1u<<(track-1):255;return 4;}
     break;
    }
    int handled=fd_dispatch(f,a,t);
    CHECK(handled>=0);
    if(handled)break;
    a=fd_proc(a);
   }
   if(a==1){CHECK(t==1&&depth<7);b=f->s[f->sp-2];depth++;CHECK(loadscene(b));}
   else if(a==0){if(!depth)return 0;depth--;}
   else if(a==37&&choice_count){choice_pending=1;return 2;}
   else if(a==14||a==61){
    U num=t?ARG(0):0;
    if((a==14&&(num==1||num==2))||(a==61&&(num==0||num==2))){
     audio_bgm=-1;
#ifdef __SWITCH__
     if(!replaying){cinema_event=a==14?(int)num:num==0?3:4;return 3;}
#endif
    }
   }
   else if(a==29&&t>=2){
    proc.who=ARG(0)>=200001&&ARG(0)<=200008?(int)ARG(0)-200000:ARG(0)?-1:0;proc.face=ARG(1)&255;
   }
   else if(a==33&&t&&ARG(0)<=3){
    proc.hide_frame=!(ARG(0)&1);proc.frame_ms=ARG(0)>=2&&t>1?ARG(1):0;
   }
   else if(a==38&&t&&!ARG(0)){cue.click_wait=1;}
   else if(a==40&&t&&ARG(0)<10){
    U n=ARG(0);
    for(U j=1;j<t;j++){
     if((ARG(j)>>8)==3)proc.body[n]=ARG(j)&255;
     else if((ARG(j)>>8)==2)proc.mouth[n]=ARG(j)&255;
     else VM_TRACE("LSF_OTHER %u %u\n",n,ARG(j));
    }
   }
   else if(a==48&&t>=5&&!(ARG(0)&15)){
    Layer *v=layers+((ARG(0)>>4)&15);
    v->em=ARG(1);v->em_x=(int)ARG(3);v->em_y=(int)ARG(4);
   }
   else if(a==24&&t&&ARG(0)<1024){U n=ARG(0);proc.scenes[n/8]|=1u<<(n%8);}
   else if(a==28&&t){proc.auto_flags=ARG(0);}
   else if(a==58&&t>=2){
    for(int j=0;j<16;j++)if(ARG(0)&(1u<<j))layers[j].filter=ARG(1);
   }
   else if(a==59&&t&&ARG(0)<=2){
    proc.rain=(Rain){0};
    if(ARG(0)&&t>=8){
     int skew=(int)ARG(7);
     proc.rain=(Rain){ARG(0),ARG(1)>512?512:ARG(1),ARG(2)>500?500:ARG(2),
       ARG(3)>300?300:ARG(3),ARG(4)>100?100:ARG(4),ARG(6),skew>=-100&&skew<=100?skew:0};
    }
   }
   else if((a==74||a==79)&&t&&ARG(0)<=(fd_profile?5:4)){
    if(a==74)proc.se_fx=ARG(0);else proc.cv_fx=ARG(0);
   }
   else if(a==10){
    int32_t best=INT32_MIN;
    for(U j=0;j<t;j++)if((int32_t)ARG(j)>best)best=(int32_t)ARG(j);
    f->ret=(U)best;
   }
   else if(a==36&&t>=2){cue.dx=(int32_t)ARG(0);cue.dy=(int32_t)ARG(1);}
   else if(a==35||a==32){if(a==32&&t)proc.frame=ARG(0);proc.who=proc.face=0;cue.dx=cue.dy=0;VM_TRACE("TEXT_RESET proc=%u\n",a);}
   else if((a==38||a==31)&&t&&ARG(0)>0&&ARG(0)<=60000){
    U ms=ARG(0);
    cue.wait_ms=cue.wait_ms>60000-ms?60000:cue.wait_ms+ms;
    VM_TRACE("PAGE_WAIT proc=%u ms=%u\n",a,ms);
   }
   else if(a==57&&t>=2&&ARG(1)>0&&ARG(1)<=16){
    cue.flash_rgb=ARG(0);cue.flashes=ARG(1);
    VM_TRACE("FLASH rgb=%u count=%u\n",cue.flash_rgb,cue.flashes);
   }
   else if(a==75&&t>=2&&ARG(0)==1){
    cue.clip=ARG(1);cue.level=t>3&&ARG(3)<=100?ARG(3):100;
    VM_TRACE("VOICE_CLIP id=%u volume=%u\n",cue.clip,cue.level);
   }
   else if(a==78&&t>=2&&(ARG(0)==1||ARG(0)==0||ARG(0)>8)&&ARG(1)<=100){
    proc.voice_level=cue.level=ARG(1);
#ifdef __SWITCH__
    if(!replaying){script_cv_level=cue.level;if(playing[3])for(int side=0;side<2;side++)audrvVoiceSetMixFactor(&drv,3,channel_gain(3),0,side);}
#endif
   }
   else if(a==30){voice=t?ARG(0):0;}
   else if(a==43){
    CHECK(t>=2);
    U slot=(ARG(0)>>4)&15,id=ARG(1);
    if(fd_profile){
     int index=fd_slot(f->id,ARG(0),1);CHECK(index>=0);
     slot=index;
     if(ARG(0)<16)fd_names[slot]=0;
    }
    Layer *l=layers+slot;
    if(fd_profile&&id==0x80000000u){
     VM_TRACE("FD_KEEP slot=%u prior=%d\n",slot,l->id);
     if(t>2&&ARG(2)!=0x80000000u)l->face=ARG(2);
     if(t>3&&ARG(3)!=0x80000000u)l->variation=ARG(3);
     if(t>=12&&l->visible)for(U j=0;j<6;j++)fd_pose_param(l,j,ARG(j+6));
     break;
    }
    // A new background/event replaces the scene, including its old filters.
    if(slot==0&&id>0&&id<200000){
     l->filter=0;
     for(int j=1;j<16;j++){
      layers[j]=(Layer){.anchor_x=layers[j].anchor_x,.anchor_y=layers[j].anchor_y,.zx=100,.zy=100,.alpha=100};
      move_count[j]=duration[j]=0;
     }
     anim_end=duration[0]>quake_time?duration[0]:quake_time;
    }
    if(!globals[3]&&id>=200001&&id<=200008){
     for(int j=1;j<16;j++)if(j!=slot&&layers[j].id==(int)id){
      layers[j].id=layers[j].visible=layers[j].em=0;
      move_count[j]=duration[j]=0;
     }
    }
    // A solid blackout on the transition plane ends when the next backdrop is committed.
    if(slot==0&&id>0&&layers[5].visible&&layers[5].id==1&&layers[5].alpha==100){
     layers[5].visible=0;move_count[5]=duration[5]=0;
    }
    if(slot==0&&id==1)for(int k=1;k<16;k++)if(layers[k].id>=200000)layers[k].visible=0;
    int new_pose=fd_profile&&(!l->id||l->id/100000!=(int)(id/100000));
    if(new_pose){
     l->anchor_x=640;
     l->anchor_y=id/100000==2?720:360;
    }
    if(!l->initialized||new_pose||(!fd_profile&&t>4&&ARG(4))){
     l->x=l->anchor_x;l->y=l->anchor_y;l->rotation=0;
     l->zx=l->zy=l->alpha=100;l->initialized=1;
     move_count[slot]=duration[slot]=0;
    }
    if(fd_profile&&l->id!=(int)id)l->auto_kill=l->em=0;
    l->id=id;l->visible=id!=0;
    if(fd_profile&&t>=12){
     if(new_pose)l->face=l->variation=0;
     if(ARG(2)!=0x80000000u)l->face=ARG(2);
     if(ARG(3)!=0x80000000u)l->variation=ARG(3);
     for(U j=0;j<6;j++)fd_pose_param(l,j,ARG(j+6));
    }else{
     l->face=t>2?ARG(2):0;l->variation=t>3?ARG(3):0;
    }
    VM_TRACE("CG slot=%u id=%u variation=%u\n",slot,id,l->variation);
   }
   else if(a==45){
    CHECK(t>=3);
    for(U i=0;i<16;i++)if(ARG(0)&(1u<<i)){
     layers[i].anchor_x=(int32_t)ARG(1);layers[i].anchor_y=(int32_t)ARG(2);
    }
   }
   else if(a==46||a==47){
    CHECK(t>=(a==46?3:2));
    Layer *l=layers+((ARG(0)>>4)&15);
    int *fields[]={&l->anchor_x,&l->anchor_y,&l->id,&l->variation,&l->face,&l->x,&l->y,&l->zx,&l->zy,&l->rotation,&l->alpha,&l->x,&l->y};
    U ix=ARG(1);
    if(ix<13){
     int offset=ix==11?l->anchor_x:ix==12?l->anchor_y:0;
     if(a==47)f->ret=(U)*fields[ix]-(U)offset;
     else{
      int v=(int32_t)ARG(2);
      if(ix<5){*fields[ix]=v;if(ix==2)l->visible=v!=0;}
      else set_param(l,ix>=11?ix-11:ix-5,bound_value((int64_t)v+offset,-65536,65536));
     }
    }
   }
   else if(a==49){
    CHECK(t);
    for(int i=0;i<16;i++)if(ARG(0)&(1u<<i)){
     layers[i]=(Layer){.anchor_x=layers[i].anchor_x,.anchor_y=layers[i].anchor_y,.zx=100,.zy=100,.alpha=100,.initialized=1};
     move_count[i]=duration[i]=0;
    }
    anim_end=quake_time;
    for(int i=0;i<16;i++)if(duration[i]>anim_end)anim_end=duration[i];
   }
   else if(a==44){CHECK(t>=1);U flag=ARG(0),slot=(flag>>4)&15;for(U i=1;i+1<t;i+=2){U ix=ARG(i),v=ARG(i+1);set_param(&layers[slot],ix,(int32_t)v);}VM_TRACE("CG_OPT slot=%u pairs=%u\n",slot,(t-1)/2);}
   else if(a==50){
    transition_pattern=t?(int8_t)(ARG(0)&255):0;
    transition_flags=(t>3?ARG(3)&3:0)|(t>4?(ARG(4)&1)<<2:0);
    transition_flags|=8u|((t>2?ARG(2)&65535u:0)<<8);
    transition_ms=script_transition_time(transition_pattern,t>=2?ARG(1):UINT32_MAX);
   }
   else if(a==51){
    CHECK(t>=2);
    if(fd_profile&&t==8){
     U key=ARG(0),mask=key&0xffff;
     if(!(key&0x80000000u)){
      int n=fd_slot(f->id,key,0);if(n<0)break;
      mask=1u<<n;
     }
     for(int slot=0;slot<16;slot++){
      if(!(mask&(1u<<slot))||!layers[slot].id)continue;
     Layer *l=layers+slot,from=*l;
     for(U j=0;j<6;j++)fd_pose_param(l,j,ARG(j+2));
     queue_move(slot,from,ARG(1)&0xffffff);
     }
     break;
    }
    for(int i=0;i<16;i++)if((ARG(0)&(1u<<i))&&layers[i].id){
     Layer from=layers[i];
     for(U j=2;j+1<t;j+=2)set_param(&layers[i],ARG(j),(int32_t)ARG(j+1));
     queue_move(i,from,ARG(1));
    }
   }
   else if(a==53){if(fd_profile)fd_finish_trans();}
   else if(a==56){
    CHECK(t>=4);quake_mask=ARG(0);quake_x=bound_value((int32_t)ARG(1),-256,256);
    quake_y=bound_value((int32_t)ARG(2),-256,256);
    quake_time=ARG(3)?bound_value(ARG(3),1,60000):1000;
    if(anim_end<quake_time)anim_end=quake_time;
   }
   else if(a==60){VM_TRACE("SYNC flag=%u cancel=%u\n",t?ARG(0):0,t>1?ARG(1):0);}
   else if(a==62){
    CHECK(t);audio_bgm=ARG(0);U ms=t>1?ARG(1):0;
    script_level=t>2&&ARG(2)<=100?(int)ARG(2):100;
    if(!replaying)music_play(audio_bgm,ms,script_level);
    VM_TRACE("BGM_PLAY id=%d fade=%u volume=%d\n",audio_bgm,ms,script_level);
   }
   else if(a==63){
    U ms=t?ARG(0):0;audio_bgm=-1;
    if(!replaying)music_ramp(0,ms,1);
    VM_TRACE("BGM_STOP fade=%u\n",ms);
   }
   else if(a==64){
    CHECK(t);script_level=ARG(0)>100?100:(int)ARG(0);
    if(!replaying&&audio_bgm>=0)music_ramp(script_level,t>1?ARG(1):0,0);
    VM_TRACE("BGM_LEVEL %d\n",script_level);
   }
   else if(a>=80&&a<=82){
    CHECK(t>=(a==81?1:2));
    U index=ARG(0);
    for(int ch=BGV_FIRST;ch<AUDIO_COUNT;ch++){
     if(index!=(U)(ch-BGV_FIRST+1)&&(index||a==80))continue;
     if(a==82){
      tracks[ch].level=ARG(1)>100?100:(int)ARG(1);
#ifdef __SWITCH__
      if(!replaying)refresh_mix();
#endif
     }else{
      U vol=a==80&&t>3?ARG(3):100;
      int id=a==80?(int)ARG(1):0;
      tracks[ch]=(Track){id,vol>100?100:(int)vol,id>0};
      if(!replaying)audio_event(ch,id>0?id:-1);
     }
    }
   }
   else if(a==66||a==70){
    int ch=a==66?6:(t?se_channel(ARG(0)):0);
    if(ch&&t>=(a==66?1:2)){
     U volume=a==66?(t>2?ARG(2):100):(t>4?ARG(4):100);
     int id=a==66?ARG(0):ARG(1);
     tracks[ch]=(Track){id,volume>100?100:(int)volume,a==66||(t>2&&ARG(2))};
     if(a==70)audio_se=id;
     if(!replaying)audio_event(ch,id>0?id:-1);
     VM_TRACE("TRACK ch=%d id=%d loop=%d\n",ch,id,tracks[ch].loop);
    }
   }
   else if(a==67||a==71||a==68||a==73){
    int amb=a==67||a==68;
    U track=amb?0:(t?ARG(0):0);
    for(int ch=amb?6:7;ch<=(amb?6:14);ch++){
     if(track&&ch!=se_channel(track))continue;
     if(a==67||a==71){
      tracks[ch]=(Track){0};if(!replaying)audio_event(ch,-1);
     }else if(t>(amb?0:1)){
      U level=amb?ARG(0):ARG(1);tracks[ch].level=level>100?100:(int)level;
#ifdef __SWITCH__
      if(!replaying)refresh_mix();
#endif
     }
    }
   }
   else {
    CHECK(a<256);
    if(fd_profile&&source_proc<256){
     static unsigned char warned[256];
     if(!warned[source_proc]){
      warned[source_proc]=1;
      fprintf(logfile,"FD_PROC_PENDING raw=%u argc=%u scene=%u pc=%u\n",source_proc,t,f->id,pc);
     }
    }
    VM_TRACE("stub %u\n",a);
   }
   }
   break;
  case 45:break;
  default:
   CHECK(f->sp>=2);b=POP();a=POP();
   switch(op){
   case 19:t=a||b;break;case 20:t=a&&b;break;case 22:t=a|b;break;case 23:t=a^b;break;case 24:t=a&b;break;
   case 26:t=a==b;break;case 27:t=a!=b;break;case 28:t=(int32_t)a<(int32_t)b;break;case 29:t=(int32_t)a<=(int32_t)b;break;
   case 30:t=(int32_t)a>(int32_t)b;break;case 31:t=(int32_t)a>=(int32_t)b;break;
   case 32:CHECK(b<32);t=a<<b;break;case 33:CHECK(b<32);t=(int32_t)a>>b;break;case 37:case 38:CHECK(b&&!(a==0x80000000u&&b==UINT32_MAX));t=op==37?(int32_t)a/(int32_t)b:(int32_t)a%(int32_t)b;break;case 34:t=a+b;break;case 35:t=a-b;break;case 36:t=a*b;break;
   default:CHECK(0);
   }PUSH(t);
  }
 }
 return -1;
}
#ifndef __SWITCH__
int main(void){logfile=stdout;if(!start())return 1;for(int i=0;i<3;i++)if(advance()!=1)return 2;return 0;}
#endif





