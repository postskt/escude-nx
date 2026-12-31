/* Clamp a full-frame event camera once, before placing any expression layers. */
static void fit_event_camera(Layer *l,int slot){
 if(slot!=0||l->id<100000||l->id>=200000||l->zx<=0||l->zy<=0)return;
 // Event assets are flattened to a 1280x720 canvas. Preserve the aspect
 // ratio when converting a wider source-camera shot to this canvas.
 int z=l->zx<l->zy?l->zx:l->zy;
 if(z<100){
  l->zx=(int)((int64_t)l->zx*100/z);
  l->zy=(int)((int64_t)l->zy*100/z);
 }
 int left=640*l->zx/100,top=360*l->zy/100;
 int w=(1280*l->zx+50)/100,h=(720*l->zy+50)/100;
 l->x=bound_value(l->x,1280-w+left,left);
 l->y=bound_value(l->y,720-h+top,top);
}
static void fit_background(Layer *l,int half_w,int half_h){
 if(l->zx<=0||l->zy<=0)return;
 int min_zoom=(64000+half_w-1)/half_w;
 if(l->zx<min_zoom)l->zx=min_zoom;
 if(l->zy<min_zoom)l->zy=min_zoom;
 int dx=half_w*l->zx/100,dy=half_h*l->zy/100;
 int w=(2*half_w*l->zx+50)/100,h=(2*half_h*l->zy+50)/100;
 l->x=bound_value(l->x,1280-w+dx,dx);
 l->y=bound_value(l->y,720-h+dy,dy);
}
