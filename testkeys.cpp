#include "Stadia/shortcuts.h"
#include <cassert>
#include <cstdio>
int main(){
 Shortcuts k;uint8_t r[8];
 for(int i=0;i<256;i++){
  assert(validKey(i)==(i<=1||(i>=4&&i<=164)||(i>=176&&i<=221)||(i>=224&&i<=231)));
  if(!validKey(i))continue;
  for(int side=0;side<2;side++){
   k.clear();k.accepted(0,0);k.configure(side?0:i,side?i:0);
   k.update(1<<side);auto s=k.next(1);k.report(s,r);k.accepted(s,1);
   assert(r[0]==(i==1?8:i>=224?(1<<(i-224)):0));
   assert(r[2]==(i==1?70:i>=224?0:i));
   k.update(1<<side);assert(k.next(50)==(i==1?0:s));
   k.update(0);assert(k.next(80)==0);
  }
 }
 k.configure(4,5);k.update(3);k.report(k.next(100),r);assert(r[2]==4&&r[3]==5);
 k.configure(7,8);k.update(3);assert(k.next(120)==0);
 k.update(0);k.update(3);k.clear();assert(!k.next(150));
 k.configure(227,1);k.update(2);k.update(0);assert(k.next(160)==2);
 uint8_t old[]={0x53,69,227,0x53^69^227};
 assert(decodeMapping(old,4)&&old[1]==69&&old[2]==227&&old[3]==2);
 for(int i=0;i<256;i++){
  uint8_t cfg[]={0x54,1,227,(uint8_t)i,(uint8_t)(0x54^1^227^i)};
  assert(decodeMapping(cfg,5)==(validKey(i)||i==2||i==3||i==232));
  cfg[4]^=1;assert(!decodeMapping(cfg,5));
  if(!validHome(i))continue;
  k.clear();k.accepted(0,0);k.configure(1,227,i);k.update(4);
  k.report(k.next(10),r);
  assert(r[0]==(i==1||i==3?8:i>=224&&i<=231?(1<<(i-224)):0));
  assert(r[2]==(i==1?70:i==3?10:i==2||i>=224?0:i));
  k.update(0);k.accepted(4,11);assert(!k.next(60));
 }
 k.configure(4,5,6);k.report(7,r);assert(r[2]==4&&r[3]==5&&r[4]==6);
 puts("Key tests OK");
}
