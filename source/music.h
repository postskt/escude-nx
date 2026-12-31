static int track_id[256],track_gain[256],title_track=-1;
static int script_level=100,track_level=70,fade_from,fade_to,fade_stop;
static U music_duration;
static uint64_t music_time;
static float music_level=100;
static void music_map(void){
 FILE *f=fopen(ROOT "music/map.txt","r");
 if(!f)return;
 int id,file,gain,title_flag;
 while(fscanf(f,"%d%d%d%d",&id,&file,&gain,&title_flag)==4){
  if(id<1||id>=256||file<1||file>=256||gain<0||gain>100)continue;
  track_id[id]=file;track_gain[id]=gain;
  if(title_flag)title_track=id;
 }
 fclose(f);
}
static int fade_value(int a,int b,U elapsed,U duration){
 if(!duration||elapsed>=duration)return b;
 return a+(int)(((int64_t)b-a)*elapsed/duration);
}
