#include "Stadia/rumble.h"
#include <cassert>
int main(){
 uint8_t strong[]={0,255,0,180},stop[4]={};
 MotorQueue q;
 q.push(strong,50);assert(q.due(50));q.start(50);q.result(false);
 assert(!q.due(74)&&q.due(75)&&q.bytes[3]==180);
 q.push(stop,77);assert(q.due(77)&&q.bytes[1]==0);
 q.start(77);q.result(true);assert(!q.due(3000));
 q.push(strong,4000);q.start(4000);q.result(true);
 assert(!q.due(6499)&&q.due(6500)&&!q.bytes[1]&&!q.bytes[3]);
 for(int i=0;i<4;i++){q.start(6500+25*i);q.result(false);}
 assert(!q.due(6700)&&q.due(6825));q.reset();assert(!q.due(7000));
 q.push(strong,0xfffffff0);q.start(0xfffffff0);q.result(false);
 assert(!q.due(5)&&q.due(10)&&q.bytes[1]);assert(q.due(150)&&!q.bytes[1]);

 q.reset();q.push(strong,100);q.start(100);q.result(true);
 q.push(strong,150);assert(!q.due(150));q.push(strong,200);assert(q.due(200));
 q.start(200);q.result(true);q.push(stop,205);assert(!q.due(207));assert(q.due(208)&&!q.bytes[1]);
}
