#ifdef __aarch64__
#include <arm_neon.h>
// Divide by 255 with the same rounding as (v+127)/255.
static inline uint8x8_t rounded255(uint16x8_t v){
 v=vaddq_u16(v,vdupq_n_u16(128));
 return vshrn_n_u16(vaddq_u16(v,vshrq_n_u16(v,8)),8);
}
static inline void blend8(unsigned char *d,const unsigned char *s,int opacity,U mode,const unsigned char *top,const unsigned char *bot){
 uint8x8x4_t a=vld4_u8(s);
 if(!vmaxv_u8(a.val[3]))return;
 if(mode==0x04000000){
  uint8x8x4_t l=vld4_u8(s-12),r=vld4_u8(s+12),t=vld4_u8(top),b=vld4_u8(bot);
  for(int c=0;c<3;c++){
   uint16x8_t sum=vaddq_u16(vaddl_u8(l.val[c],r.val[c]),vaddl_u8(t.val[c],b.val[c]));
   a.val[c]=vshrn_n_u16(vaddq_u16(sum,vshll_n_u8(a.val[c],2)),3);
  }
 }else if(mode){
  for(int c=0;c<3;c++){
   uint16x8_t v=vmull_u8(a.val[c],vdup_n_u8((mode>>(8*c))&255));
   v=vaddq_u16(v,vdupq_n_u16(1));
   a.val[c]=vshrn_n_u16(vaddq_u16(v,vshrq_n_u16(v,8)),8);
  }
 }
 if(opacity==255&&vminv_u8(a.val[3])==255){vst4_u8(d,a);return;}
 uint8x8_t m=a.val[3];
 if(opacity!=255)m=rounded255(vmull_u8(m,vdup_n_u8(opacity)));
 uint8x8x4_t b=vld4_u8(d);
 for(int c=0;c<3;c++)
  b.val[c]=rounded255(vmlal_u8(vmull_u8(a.val[c],m),b.val[c],vmvn_u8(m)));
 vst4_u8(d,b);
}
#endif
