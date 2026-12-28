#pragma once
#include <stdint.h>
struct Battery {
 volatile int percent=-1;
 volatile uint32_t last=0;
 void clear(){percent=-1;last=0;}
 void sample(uint8_t level,uint16_t size,uint32_t now){
  if(size==1 && level<=100){last=now;percent=level;}
 }
 int get(bool online,uint32_t now) const{
  return online && now-last<75000u ? percent : -1;
 }
};
