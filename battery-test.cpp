#include "Stadia/battery.h"
#include "Tray/meter.h"
#include <cassert>
int main(){
 Battery b;
 assert(b.get(true,0)==-1);
 for(unsigned i=0;i<=100;i++){
  b.clear();b.sample(i,1,1000);assert(b.get(true,1000)==-1);
  b.sample(i,1,3500);assert(b.get(true,3500)==int(i));
  assert(b.get(false,3501)==-1);
 }
 b.sample(255,1,4500);b.sample(0,0,4900);
 assert(b.get(true,78499)==100 && b.get(true,78500)==-1);
 b.clear();b.sample(10,1,1500);b.sample(100,1,4000);
 assert(b.get(true,4100)==-1);b.sample(100,1,6500);assert(b.get(true,6500)==100);
 b.sample(10,1,9000);assert(b.get(true,9000)==-1);b.sample(10,1,11500);
 assert(b.get(true,11500)==10);
 b.clear();b.sample(17,1,0xfffff000u);b.sample(17,1,5);assert(b.get(true,25)==17);
 unsigned char buf[]={0,'S','X','B','T',1,0,1,2};
 for(int i=0;i<=255;i++){buf[6]=i;assert(parseMeter(buf,9)==(i<=100?i:i==254?-2:-1));}
 for(int i=0;i<4;i++){
  uint8_t d[]={0,(uint8_t)((i<<5)|1),0};
  assert(parseCharge(d,3)==i&&parseCharge(d,2)==0);
 }
 buf[5]=2;buf[6]=10;buf[7]=1;assert(parseMeter(buf,9)==10);
 buf[1]=0;assert(parseMeter(buf,9)==-3);assert(parseMeter(buf,8)==-3);
}
