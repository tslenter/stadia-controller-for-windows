#include <initializer_list>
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

 for(uint32_t start: {0u,0xffff0000u}){
  b.clear();b.sample(17,1,start);b.sample(17,1,start+2500);
  b.sample(18,1,start+30000);b.sample(18,1,start+60000);
  assert(!b.state(0,start+60000));
  b.sample(19,1,start+90000);
  assert(b.state(0,start+90000)==4);
  for(unsigned d=1;d<=3;d++)assert(b.state(d,start+90000)==d);
  assert(!b.state(0,start+165000));
  for(unsigned i=1;i<=20;i++){
   b.sample(19,1,start+90000+i*30000);
   assert(b.state(0,start+90000+i*30000)==(i<20?4:0));
  }
  b.sample(20,1,start+720000);b.sample(21,1,start+750000);
  assert(b.state(0,start+750000)==4);
  b.sample(20,1,start+780000);assert(!b.state(0,start+780000));
  b.sample(21,1,start+810000);b.clear();assert(!b.state(0,start+810001));
  b.sample(98,1,start);b.sample(98,1,start+2500);
  b.sample(99,1,start+30000);b.sample(100,1,start+60000);
  assert(b.get(true,start+60000)==100&&!b.state(0,start+60000));
 }
 assert(meterPower(16|8|4)==4 && meterPower(8|4|1)==1 && meterPower(8)==0);

 for(int raw=0;raw<256;raw++){
  unsigned char data[]={0,(uint8_t)raw,0};
  int source=(raw>>1)&3;
  int usb=source==1?1:source==0?2:0;
  assert(parseWired(data,3)==usb);
  assert(!parseWired(data,2)&&!parseWired(data,8));
  assert(parseCharge(data,3)==((raw>>5)&3));
  for(int flags=0;flags<32;flags++){
   int report=flags|(usb<<5);
   assert(meterUsb(report)==unsigned(usb));
   assert(meterPower(report)==meterPower(flags));
   assert((report&12)==(flags&12));
  }
 }
 b.clear();b.sample(17,1,1);b.sample(17,1,2501);
 b.sample(18,1,30001);b.sample(19,1,60001);
 assert(b.state(0,60001,0)==4&&b.state(0,60001,1)==4&&b.state(0,60001,2)==0);
 assert(b.state(1,60001,1)==1&&b.state(2,60001,1)==2);
}
