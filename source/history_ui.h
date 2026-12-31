static unsigned char read_bits[512][512];
static int read_dirty,review_at,review_top;
static unsigned char review_body[3][1056*240],review_names[3][360*36];
static void read_init(void){
 FILE *f=fopen(WRITE_ROOT "read-v1.bin","rb");
 if(!f)f=fopen(WRITE_ROOT "read-v1.bak","rb");
 if(f){if(fread(read_bits,1,sizeof read_bits,f)!=sizeof read_bits)memset(read_bits,0,sizeof read_bits);fclose(f);}
}
static void read_flush(void){
 if(!read_dirty)return;
 FILE *f=fopen(WRITE_ROOT "read-v1.tmp","wb");if(!f)return;
 int ok=fwrite(read_bits,1,sizeof read_bits,f)==sizeof read_bits;
 if(fclose(f)||!ok)return;
 remove(WRITE_ROOT "read-v1.bak");rename(WRITE_ROOT "read-v1.bin",WRITE_ROOT "read-v1.bak");
 if(!rename(WRITE_ROOT "read-v1.tmp",WRITE_ROOT "read-v1.bin"))read_dirty=0;
 else rename(WRITE_ROOT "read-v1.bak",WRITE_ROOT "read-v1.bin");
}
static int already_read(const Page *page){
 return page->id<512&&page->mid<4096&&(read_bits[page->id][page->mid/8]&(1<<(page->mid%8)));
}
static void mark_read(const Page *page){
 if(page->id>=512||page->mid>=4096||already_read(page))return;
 read_bits[page->id][page->mid/8]|=1<<(page->mid%8);
 if(++read_dirty>=16)read_flush();
}
static void review_select(int at,int last){
 review_at=bound_value(at,0,last);
 review_top=bound_value(review_at-1,0,last>2?last-2:0);
 for(int j=0;j<3;j++){
  memset(review_body[j],0,sizeof review_body[j]);memset(review_names[j],0,sizeof review_names[j]);
  if(review_top+j>last)break;
  Page *q=history+review_top+j;
  read_mask(q->id,q->mid,review_body[j]);
  if(q->name){
   char path[96];snprintf(path,sizeof path,ROOT "name%u.mask",q->name);
   FILE *f=fopen(path,"rb");if(f){fread(review_names[j],1,sizeof review_names[j],f);fclose(f);}
  }
 }
}
static void log_page(U *p,int last){
 blit(p,-3,640,360,1,255);
 for(int j=0;j<3&&review_top+j<=last;j++){
  int top=42+j*207,selected=review_at==review_top+j;
  for(int y=top;y<top+200;y++)for(int x=94;x<1186;x++){
   U *v=p+y*1280+x;
   *v=fx_mix(*v,selected?0xff291245:0xff100a0e,selected?174:134);
   if(selected&&x<99)*v=0xff9291fe;
  }
  for(int y=0;y<36;y++)for(int x=0;x<360;x++){
   int a=review_names[j][360*y+x];if(a)letter(p+(top+y)*1280+158+x,a,a,255,1);
  }
  for(int y=0;y<160;y++)for(int x=0;x<704;x++){
   int a=review_body[j][(y*3/2)*1056+x*3/2];if(a)letter(p+(top+36+y)*1280+164+x,a,a,255,0);
  }
  if(history[review_top+j].cv)crop(p,find_sprite(-2),1080,top+14,0,0,40,32,selected?255:132,0);
 }
 int y=42+570*review_at/(last?last:1);
 for(int j=y;j<y+38;j++)for(int x=1200;x<1205;x++)p[j*1280+x]=0xff9386ed;
}

#include "history_jump_labels.h"

static void history_label(U *frame, const unsigned char *mask, int width, int center, int y) {
    int left = center - width / 2;
    for (int row = 0; row < 32; ++row) {
        for (int x = 0; x < width; ++x) {
            if (mask[row * (width / 8) + x / 8] & (0x80u >> (x % 8)))
                frame[(y + row) * 1280 + left + x] = 0xfff5f5f5;
        }
    }
}

static void history_draw_shortcuts(U *frame, int confirming) {
    for (int y = 651; y < 709; ++y)
        for (int x = 134; x < 1146; ++x)
            frame[y * 1280 + x] = 0xff201e27;
    if(confirming)history_label(frame,history_confirm_keys,history_confirm_keys_width,640,665);
    else history_label(frame,history_keys,history_keys_width,640,665);
}
