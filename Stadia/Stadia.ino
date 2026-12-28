#include <Arduino.h>
#include <bluefruit.h>
#include <Adafruit_TinyUSB.h>
#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>
#include "pad.h"
#include "battery.h"
#include "shortcuts.h"
extern void configureKeys(uint8_t,uint8_t);
static uint8_t captureKey=1,assistantKey=227;
static const char* mapping="/stadia.keys";
static bool loadMapping(const char* name,uint8_t *data){
 Adafruit_LittleFS_Namespace::File f(InternalFS);
 if(!f.open(name,Adafruit_LittleFS_Namespace::FILE_O_READ))return false;
 bool ok=f.read(data,4)==4 && data[0]==0x53 && data[3]==(data[0]^data[1]^data[2]) && validKey(data[1]) && validKey(data[2]);
 f.close();return ok;
}
static void applyMapping(uint8_t a,uint8_t b){
 captureKey=a;assistantKey=b;configureKeys(a,b);
}
static bool storeKeys(unsigned a,unsigned b){
 if(!validKey(a)||!validKey(b))return false;
 if(a==captureKey&&b==assistantKey)return true;
 const char* temp="/stadia.tmp";
 uint8_t data[4]={0x53,(uint8_t)a,(uint8_t)b,(uint8_t)(0x53^a^b)},verify[4];
 InternalFS.remove(temp);
 Adafruit_LittleFS_Namespace::File f(InternalFS);
 if(!f.open(temp,Adafruit_LittleFS_Namespace::FILE_O_WRITE))return false;
 bool ok=f.write(data,4)==4;f.close();
 if(!ok||!loadMapping(temp,verify)||memcmp(data,verify,4)||!InternalFS.rename(temp,mapping))return false;
 applyMapping(a,b);return true;
}

