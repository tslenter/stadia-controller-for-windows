#pragma once
#include <stdint.h>
struct Battery {
 volatile int percent=-1,raw=-1,candidate=-1;
 volatile uint32_t last=0,first=0;
 void clear(){percent=raw=candidate=-1;last=first=0;}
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
