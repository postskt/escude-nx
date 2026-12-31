typedef struct {int kind,x,y;} Gesture;
enum {TAP=1,SW_LEFT,SW_RIGHT,SW_UP,SW_DOWN};
static Gesture touch_poll(int context,int block){
 static u64 last;
 static int active,cancel,x,y,x0,y0,ctx,moved;
 static U finger;
 HidTouchScreenState samples[17];
 int n=(int)hidGetTouchScreenStates(samples,17);
 Gesture out={0};
 if(active&&(block||ctx!=context))cancel=1;
 for(int i=n-1;i>=0;i--){
  HidTouchScreenState *s=samples+i;
  if(s->sampling_number<=last)continue;
  last=s->sampling_number;
  if(s->count){
   HidTouchState *t=s->touches;
   if(!active){
    active=1;ctx=context;finger=t->finger_id;
    x0=t->x;y0=t->y;moved=0;cancel=block||out.kind;
   }
   x=t->x;y=t->y;
   if(s->count!=1||finger!=t->finger_id||x>=1280||y>=720)cancel=1;
   if(abs(x-x0)>24||abs(y-y0)>24)moved=1;
  }else if(active){
   active=0;
   if(cancel||block||out.kind)continue;
   int dx=x-x0,dy=y-y0;
   int kind=!moved?TAP:0;
   if(abs(dx)>=88&&abs(dx)>abs(dy)*2)kind=dx>0?SW_RIGHT:SW_LEFT;
   if(abs(dy)>=88&&abs(dy)>abs(dx)*2)kind=dy>0?SW_DOWN:SW_UP;
   out=(Gesture){kind,x0,y0};
  }
 }
 return out;
}
