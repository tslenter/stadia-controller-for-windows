#pragma once
#include <stdint.h>
// One in-flight XInput transfer. Only successful fresh reports count.
// Both clocks start at the BLE input callback, not the physical button.
struct Latency {
 uint64_t sumQueue=0,sumUsb=0;
 uint32_t samples=0,peakQueue=0,peakUsb=0,coalesced=0;
 uint32_t latest=0,origin=0,queued=0;
 bool pending=false,live=false;
 void cancel(){pending=live=false;}
 void input(uint32_t us){if(pending)++coalesced;latest=us;pending=true;}
 void submit(bool neutral,uint32_t now){
  live=!neutral&&pending;
  if(live){origin=latest;queued=now-origin;pending=false;}
 }
 void finish(bool ok,uint32_t now){
  if(!live)return;
  live=false;
  if(!ok){if(!pending){latest=origin;pending=true;}return;}
  uint32_t total=now-origin;
  if(total<queued)return;
  if(samples==0xffffffffu){samples=0;sumQueue=sumUsb=0;}
  samples++;sumQueue+=queued;sumUsb+=total;
  if(queued>peakQueue)peakQueue=queued;
  if(total>peakUsb)peakUsb=total;
 }
 uint32_t mean(uint64_t sum)const{return samples?(uint32_t)((sum+samples/2)/samples):0;}
};
