typedef struct {int id,level,loop;} Track;
static Track tracks[15];
static int se_channel(U n){return n>=1&&n<=8?6+n:0;}
static void reset_tracks(void){memset(tracks,0,sizeof tracks);}
