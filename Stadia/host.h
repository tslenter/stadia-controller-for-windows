#pragma once
#include <stdint.h>
// Only the state of the USB bus matters. Idle gamepads and closed apps remain connected.
struct HostGate {
 bool awake=false, waiting=false;
 uint32_t since=0;
 bool update(bool usbReady,uint32_t now){
  if(usbReady){waiting=false;awake=true;}
  else if(awake){
   if(!waiting){waiting=true;since=now;}
   if(now-since>=10000u)awake=false;
  }
  return awake;
 }
};
