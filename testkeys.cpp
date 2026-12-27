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
 puts("Key tests OK");
}
