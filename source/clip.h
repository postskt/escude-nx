#include <vorbis/vorbisfile.h>
static long decode_clip(FILE *in,short *dst,size_t bytes){
 OggVorbis_File stream;
 if(ov_open_callbacks(in,&stream,NULL,0,OV_CALLBACKS_NOCLOSE)<0)return 0;
 vorbis_info *info=ov_info(&stream,0);
 long result=0;
 if(info&&ov_streams(&stream)==1&&info->channels>=1&&info->channels<=2&&info->rate>=8000&&info->rate<=96000){
  int channels=info->channels,rate=info->rate,section=0;
  short chunk[4096];size_t used=0;int phase=0;
  for(;;){
   long n=ov_read(&stream,(char*)chunk,sizeof chunk,0,2,1,&section);
   if(n<0||n%(2*channels))break;
   if(!n){result=used*2;break;}
   for(long j=0;j<n/2;j+=channels){
    int sample=channels==1?chunk[j]:((int)chunk[j]+chunk[j+1])/2;
    phase+=48000;
    while(phase>=rate){
     if(used>=bytes/2)goto done;
     dst[used++]=sample;phase-=rate;
    }
   }
  }
 }
done:
 ov_clear(&stream);return result;
}
