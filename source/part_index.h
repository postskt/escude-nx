#pragma once
// Bucket chains refer to the original array. Reverse insertion preserves draw order.
enum { PART_LIMIT=32768, PART_BUCKETS=16384 };
static int part_heads[PART_BUCKETS],part_next[PART_LIMIT];
static unsigned part_bucket(int id){
 return ((unsigned)id*2654435761u)>>18;
}
static void index_parts(void){
 memset(part_heads,0,sizeof part_heads);
 for(int i=part_count;i-->0;){
  unsigned b=part_bucket(parts[i].id);
  part_next[i]=part_heads[b];
  part_heads[b]=i+1;
 }
}
static int next_part(int link,int id,int face,int any_face){
 for(;link;link=part_next[link-1]){
  const Part *p=&parts[link-1];
  if(p->id==id&&(any_face||p->face==face))return link-1;
 }
 return -1;
}
static int first_part(int id,int face){
 return next_part(part_heads[part_bucket(id)],id,face,0);
}
static int has_image_parts(int id){
 return next_part(part_heads[part_bucket(id)],id,0,1)>=0;
}
#define EACH_PART(i,id_,face_) for(int i=first_part((id_),(face_));i>=0;i=next_part(part_next[i],(id_),(face_),0))
