static int quick(int page){return progress_file(WRITE_ROOT "story-quick.dat",page);}
static int panel=-1,has_quick,animate=1;
static int panel_input(int zr,int back,int up,int down,int accept){
 if(zr){panel=panel<0?0:-1;return -2;}
 if(panel<0)return -1;
 if(back){panel=-1;return -2;}
 if(up)panel=(panel+7)%8;
 if(down)panel=(panel+1)%8;
 if(!accept)return -2;
 int action=panel;panel=-1;return action;
}
static void popup(U *p){
 Sprite *atlas=find_sprite(-517);
 crop(p,atlas,-84,0,0,0,438,720,255,0);
 const int cx[]={159,191,179,209,190,209,190,212};
 const int cy[]={118,166,214,265,497,547,595,645};
 for(int i=0;i<8;i++){
  int disabled=(i==3&&!has_quick);
  crop(p,atlas,cx[i]-98,cy[i]-22,438+197*(panel==i?2:1),45*i,197,45,disabled?70:255,0);
 }
}
