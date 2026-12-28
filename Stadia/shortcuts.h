#pragma once
#include <stdint.h>
#include <string.h>
inline bool validKey(unsigned k){
 return k<=1||(k>=4&&k<=164)||(k>=176&&k<=221)||(k>=224&&k<=231);
}
// Stadia only: 2 Guide, 3 Game Bar, 232 Steam via companion.
inline bool validHome(unsigned k){return validKey(k)||k==2||k==3||k==232;}
inline bool decodeMapping(uint8_t *data,int n){
 if(n!=4&&n!=5)return false;
 if(!validKey(data[1])||!validKey(data[2]))return false;
 if(n==4){
  if(data[0]!=0x53||data[3]!=(0x53^data[1]^data[2]))return false;
  data[3]=2;return true;
 }
 return data[0]==0x54&&validHome(data[3])&&data[4]==(0x54^data[1]^data[2]^data[3]);
}
struct Shortcuts {
 uint8_t map[3]={1,227,2},held=0,pending=0,blocked=0,sent=0;
 uint32_t due=0;
 void update(uint8_t buttons){
  blocked&=buttons;
  buttons&=7&~blocked;
  pending|=buttons&~held;
  held=buttons;
 }
 void clear(){held=pending=blocked=0;due=0;}
 void configure(uint8_t a,uint8_t b,uint8_t c=2){
  blocked|=held;held=pending=0;due=0;map[0]=a;map[1]=b;map[2]=c;
 }
 uint8_t next(uint32_t now) const{
  if(sent&&due&&int32_t(now-due)<0)return sent;
  uint8_t mask=pending;
  for(int i=0;i<3;i++)if(map[i]!=1&&map[i]!=3)mask|=held&(1<<i);
  return mask;
 }
 void report(uint8_t state,uint8_t* r)const{
  memset(r,0,8);
  for(int i=0;i<3;i++)if(state&(1<<i)){
   unsigned k=map[i];
   if(!k||k==2||k==232)continue;
   if(k==3){r[0]|=8;k=10;}
   if(k==1){r[0]|=8;k=70;}
   if(k>=224)r[0]|=1u<<(k-224);
   else for(int j=2;j<8;j++){if(r[j]==k)break;if(!r[j]){r[j]=k;break;}}
  }
 }
 void accepted(uint8_t state,uint32_t now){
  sent=state;due=state?now+35:0;pending&=~state;
 }
};