extern void startUSB(),usbTick(),sendPad(const uint8_t*);
extern void keysUpdate(uint8_t),keysOff();
extern bool motorData(uint8_t*);
BLEClientService hid(0x1812);
BLEClientCharacteristic rep1(0x2a4d),rep2(0x2a4d);
BLEClientCharacteristic *motor=nullptr;
static ble_gap_addr_t saved;
static volatile bool known=false,ready=false,connecting=false;
static volatile uint16_t linkId=BLE_CONN_HANDLE_INVALID;
static volatile uint32_t started=0,frames=0;
static bool asked=false;
static BLEClientService bas(0x180f);
static BLEClientCharacteristic level(0x2a19);
static Battery battery;
static volatile uint32_t nextBattery=0;
static volatile bool batteryDirty=false;
static bool readable=false;
static volatile int notified=-1;
static volatile uint32_t notifiedAt=0;
int trayBattery(){
 if(!ready)return -2;
 return battery.get(true,millis());
}
static void batteryChanged(BLEClientCharacteristic *c,uint8_t *p,uint16_t n){
 if(ready && linkId!=BLE_CONN_HANDLE_INVALID && linkId==c->connHandle() && n==1)
  {if(p[0]<=100){notified=p[0];notifiedAt=millis();batteryDirty=true;}}
}
static void pollBattery(uint16_t h){
 if(!ready || h!=linkId)return;
 if(batteryDirty){
  batteryDirty=false;
  if(readable)nextBattery=millis();
  else if(notified>=0 && level.discovered())battery.sample((uint8_t)notified,1,notifiedAt);
 }
 if(int32_t(millis()-nextBattery)<0)return;
 nextBattery=millis()+30000u;
 if(!bas.discovered() && !bas.discover(h))return;
 if(!level.discovered()){
  if(!level.discover())return;
  if(level.properties()&CHR_PROPS_NOTIFY)level.enableNotify();
 }
 readable=level.properties()&CHR_PROPS_READ;
 if(ready && h==linkId && readable){
  uint8_t value[2]={255,255};
  uint16_t n=level.read(value,2);
  if(ready && h==linkId){
   battery.sample(value[0],n,millis());
   if(battery.candidate>=0||n!=1||value[0]>100)nextBattery=millis()+2500;
  }
 }
}
static uint32_t lastMotor=0;
static const char* path="/stadia.addr";
static void scan(ble_gap_evt_adv_report_t* ad){
 if(connecting||linkId!=BLE_CONN_HANDLE_INVALID)return;
 uint8_t name[32]={};
 auto &s=Bluefruit.Scanner;
 int n=s.parseReportByType(ad,BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME,name,31);
 if(!n)n=s.parseReportByType(ad,BLE_GAP_AD_TYPE_SHORT_LOCAL_NAME,name,31);
 bool match=known?(saved.addr_type==ad->peer_addr.addr_type && !memcmp(saved.addr,ad->peer_addr.addr,6)):(n>=6&&!memcmp(name,"Stadia",6));
 if(!match){s.resume();return;}
 started=millis();connecting=true;
 if(!Bluefruit.Central.connect(&ad->peer_addr)){connecting=false;s.stop();s.start(0);}
}
static void onConnect(uint16_t h){
 started=millis();asked=false;linkId=h;connecting=false;
}
static void onLost(uint16_t h,uint8_t reason){
 ready=false;battery.clear();batteryDirty=false;notified=-1;readable=false;linkId=BLE_CONN_HANDLE_INVALID;connecting=false;
 uint8_t neutral[20]={0,20};sendPad(neutral);keysOff();
 Bluefruit.Scanner.start(0);
}
static void input(BLEClientCharacteristic *c,uint8_t *p,uint16_t n){
 uint8_t x[20];
 if(linkId!=BLE_CONN_HANDLE_INVALID && c->connHandle()==linkId && convert(x,p,n)){
  sendPad(x);frames++;
  keysUpdate(p[n==11?2:1]&3);
 }
}
static bool configurePad(uint16_t h){
 if(!hid.discover(h))return false;
 Bluefruit.Discovery.discoverCharacteristic(h,rep1,rep2);
 BLEClientCharacteristic *in=nullptr;
 motor=nullptr;
 BLEClientCharacteristic *chars[]={&rep1,&rep2};
 for(auto c:chars)if(c->discovered()){
  if(c->properties()&CHR_PROPS_NOTIFY)in=c;
  else if(c->properties()&CHR_PROPS_WRITE)motor=c;
 }
 if(!in||!in->enableNotify()||h!=linkId)return false;
 auto conn=Bluefruit.Connection(h);
 if(!conn)return false;
 if(!known){
  saved=conn->getPeerAddr();known=true;
  Adafruit_LittleFS_Namespace::File f(InternalFS);
  if(f.open(path,Adafruit_LittleFS_Namespace::FILE_O_WRITE)){f.write((uint8_t*)&saved,sizeof(saved));f.close();}
 }
 return h==linkId;
}
static void pump(void *){
 while(true){usbTick();delay(1);}
}
void setup(){
 startUSB();
 xTaskCreate(pump,"xpad",512,nullptr,2,nullptr);
 Bluefruit.autoConnLed(false);
 if(!Bluefruit.begin(0,1))return;
 uint8_t cfg[4];if(loadMapping(mapping,cfg))applyMapping(cfg[1],cfg[2]);
 Bluefruit.setName("Stadia XInput");
 Bluefruit.Security.setIOCaps(false,false,false);
 Adafruit_LittleFS_Namespace::File f(InternalFS);
 if(f.open(path,Adafruit_LittleFS_Namespace::FILE_O_READ)){known=f.read((uint8_t*)&saved,sizeof(saved))==sizeof(saved);f.close();}
 bas.begin();level.begin(&bas);level.setNotifyCallback(batteryChanged);
 hid.begin();rep1.begin(&hid);rep2.begin(&hid);
 rep1.setNotifyCallback(input);rep2.setNotifyCallback(input);
 Bluefruit.Central.setConnInterval(6,12);
 Bluefruit.Central.setConnectCallback(onConnect);
 Bluefruit.Central.setDisconnectCallback(onLost);
 Bluefruit.Scanner.restartOnDisconnect(false);
 Bluefruit.Scanner.setRxCallback(scan);
 Bluefruit.Scanner.setInterval(160,120);
 Bluefruit.Scanner.useActiveScan(true);
 Bluefruit.Scanner.start(0);
}
static void console(){
 static char cmd[16];static uint8_t len=0;
 while(Serial.available()){
  int k=Serial.read();
  if(k==10||k==13){
   cmd[len]=0;len=0;
   if(!strncmp(cmd,"MAP ",4)){
    unsigned a,b;char extra;
    if(sscanf(cmd+4,"%3u %3u%c",&a,&b,&extra)!=2||!storeKeys(a,b))Serial.println("MAP ERROR");
    else Serial.printf("MAP OK %u %u\r\n",captureKey,assistantKey);
   }
   if(!strcmp(cmd,"REFRESH")&&ready)nextBattery=millis();
   if(!strcmp(cmd,"DFU"))enterUf2Dfu();
   if(!strcmp(cmd,"PAIR")&&linkId==BLE_CONN_HANDLE_INVALID){
    InternalFS.remove(path);known=false;
   }
   if(!strcmp(cmd,"STATUS"))Serial.printf("Stadia v1.2 saved=%u connecting=%u link=%u ready=%u frames=%lu rumble=%u keys=%u,%u battery=%d raw=%d notify=%d\r\n",known,connecting,linkId,ready,frames,ready&&motor,captureKey,assistantKey,battery.get(ready,millis()),ready?int(battery.raw):-1,ready&&millis()-notifiedAt<75000u?int(notified):-1);
  }else if(len<15)cmd[len++]=k;
 }
}
void loop(){
 console();
 uint16_t h=linkId;
 uint32_t elapsed=millis()-started;
 if(h==BLE_CONN_HANDLE_INVALID){
  if(connecting && elapsed>10000){
   sd_ble_gap_connect_cancel();connecting=false;Bluefruit.Scanner.stop();Bluefruit.Scanner.start(0);
  }
  delay(5);return;
 }
 if(!ready){
  auto c=Bluefruit.Connection(h);
  if(!c){delay(5);return;}
  if(c->secured()){
   if(configurePad(h)&&h==linkId){battery.clear();nextBattery=millis()+500;ready=true;lastMotor=0;}
   else Bluefruit.disconnect(h);
  }else if(elapsed>16000)Bluefruit.disconnect(h);
  else if(!asked&&elapsed>(c->bonded()?2500u:250u)){asked=c->requestPairing();}
  delay(10);return;
 }
 static uint32_t sent=0;
 if(motor&&millis()-sent>=25){
  uint8_t m[4]={};
  bool update=motorData(m);
  if(update||(lastMotor&&millis()-lastMotor>2500)){
   sent=millis();
   if(motor->write_resp(m,4)==4)lastMotor=(m[1]||m[3])?millis():0;
  }
 }
 pollBattery(h);
 delay(2);
}
