#include "Stadia/pad.h"
#include <cassert>
#include <cstdio>
int main(){
 uint8_t input[]={3,8,0,0,128,128,128,128,0,0,0},x[20],*p=input+1;
 assert(!convert(x,p,9));assert(convert(x,input,11));
 for(int i=0;i<20;i++)assert(x[i]==(i==1?20:0));
 int masks[]={0,0,0,0,1024,16,32,128,64,512,256,32768,16384,8192,4096,0};
 for(int i=0;i<16;i++){
 p[1+i/8]=1<<(i%8);assert(convert(x,p,10));assert(x[2]+256*x[3]==masks[i]);p[1+i/8]=0;
 }
 int hats[]={1,9,8,10,2,6,4,5,0};
 for(int h=0;h<=8;h++){p[0]=h;convert(x,p,10);assert(x[2]==hats[h]);}
 for(int a=0;a<4;a++){
 int last=-32769;
 for(int i=0;i<256;i++){
 p[a+3]=i;p[7]=i;p[8]=255-i;
 convert(x,p,10);
 int v=int16_t(x[6+2*a]+256*x[7+2*a]);
 if(a&1)v=-v;
 assert(v>=last&&x[4]==i&&x[5]==255-i);last=v;
 if(i==128)assert(v==0);
 if(i==255)assert(v>=32767);
 }
 }
 puts("PASS");
}
