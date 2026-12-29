#pragma once
#include <stdint.h>
#include <string.h>
// One latest command. New commands supersede retries, including pending stops.
struct MotorQueue {
 uint8_t bytes[4]={};
 uint32_t received=0,attempt=0;
 bool pending=false,active=false;
 uint8_t failures=0;
 void reset(){*this=MotorQueue{};}
 void push(const uint8_t* data,uint32_t now){
  memcpy(bytes,data,4);received=now;pending=true;
 }
 bool due(uint32_t now){
  if(active && !pending && now-received>=2500u){memset(bytes,0,4);pending=true;}
  if(!pending)return false;
  if((bytes[1]||bytes[3])&&now-received>=150u)memset(bytes,0,4);
  return now-attempt>=(failures>=4?250u:25u);
 }
 void start(uint32_t now){attempt=now;}
 void result(bool ok){
  if(!ok){if(failures<4)++failures;return;}
  failures=0;
  active=bytes[1]||bytes[3];pending=false;
 }
};
