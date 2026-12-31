enum {OPACITY,SPEED,AUTO_SPEED,SKIP_SPEED,TRANSITIONS,MOTION,SAVE_ASK,LOAD_ASK,MUSIC,SCENE_SE,UI_SE,CV,CUT_VOICE,HISTORY_ASK,KEEP_AUTO,KEEP_SKIP,SKIP_UNREAD,READ_COLOR,SAVE_STAY,OVERWRITE_ASK,ROLE_GAIN,ROLE_MUTE=ROLE_GAIN+10,MASTER=ROLE_MUTE+10,AMBIENT,ALT_OPACITY,SAVE_INFO,SWAP_LR,SWAP_XY,B_MENU,ALT_MODE,SWAP_Z,RESET_ASK,AUTO_FRAME,HSE_GAIN,BGV_GAIN,OPT_COUNT};
#define INITIAL_OPTIONS {25,50,50,50,100,100,100,100,100,100,100,100,100,100,0,0,0,0,100,100,100,100,100,100,100,100,100,100,100,100,[MASTER]=100,[AMBIENT]=100,[ALT_OPACITY]=40,[SAVE_INFO]=100,[RESET_ASK]=100,[AUTO_FRAME]=100,[HSE_GAIN]=100,[BGV_GAIN]=100}
static int opt[OPT_COUNT]=INITIAL_OPTIONS;
#include "voice_profile.h"
#include "sound_profile.h"
static int page_alt;
static int window_option(void){
 return (opt[AUTO_FRAME]?page_alt:opt[ALT_MODE])?ALT_OPACITY:OPACITY;
}
static int role_level(int id){
#ifdef FD_FULL
 // fe_a..fe_i and ma_a..ma_b share the two miscellaneous voice controls.
 unsigned group=(unsigned)id>>16;
 if(group>=11&&group<=21){
  int i=group<=19?8:9;
  return opt[ROLE_MUTE+i]?0:opt[ROLE_GAIN+i];
 }
#endif
 for(int i=0;i<10;i++)if((voice_samples[i]>>16)==(id>>16))
  return opt[ROLE_MUTE+i]?0:opt[ROLE_GAIN+i];
 return 100;
}
static int option_save(void){
 FILE *f=fopen(WRITE_ROOT "settings-v1.tmp","w");if(!f)return 0;
 int ok=1;
 for(int i=0;i<OPT_COUNT;i++)if(fprintf(f,"%d\n",opt[i])<0)ok=0;
 if(fclose(f)||!ok)return 0;
 const char *path=WRITE_ROOT "settings-v1.txt",*backup=WRITE_ROOT "settings-v1.bak";
 remove(backup);rename(path,backup);
 if(rename(WRITE_ROOT "settings-v1.tmp",path)){rename(backup,path);return 0;}
 return 1;
}
static void option_read(void){
 FILE *f=fopen(WRITE_ROOT "settings-v1.txt","r");
 if(!f)f=fopen(WRITE_ROOT "settings-v1.bak","r");
 if(!f)return;
 int temp[OPT_COUNT]=INITIAL_OPTIONS;
 for(int i=0;i<OPT_COUNT;i++){
  int result=fscanf(f,"%d",temp+i);
  if(result==EOF&&i>=HISTORY_ASK&&feof(f))break;
  if(result!=1||temp[i]<0||temp[i]>100){fclose(f);return;}
 }
 fclose(f);
 memcpy(opt,temp,sizeof temp);
}
