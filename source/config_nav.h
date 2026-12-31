static int adjusting,original_value;
static const int text_x[]={0,0,1,1,2,0,2,2,1};
static const int text_y[]={0,1,1,2,1,2,2,0,0};
static int grid_row(int i){return section==4?i:section==0?text_y[i]:i/3>2?2:i/3;}
static int grid_x(int i){
 if(section==4)return 0;
 if(section==1&&i>=6)return 125+251*(i-6);
 return 212+425*(section==0?text_x[i]:i%3);
}
static void move_focus(int k){
 int r=grid_row(item),x=grid_x(item),best=10000,next=item;
 int dir=k&(FL|FU)?-1:1,horiz=k&(FL|FR);
 if(section==4)horiz=0;
 if(!horiz)r=(r+dir+ (section==4?4:3))%(section==4?4:3);
 for(int j=0;j<rows[section];j++){
  if(grid_row(j)!=r)continue;
  int dx=grid_x(j)-x;
  int dist=horiz?(dx*dir+1280)%1280:abs(dx);
  if(horiz&&!dist)continue;
  if(dist<best){best=dist;next=j;}
 }
 item=next;ui_sound(SYS_CURSOR);
}
