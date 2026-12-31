static U heard_tracks;
static void heard_init(void){
 FILE *f=fopen(WRITE_ROOT "heard-v1.bin","rb");
 if(f){if(fread(&heard_tracks,sizeof heard_tracks,1,f)!=1)heard_tracks=0;fclose(f);}
}
static void remember_song(int id){
 if(id<3||id>17||!playing[0])return;
 U bit=1u<<(id-3);if(heard_tracks&bit)return;
 heard_tracks|=bit;
 FILE *f=fopen(WRITE_ROOT "heard-v1.bin","wb");
 if(f){fwrite(&heard_tracks,sizeof heard_tracks,1,f);fclose(f);}
}
static uint64_t music_now(void){return armTicksToNs(armGetSystemTick())/1000000ULL;}
static void music_tick(void){
 if(!music_duration)return;
 U elapsed=(U)(music_now()-music_time);
 music_level=fade_value(fade_from,fade_to,elapsed,music_duration);
 refresh_mix();
 if(elapsed>=music_duration){
  music_duration=0;
  if(fade_stop)audio_event(0,-1);
 }
}
static void music_ramp(int level,U ms,int stop){
 fade_from=(int)music_level;fade_to=level;fade_stop=stop;
 music_time=music_now();music_duration=ms<=60000?ms:0;
 if(!music_duration){music_level=level;refresh_mix();if(stop)audio_event(0,-1);}
}
static void music_play(int id,U ms,int level){
 music_duration=0;
 if(id<0){audio_event(0,-1);return;}
 int mapped=id<256&&track_id[id];
 track_level=mapped?track_gain[id]:70;
 music_level=ms?0:level;
 audio_event(0,id);remember_song(mapped?track_id[id]:id);
 music_ramp(level,ms,0);
 fprintf(logfile,"MUSIC id=%d gain=%d level=%d fade=%u\n",id,track_level,level,ms);
}
