#include "event_rank.h"
static int event_rank(Part p){
 int a=0,b=sizeof event_ranks/sizeof event_ranks[0];
 while(a<b){
  int m=a+(b-a)/2;
  int i=event_ranks[m].id,f=event_ranks[m].face,k=event_ranks[m].image;
  if(i==p.id&&f==p.face&&k==p.image)return event_ranks[m].rank;
  if(i<p.id||(i==p.id&&(f<p.face||(f==p.face&&k<p.image))))a=m+1;
  else b=m;
 }
 return -1;
}
static void order_events(void){
 for(int a=0,b;a<part_count;a=b){
  b=a+1;
  while(b<part_count&&parts[b].id==parts[a].id&&parts[b].face==parts[a].face)b++;
  if(parts[a].id<100000||parts[a].id>=200000||b-a<2)continue;
  int ok=1;
  for(int j=a;j<b;j++)if(event_rank(parts[j])<0){ok=0;break;}
  if(!ok)continue;
  for(int j=a+1;j<b;j++){
   Part p=parts[j];int rank=event_rank(p),t=j;
   while(t>a&&event_rank(parts[t-1])>rank){parts[t]=parts[t-1];t--;}
   parts[t]=p;
  }
 }
}
