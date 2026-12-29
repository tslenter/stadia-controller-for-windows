#pragma once
#include <stdint.h>
struct SignalHistory {
 int8_t samples[120]={}; uint8_t cursor=0,count=0;
 void add(int8_t dbm){samples[cursor]=dbm;cursor=(cursor+1)%120;if(count<120)count++;}
 int at(unsigned i) const{return samples[(cursor+120-count+i)%120];}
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
 return int32_t(now-due)>=0 && now-due<3000u && (now-input<80u||now-motor<100u);
}

struct Timing {
 uint32_t sum=0,count=0,delta=0,pairs=0,unusual=0,prev=0;
 void add(uint32_t dt){
  if(!dt||dt>50){if(dt>50&&dt<=250)unusual++;prev=0;return;}
  if(count>=500000){sum/=2;count/=2;delta/=2;pairs/=2;}
  sum+=dt;count++;
  if(prev){delta+=prev>dt?prev-dt:dt-prev;pairs++;}
  prev=dt;
 }
 unsigned rate()const{return sum?uint32_t(uint64_t(count)*10000/sum):0;}
 unsigned jitter()const{return pairs?uint32_t(uint64_t(delta)*100/pairs):0;}
};
struct PowerTrend {
 int start=-1,previous=-1,minutes=-1;
 uint32_t since=0,chargeAt=0;
 bool charging=false,longCharge=false;
 void update(uint32_t now,int level,int state,int usb){
  bool active=state==1||state==4;
  if(active&&!charging)chargeAt=now;
  charging=active;longCharge=active&&now-chargeAt>=10800000u;
  if(level<0||active||usb==1){start=previous=minutes=-1;return;}
  if(start<0||level>previous){start=level;since=now;minutes=-1;}
  previous=level;
  if(start-level>=3&&now-since>=300000u)minutes=int((uint64_t(now-since)*level)/(60000u*(start-level)));
 }
};
