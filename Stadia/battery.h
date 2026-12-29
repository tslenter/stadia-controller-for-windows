#pragma once
#include <stdint.h>
struct Battery {
 volatile int percent=-1,raw=-1,candidate=-1;
 volatile uint32_t last=0,first=0;
 volatile uint8_t rises=0;
 volatile uint32_t lastRise=0;
 static constexpr uint32_t window=600000u;
 uint8_t state(uint8_t direct,uint32_t now,uint8_t wired=0) const{
  if(direct)return direct;
  if(wired==2)return 0;
  int level=get(true,now);
  return level>=0 && level<100 && rises>=2 && now-lastRise<window ? 4 : 0;
 }
 void clear(){rises=0;lastRise=0;percent=raw=candidate=-1;last=first=0;}
 void sample(uint8_t level,uint16_t size,uint32_t now){
  if(size!=1||level>100)return;
  raw=level;
  int diff=(int)level-percent;
  if(percent<0 || now-last>=75000u || diff>5 || diff< -5){
   if(candidate<0 || (int)level-candidate>1 || candidate-(int)level>1 || now-first>45000u){
    candidate=level;first=now;return;
   }
   if(now-first<1000u)return;
  }
  if(percent<0 || now-last>=75000u || diff<0 || level==100)rises=0;
  else {
   if(now-lastRise>=window)rises=0;
   if(diff>0){if(rises<2)++rises;lastRise=now;}
  }
  candidate=-1;last=now;percent=level;
 }
 int get(bool online,uint32_t now) const{
  return online && candidate<0 && now-last<75000u ? percent : -1;
 }
};

// GATT Battery Level Status: flags, then LE Power State bits 5..6.
inline uint8_t parseCharge(const uint8_t *p,unsigned n){
 return n>=3 && n<=7 ? ((p[1]>>5)&3) : 0;
}

// GATT 0x2BED. Map the wired power field to 0 unknown, 1 present, 2 absent.
// Never infer cable presence from changes in percentage or the dongle supply.
inline uint8_t parseWired(const uint8_t *p,unsigned n){
 if(n<3||n>7)return 0;
 unsigned source=(p[1]>>1)&3;
 return source==0?2:source==1?1:0;
}
