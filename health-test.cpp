#include "Stadia/health.h"
#include <cassert>
int main(){
 SignalHistory h;
 for(int i=0;i<160;i++)h.add(-100+i/2);
 assert(h.count==120&&h.at(0)==-80&&h.at(119)==-21);
 Timing t;t.add(7);t.add(9);t.add(77);t.add(4000);
 assert(t.rate()==1250&&t.jitter()==200&&t.unusual==1);
 PowerTrend p;p.update(0,90,0,0);p.update(300000,87,0,0);assert(p.minutes==145);
 p.update(310000,88,1,1);p.update(11110000,95,1,1);assert(p.longCharge&&p.minutes==-1);
 UsbGuard w;
 assert(!w.update(1,true,1,0));assert(!w.update(90000,true,1,0));
 assert(!w.update(91000,true,2,12));assert(!w.update(93999,true,2,21));
 assert(w.update(94000,true,2,21));
 assert(!w.update(94001,true,2,23));assert(!w.update(99000,true,2,100));
 assert(!w.update(199000,false,2,110));assert(!w.update(201000,true,2,110));
 assert(!w.update(203999,true,2,120));assert(w.update(204000,true,2,120));
 assert(postponeBattery(10000,9999,9992,0));assert(!postponeBattery(11500,10000,11499,0));
 assert(postponeBattery(50,0xfffffff0u,45,0));
 assert(!postponeBattery(10000,9999,8000,9000));
}
