static void silence_scene(void){
 for(int ch=6;ch<AUDIO_COUNT;ch++)if(playing[ch])audio_event(ch,-1);
}
static void restore_scene(void){
 silence_scene();
 for(int ch=6;ch<AUDIO_COUNT;ch++)if(tracks[ch].id&&tracks[ch].loop)audio_event(ch,tracks[ch].id);
}
