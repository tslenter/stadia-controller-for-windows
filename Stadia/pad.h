#pragma once
#include <stdint.h>
#include <string.h>
inline bool convert(uint8_t *r,const uint8_t *p,int n){
 if(n==11 && p[0]==3){p++;n--;}
 if(n!=10)return false;
 memset(r,0,20);r[1]=20;
 const uint8_t hat[]={1,9,8,10,2,6,4,5};
 uint8_t h=p[0]&15,a=p[1],b=p[2];
 r[2]=(h<8?hat[h]:0)|((a&32)>>1)|((a&64)>>1)|(a&128)|((b&1)<<6);
 r[3]=((a&16)>>2)|((b&4)>>2)|(b&2)|((b&64)>>2)|((b&32))|((b&16)<<2)|((b&8)<<4);
 r[4]=p[7];r[5]=p[8];
 for(int i=0;i<4;i++){
  int x=int(p[3+i])-128;if(x< -127)x=-127;if(i&1)x=-x;
  int v=x*(x<0?32768:32767)/127;
  r[6+2*i]=uint8_t(v);r[7+2*i]=uint16_t(v)>>8;
 }
 return true;
}
