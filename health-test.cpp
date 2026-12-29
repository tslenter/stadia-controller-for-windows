#include "Stadia/health.h"
#include <cassert>
#include "Stadia/latency.h"
int main(){
 Latency l;
 l.input(5);l.input(15);l.submit(true,20);l.finish(true,55);
 assert(l.samples==0&&l.pending&&l.coalesced==1);
 l.submit(false,65);l.input(90);l.finish(true,115);
 assert(l.samples==1&&l.peakQueue==50&&l.peakUsb==100);
 l.submit(false,120);l.finish(false,0);l.submit(false,150);l.finish(true,210);
 assert(l.samples==2&&l.mean(l.sumQueue)==55&&l.mean(l.sumUsb)==110);
 l.input(0xfffffff0);l.submit(false,1);l.finish(true,32);
 assert(l.samples==3&&l.peakUsb==120&&l.sumUsb==268);
 l.input(40);l.submit(false,48);l.cancel();l.finish(true,49);assert(l.samples==3);
 l.input(50);l.submit(false,58);l.input(60);l.finish(false,0);l.submit(false,65);l.finish(true,72);
 assert(l.sumUsb==280&&l.samples==4);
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
 assert(postponeBattery(10000,9999,9992,0));assert(!postponeBattery(13000,10000,12999,0));
 assert(postponeBattery(50,0xfffffff0u,45,0));
 assert(!postponeBattery(10000,9999,8000,9000));
}
