#include <Arduino.h>
#include <bluefruit.h>
#include <Adafruit_TinyUSB.h>
#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>
#include "pad.h"
#include "battery.h"
#include "rumble.h"
static MotorQueue feedback;
static volatile uint32_t losses=0,lastLoss=0,lastInput=0;
static volatile uint8_t reasonCode=0;
static uint32_t motorErrors=0;
extern volatile uint32_t usbSent,usbErrors;
#include "shortcuts.h"
extern void configureKeys(uint8_t,uint8_t,uint8_t);
static volatile uint8_t homeKey=2;
static volatile bool homeDown=false,steamPending=false;
static volatile uint32_t steamTime=0;
static uint8_t captureKey=1,assistantKey=227;
static const char* mapping="/stadia.keys";
static bool loadMapping(const char* name,uint8_t *data){
 Adafruit_LittleFS_Namespace::File f(InternalFS);
 if(!f.open(name,Adafruit_LittleFS_Namespace::FILE_O_READ))return false;
 int n=f.read(data,5);
 bool ok=decodeMapping(data,n);
 f.close();return ok;
}
static void applyMapping(uint8_t a,uint8_t b,uint8_t c){
 captureKey=a;assistantKey=b;homeKey=c;steamPending=false;configureKeys(a,b,c);
}
static bool storeKeys(unsigned a,unsigned b,unsigned c){
 if(!validKey(a)||!validKey(b)||!validHome(c))return false;
 if(a==captureKey&&b==assistantKey&&c==homeKey)return true;
 const char* temp="/stadia.tmp";
 uint8_t data[5]={0x54,(uint8_t)a,(uint8_t)b,(uint8_t)c,(uint8_t)(0x54^a^b^c)},verify[5]={};
 InternalFS.remove(temp);
 Adafruit_LittleFS_Namespace::File f(InternalFS);
 if(!f.open(temp,Adafruit_LittleFS_Namespace::FILE_O_WRITE))return false;
 bool ok=f.write(data,5)==5;f.close();
 if(!ok||!loadMapping(temp,verify)||memcmp(data,verify,5)||!InternalFS.rename(temp,mapping))return false;
 applyMapping(a,b,c);return true;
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
static BLEClientCharacteristic powerState(0x2bed);
static bool checkedPower=false;
static uint32_t powerDue=0,lastRead=0;
static bool powerPending=false;
static volatile uint8_t charging=0,wired=0;
static volatile uint32_t powerAt=0;
static Battery battery;
static uint8_t usbState(){
 return ready&&millis()-powerAt<75000u?wired:0;
}
static void acceptPower(const uint8_t *data,unsigned size){
 if(size<3||size>7)return;
 wired=parseWired(data,size);
 charging=parseCharge(data,size);
 if(wired==2||charging>=2)battery.rises=0;
 powerAt=millis();
}
static void powerChanged(BLEClientCharacteristic *c,uint8_t *p,uint16_t n){
 if(ready&&linkId!=BLE_CONN_HANDLE_INVALID&&linkId==c->connHandle())acceptPower(p,n);
}
static uint8_t chargeState(){
 uint32_t now=millis();
 return ready?battery.state(now-powerAt<75000u?charging:0,now,usbState()):0;
}
uint8_t trayFlags(){
 bool steam=steamPending&&millis()-steamTime<3000u&&ready&&homeKey==232;
 steamPending=false;
 uint8_t state=chargeState();
 return (state==4?16:state)|(steam?4:0)|(homeKey==232?8:0)|(usbState()<<5);
}

static volatile uint32_t nextBattery=0;
static volatile bool batteryDirty=false;
static bool readable=false;
static volatile int notified=-1;
static volatile uint32_t notifiedAt=0;
int trayBattery(){
 if(!ready)return -2;
 int value=battery.get(true,millis());
 int recent=notified;
 if(value>=0&&recent>=0&&millis()-notifiedAt<75000u&&abs(value-recent)>5)return -1;
 return value;
}
static void batteryChanged(BLEClientCharacteristic *c,uint8_t *p,uint16_t n){
 if(ready && linkId!=BLE_CONN_HANDLE_INVALID && linkId==c->connHandle() && n==1)
  {if(p[0]<=100){notified=p[0];notifiedAt=millis();batteryDirty=true;}}
}
static void pollBattery(uint16_t h){
 if(!ready || h!=linkId)return;
 if(batteryDirty){
  batteryDirty=false;
  if(readable){
   // Coalesce bursts. Keep the existing periodic read as fallback.
   uint32_t now=millis();
   uint32_t wait=now-lastRead>=2500u?0:2500u-(now-lastRead);
   if(int32_t(nextBattery-now)>int32_t(wait))nextBattery=now+wait;
  }
  else if(notified>=0 && level.discovered())battery.sample((uint8_t)notified,1,notifiedAt);
 }
 if(powerPending&&int32_t(millis()-powerDue)>=0){
  powerPending=false;
 if(!checkedPower){
   bool found=powerState.discover();
   if(!ready||h!=linkId)return;
   checkedPower=true;
   if(found&&(powerState.properties()&CHR_PROPS_NOTIFY))powerState.enableNotify();
   powerPending=found;powerDue=millis()+250;return;
  }
 if(powerState.discovered()&&(powerState.properties()&CHR_PROPS_READ)){
  uint8_t data[8]={};
  uint16_t size=powerState.read(data,sizeof data);
  if(!ready||h!=linkId)return;
  acceptPower(data,size);
 }
  return;
 }
 if(int32_t(millis()-nextBattery)<0)return;
 nextBattery=millis()+30000u;
 if(!bas.discovered() && !bas.discover(h))return;
 if(!level.discovered()){
  if(!level.discover())return;
  if(level.properties()&CHR_PROPS_NOTIFY)level.enableNotify();
 }
 if(!powerPending && (!checkedPower||millis()-powerAt>=28000u)){
  powerPending=true;powerDue=millis()+250;
 }
 lastRead=millis();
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
 losses++;reasonCode=reason;lastLoss=millis();
 ready=false;homeDown=steamPending=false;checkedPower=false;charging=wired=0;powerAt=0;battery.clear();batteryDirty=false;notified=-1;readable=false;linkId=BLE_CONN_HANDLE_INVALID;connecting=false;
 uint8_t neutral[20]={0,20};sendPad(neutral);keysOff();
 Bluefruit.Scanner.start(0);
}
static void input(BLEClientCharacteristic *c,uint8_t *p,uint16_t n){
 uint8_t x[20];
 if(linkId!=BLE_CONN_HANDLE_INVALID && c->connHandle()==linkId && convert(x,p,n)){
  bool down=x[3]&4;
  if(homeKey!=2)x[3]&=~4;
  if(down&&!homeDown&&homeKey==232){steamTime=millis();steamPending=true;}
  homeDown=down;
  sendPad(x);frames++;lastInput=millis();
  keysUpdate((p[n==11?2:1]&3)|(down?4:0));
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
 uint8_t cfg[5]={};if(loadMapping(mapping,cfg))applyMapping(cfg[1],cfg[2],cfg[3]);
 Bluefruit.setName("Stadia XInput");
 Bluefruit.Security.setIOCaps(false,false,false);
 Adafruit_LittleFS_Namespace::File f(InternalFS);
 if(f.open(path,Adafruit_LittleFS_Namespace::FILE_O_READ)){known=f.read((uint8_t*)&saved,sizeof(saved))==sizeof(saved);f.close();}
 bas.begin();powerState.begin(&bas);powerState.setNotifyCallback(powerChanged);level.begin(&bas);level.setNotifyCallback(batteryChanged);
 hid.begin();rep1.begin(&hid);rep2.begin(&hid);
 // Short, nonblocking callbacks in the Bluefruit event task. USB sends stay in pump().
 rep1.setNotifyCallback(input,false);rep2.setNotifyCallback(input,false);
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
    unsigned a,b,c;char extra;
    if(sscanf(cmd+4,"%3u %3u %3u%c",&a,&b,&c,&extra)!=3||!storeKeys(a,b,c))Serial.println("MAP ERROR");
    else Serial.printf("MAP OK %u %u %u\r\n",captureKey,assistantKey,homeKey);
   }
   if(!strcmp(cmd,"REFRESH")&&ready){nextBattery=millis();powerPending=true;powerDue=millis()+250;}
   if(!strcmp(cmd,"DFU"))enterUf2Dfu();
   if(!strcmp(cmd,"PAIR")&&linkId==BLE_CONN_HANDLE_INVALID){
    InternalFS.remove(path);known=false;
   }
   if(!strcmp(cmd,"STATS"))Serial.printf("uptime=%lu losses=%lu reason=%u lastLoss=%lu lastInput=%lu usbSent=%lu usbErrors=%lu motorErrors=%lu\r\n",millis(),losses,reasonCode,lastLoss,lastInput,usbSent,usbErrors,motorErrors);
   if(!strcmp(cmd,"STATUS"))Serial.printf("Stadia v1.6 saved=%u connecting=%u link=%u ready=%u frames=%lu rumble=%u keys=%u,%u battery=%d raw=%d notify=%d home=%u charge=%u usb=%u\r\n",known,connecting,linkId,ready,frames,ready&&motor,captureKey,assistantKey,ready?trayBattery():-1,ready?int(battery.raw):-1,ready&&millis()-notifiedAt<75000u?int(notified):-1,homeKey,chargeState(),usbState());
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
  static uint32_t scanCheck=0;
  if(!connecting && millis()-scanCheck>=500u){
   scanCheck=millis();
   if(linkId==BLE_CONN_HANDLE_INVALID&&!Bluefruit.Scanner.isRunning())Bluefruit.Scanner.start(0);
  }
  delay(5);return;
 }
 if(!ready){
  auto c=Bluefruit.Connection(h);
  if(!c){delay(5);return;}
  if(c->secured()){
   if(configurePad(h)&&h==linkId){
    uint8_t stale[4];motorData(stale);feedback.reset();
    battery.clear();powerPending=false;checkedPower=false;nextBattery=millis()+500;ready=true;
   }
   else Bluefruit.disconnect(h);
  }else if(elapsed>16000)Bluefruit.disconnect(h);
  else if(!asked&&elapsed>(c->bonded()?2500u:250u)){asked=c->requestPairing();}
  delay(10);return;
 }
 if(motor){
  uint8_t m[4];
  uint32_t now=millis();
  if(motorData(m))feedback.push(m,now);
  if(feedback.due(now)){
   feedback.start(now);
   bool ok=motor->write_resp(feedback.bytes,4)==4;
   if(!ok)motorErrors++;
   feedback.result(ok);
   delay(2);return;
  }
 }
 pollBattery(h);
 delay(2);
}
