typedef struct {int who,face,body,mouth,image,x,y,alpha;} FacePart;
static FacePart portraits[5000];
static int portrait_count;
static unsigned char face_body_mask[9][256][3];
static void load_portraits(void){
 FILE *fp=fopen(ROOT "media2/proc-portraits.txt","r");
 if(!fp){fprintf(logfile,"PORTRAIT_TABLE_MISSING\n");return;}
 while(portrait_count<5000){
  FacePart *q=portraits+portrait_count;
  if(fscanf(fp,"%d%d%d%d%d%d%d%d",&q->who,&q->face,&q->body,&q->mouth,&q->image,&q->x,&q->y,&q->alpha)!=8)break;
  if(q->who<1||q->who>8||q->face<0||q->face>255||q->body<1||q->body>4||q->mouth<1||q->mouth>2)continue;
  face_body_mask[q->who][q->face][q->mouth]|=1u<<q->body;
  portrait_count++;
 }
 fclose(fp);
}
static void portrait_draw(U *p,const Cue *c){
 if(c->who<1||c->who>8||c->mouth<1||c->mouth>2||c->face<0||c->face>255)return;
 int body=c->body;
 static int prev_key;
 int signature=c->who*65536+c->face*256+c->body*4+c->mouth;
 if(body<1||body>4||!(face_body_mask[c->who][c->face][c->mouth]&(1u<<body))){
  if(prev_key!=signature)fprintf(logfile,"PORTRAIT_BODY_FALLBACK actor=%d face=%d body=%d\n",c->who,c->face,c->body);
  body=1;
 }
 prev_key=signature;
 int drawn=0;
 for(int i=0;i<portrait_count;i++){
  FacePart *q=portraits+i;
  if(q->who!=c->who||q->face!=c->face||q->body!=body||q->mouth!=c->mouth)continue;
  drawn+=scaled(p,q->image,q->x*90/100,438+q->y*90/100,0,q->alpha,90,90);
 }
 static int last;
 int key=c->who*1000+c->face;
 if(!drawn&&last!=key)fprintf(logfile,"PORTRAIT_MISS %d %d\n",c->who,c->face);
 last=key;
}
