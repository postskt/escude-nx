// Optional procedure bindings. Default dispatch remains the base game.
static unsigned fd_profile,fd_route,fd_string_counts[FD_SCENE_COUNT];
// Script string references are local to the calling scene, not packed slot IDs.
static U fd_names[16],fd_owner[16];
static int fd_slot(U scene,U key,int create){
 if(key<16)return (int)key;
 if((key>>28)!=7)return (key>>4)&15;
 for(int j=1;j<16;j++)if(fd_names[j]==key&&fd_owner[j]==scene)return j;
 if(create)for(int j=15;j>0;j--)if(!layers[j].visible){
  fd_names[j]=key;fd_owner[j]=scene;return j;
 }
 return -1;
}
static U fd_proc(U raw){
 switch(raw){
 case 26:return 29; case 27:return 30;
 case 30:return 33; case 32:return 35; case 35:return 37;
 case 63:return 62; case 64:return 63; case 65:return 64;
 case 68:return 67; case 69:return 68;
 case 71:return 70; case 72:return 71; case 74:return 73;
 // Do not reinterpret unknown FD procedures as unrelated base functions.
 case 28:return 31;case 37:return 38;case 39:return 40;
 case 75:return 74;case 80:return 79;
 case 21:return 24;
 case 13:return 14;
 case 79:return 78;
 default:return raw;
 }
}

static unsigned profile_actor(unsigned index){
 if(fd_profile)return index<sizeof fd_speakers?fd_speakers[index]:0;
 return index<sizeof speaker_actor?speaker_actor[index]:0;
}
static int read_script_profile(FILE *in){
 char profile[12];fd_profile=0;int ok=1;
 if(fscanf(in,"%11s",profile)==1){
  if(strcmp(profile,"FD1"))return 0;
  fd_profile=1;unsigned route;
  ok=fscanf(in,"%u",&route)==1&&route>=1&&route<=FD_ROUTE_COUNT;
  if(ok&&!fd_route)fd_route=route;
  for(int i=0;ok&&i<FD_SCENE_COUNT;i++)ok=fscanf(in,"%u",&fd_string_counts[i])==1;
 }
 return ok;
}
// Return 1 when handled, 0 for common dispatch, -1 for malformed arguments.
static int fd_dispatch(Frame *f,U a,U t){
#define PROFILE_ARG(i) f->s[f->sp-2-(i)]
    if(a==61&&t==2){
     U key=PROFILE_ARG(0),bits=0;
     if(key&0x80000000u)bits=key&0xffff;
     else{
      int n=fd_slot(f->id,key,0);
      if(n>=0)bits=1u<<n;
     }
     for(int n=0;n<16;n++)if((bits&(1u<<n))&&layers[n].id)
       layers[n].auto_kill=!!PROFILE_ARG(1);
     return 1;
    }
    if(a==48&&t==6){
     int slot=fd_slot(f->id,PROFILE_ARG(0),0);
     if(slot<0)return -1;
     Layer *l=layers+slot;
     l->em=PROFILE_ARG(1);
     l->em_x=bound_value((int32_t)PROFILE_ARG(3),-4096,4096);
     l->em_y=bound_value((int32_t)PROFILE_ARG(4),-4096,4096);
     return 1;
    }
    if(a==87){if(t||!fd_route||fd_route>FD_ROUTE_COUNT)return -1;globals[21]=fd_route;return 1;}
    if(a==11&&t==4){
     for(U j=0;j<4;j++)f->ret|=(PROFILE_ARG(j)&255)<<(8*j);
     return 1;
    }
    if(a==38&&t==1&&PROFILE_ARG(0)<10){proc.body[PROFILE_ARG(0)]=1;proc.mouth[PROFILE_ARG(0)]=1;return 1;}
    if(a==41&&t==1){f->ret=0x60000000u|(PROFILE_ARG(0)&65535);return 1;}
    if(a==42&&t>=1){
     int slot=fd_slot(f->id,PROFILE_ARG(0),0);
     if(slot>=0)f->ret=1u<<slot;
     return 1;
    }
    if(a==25&&t==2){proc.auto_flags=(proc.auto_flags&~PROFILE_ARG(0))|(PROFILE_ARG(1)&PROFILE_ARG(0));return 1;}
    if(a==29&&t==1){proc.frame=PROFILE_ARG(0);proc.hide_frame=!PROFILE_ARG(0);return 1;}
#undef PROFILE_ARG
 return 0;
}

// FD cg and path coordinates are relative to the layer origin. An omitted
// field leaves its previous value intact, including on a face-only change.
static void fd_pose_param(Layer *l,U ix,U value){
 if(value==0x80000000u)return;
 if((value>>16)==0x6000){set_param(l,ix|128,(int16_t)value);return;}
 int origin=ix==0?l->anchor_x:ix==1?l->anchor_y:0;
 set_param(l,ix,origin+(int16_t)value);
}
