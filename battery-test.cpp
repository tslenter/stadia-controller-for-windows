#include "Stadia/battery.h"
#include <cassert>
int main(){
 Battery b;
 assert(b.get(true,0)==-1);
 for(unsigned i=0;i<=100;i++){
  b.sample(i,1,1000);assert(b.get(true,1000)==int(i));
  assert(b.get(false,1001)==-1);
 }
 b.sample(255,1,1500);b.sample(0,0,1800);
 assert(b.get(true,75999)==100 && b.get(true,76000)==-1);
 b.clear();assert(b.get(true,76001)==-1);
 b.sample(17,1,0xfffffff0u);assert(b.get(true,25)==17);
}
