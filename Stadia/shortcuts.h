#pragma once
#include <stdint.h>
#include <string.h>
inline bool validKey(unsigned k){
 return k<=1||(k>=4&&k<=164)||(k>=176&&k<=221)||(k>=224&&k<=231);
}
struct Shortcuts {
 uint8_t map[2]={1,227},held=0,pending=0,blocked=0,sent=0;
 uint32_t due=0;
 void update(uint8_t buttons){
  blocked&=buttons;
  buttons&=3&~blocked;
  pending|=buttons&~held;
  held=buttons;
 }
 void clear(){held=pending=blocked=0;due=0;}
 void configure(uint8_t a,uint8_t b){
  blocked|=held;held=pending=0;due=0;map[0]=a;map[1]=b;
 }
 uint8_t next(uint32_t now) const{
  if(sent&&due&&int32_t(now-due)<0)return sent;
  uint8_t mask=pending;
  for(int i=0;i<2;i++)if(map[i]!=1)mask|=held&(1<<i);
  return mask;
 }
 void report(uint8_t state,uint8_t* r)const{
  memset(r,0,8);
  for(int i=0;i<2;i++)if(state&(1<<i)){
   unsigned k=map[i];
   if(!k)continue;
   if(k==1){r[0]|=8;k=70;}
   if(k>=224)r[0]|=1u<<(k-224);
   else if(!r[2])r[2]=k;
   else if(r[2]!=k)r[3]=k;
  }
 }
 void accepted(uint8_t state,uint32_t now){
  sent=state;due=state?now+35:0;pending&=~state;
 }
};
