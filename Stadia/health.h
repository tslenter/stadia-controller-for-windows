#pragma once
#include <stdint.h>
struct SignalHistory {
 int8_t samples[30]={}; uint8_t cursor=0,count=0;
 void add(int8_t dbm){samples[cursor]=dbm;cursor=(cursor+1)%30;if(count<30)count++;}
 int at(unsigned i) const{return samples[(cursor+30-count+i)%30];}
};
struct UsbGuard {
 bool tracking=false,used=false;
 uint32_t start=0,last=0,base=0,good=0;
 bool update(uint32_t now,bool live,uint32_t sent,uint32_t errors){
  if(!live||sent!=good||!tracking){
   good=sent;base=errors;start=now;tracking=live;return false;
  }
  // Recover only after sustained failed transfers. A quiet host is not a failure.
  if(errors-base<8||now-start<3000u||(used&&now-last<60000u))return false;
  used=true;last=now;tracking=false;return true;
 }
};
inline bool postponeBattery(uint32_t now,uint32_t due,uint32_t input,uint32_t motor){
 return int32_t(now-due)>=0 && now-due<1500u && (now-input<40u||now-motor<75u);
}
