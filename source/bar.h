static int bar=-1,auto_mode,locked,voice_level=100;
static const int tools[]={12,13,14,0,1,2,7,3,4,5,6,8,9,10,17,15};
static int bar_input(int zl,int zr,int back,int left,int right,int accept){
 if(zr){bar=-1;return -1;}
 if(zl){panel=-1;bar=bar<0?3:-1;return -2;}
 if(bar<0)return -1;
 if(back){bar=-1;return -2;}
 if(left)bar=(bar+15)%16;
 if(right)bar=(bar+1)%16;
 if(!accept)return -2;
 int result=tools[bar];bar=-1;return result;
}
static void draw_bar(U *p){
 Sprite *icons=find_sprite(-2);
 for(int i=0;i<16;i++){
  int x=i==0?279:i<3?408+40*i:620+(i-3)*49;
  int icon=tools[i];
  if(icon==15&&locked)icon=16;
  int on=(icon==9&&auto_mode==1)||(icon==10&&auto_mode==2);
  crop(p,icons,x,688,icon*40,i==bar?96:on?64:0,40,32,i==bar?255:165,0);
  if(i==bar)for(int y=685;y<688;y++)for(int j=x;j<x+38;j++)p[y*1280+j]=RGBA8_MAXALPHA(255,187,112);
 }
 crop(p,icons,329,688,720,0,112,32,200,0);
 for(int y=701;y<705;y++)for(int x=334;x<334+voice_level;x++)p[y*1280+x]=RGBA8_MAXALPHA(205,73,76);
}
