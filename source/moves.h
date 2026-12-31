typedef struct {Layer from,to;U begin,end;} Move;
static Move moves[16][96];
static U move_count[16],duration[16],quake_mask,quake_time,anim_end;
static int quake_x,quake_y;
static void reset_moves(void){
 memset(move_count,0,sizeof move_count);memset(duration,0,sizeof duration);
 quake_mask=quake_time=anim_end=0;
}
static int bound_value(int64_t n,int lo,int hi){return n<lo?lo:n>hi?hi:(int)n;}
static void set_param(Layer *l,U ix,int value){
 int *p=NULL,lo=-65536,hi=65536;
 switch(ix&127){
 case 0:p=&l->x;break;case 1:p=&l->y;break;
 case 2:p=&l->zx;lo=0;hi=1600;break;case 3:p=&l->zy;lo=0;hi=1600;break;
 case 4:p=&l->rotation;break;
 case 5:p=&l->alpha;lo=0;hi=100;break;default:return;
 }
 *p=bound_value((int64_t)value+((ix&128)?*p:0),lo,hi);
}
static void queue_move(int slot,Layer from,U ms){
 U n=move_count[slot];if(ms>60000)ms=60000;
 if(n>=96){moves[slot][95].to=layers[slot];return;}
 Move *m=&moves[slot][move_count[slot]++];
 *m=(Move){from,layers[slot],duration[slot],duration[slot]+ms};
 duration[slot]+=ms;if(anim_end<duration[slot])anim_end=duration[slot];
}
static void sample_moves(Layer *dst,const Layer *end,U ms){
 memcpy(dst,end,sizeof layers);
 for(int i=0;i<16;i++){
  Layer *l=dst+i;
  // Detached layers remain visible only for the duration of their exit motion.
  if(!l->id&&move_count[i]&&ms<duration[i]){
   Layer *last=&moves[i][move_count[i]-1].to;
   if(last->auto_kill)*l=*last;
  }
  for(U j=0;j<move_count[i];j++){
   Move *m=&moves[i][j];if(ms>=m->end||m->to.id!=l->id)continue;
   int64_t t=ms>m->begin?ms-m->begin:0,d=m->end-m->begin;
   if(!d)continue;
#define INTERP(k) l->k=(int)(m->from.k+((int64_t)m->to.k-m->from.k)*t/d)
   INTERP(x);INTERP(y);INTERP(zx);INTERP(zy);INTERP(alpha);
#undef INTERP
   break;
  }
  if(ms<quake_time&&(quake_mask&((1u<<i)|0x20000u))){
   U seed=(ms/32+1)*2654435761u;
   l->x+=(int64_t)((int)(seed&255)-128)*quake_x*(quake_time-ms)/(128*quake_time);
   l->y+=(int64_t)((int)((seed>>8)&255)-128)*quake_y*(quake_time-ms)/(128*quake_time);
  }
 }
}
