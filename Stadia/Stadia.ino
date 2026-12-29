#include <Arduino.h>
#include <bluefruit.h>
#include <Adafruit_TinyUSB.h>
#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>
#include "pad.h"
#include "battery.h"
#include "rumble.h"
#include "host.h"
#include "health.h"
extern "C" char* _sbrk(int);
extern "C" unsigned char __HeapLimit[];
extern void recoverUsb();
static TaskHandle_t pumpTask=nullptr,workTask=nullptr;
static SignalHistory history;
extern uint8_t takeAction();
extern void retryUsb(),releasePad();
static Timing timing;
static PowerTrend trend;
static volatile bool manual=false,pendingReconnect=false;
static volatile uint32_t disconnectedAt=0,manualCount=0;
static uint32_t reconnectMs=0,motorFixed=0,softFixed=0,softAt=0,softSent=0,softErrors=0;
static bool soft=false,adaptive=false,testing=false;
static uint32_t testAt=0;
static int strength=0;

static UsbGuard usbGuard;
static volatile uint32_t maxGap=0,planned=0,linkEpoch=0;
static uint32_t recoveries=0,stalls=0,sampleTime=0;
static int signalDb=127,txDb=127;
static volatile bool refreshRequested=false,busy=false;
static volatile uint32_t jobTime=0;
static uint32_t jobEpoch=0;
static uint16_t jobLink=0;
static bool jobMotor=false;
static uint8_t jobBytes[4];
static bool jobOk=false;
static bool waiting=false,jobAlarm=false;

static HostGate host;
static volatile bool radioAllowed=false;
static MotorQueue feedback;
static volatile uint32_t losses=0,lastLoss=0,lastInput=0;
static volatile uint8_t reasonCode=0;
static volatile uint32_t motorErrors=0;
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

extern void startUSB(),usbTick(),sendPad(const uint8_t*,uint32_t);
extern uint32_t stampUs(unsigned);
extern void clearLatency(),reportLatency();
void wakePump(){if(pumpTask)xTaskNotifyGive(pumpTask);}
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
static volatile bool powerPending=false;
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
static volatile bool readable=false;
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
 if(!radioAllowed||connecting||linkId!=BLE_CONN_HANDLE_INVALID)return;
 if(busy){Bluefruit.Scanner.resume();return;}
 uint8_t name[32]={};
 auto &s=Bluefruit.Scanner;
 int n=s.parseReportByType(ad,BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME,name,31);
 if(!n)n=s.parseReportByType(ad,BLE_GAP_AD_TYPE_SHORT_LOCAL_NAME,name,31);
 bool match=known?(saved.addr_type==ad->peer_addr.addr_type && !memcmp(saved.addr,ad->peer_addr.addr,6)):(n>=6&&!memcmp(name,"Stadia",6));
 if(!match){s.resume();return;}
 started=millis();connecting=true;
 ble_gap_conn_params_t params={6,6,0,400}; // 7.5 ms, 4 s supervision
 if(sd_ble_gap_connect(&ad->peer_addr,s.getParams(),&params,CONN_CFG_CENTRAL)!=NRF_SUCCESS && !Bluefruit.Central.connect(&ad->peer_addr)){connecting=false;s.stop();if(radioAllowed)s.start(0);}
}
static void onConnect(uint16_t h){
 started=millis();lastInput=0;asked=false;linkId=h;connecting=false;
}
static void onLost(uint16_t h,uint8_t reason){
 linkEpoch++;
 if(!pendingReconnect){pendingReconnect=true;disconnectedAt=millis();}
 if(!radioAllowed)planned++;else if(manual)manualCount++;else{losses++;reasonCode=reason;lastLoss=millis();}
 manual=false;ready=false;homeDown=steamPending=false;checkedPower=false;charging=wired=0;powerAt=0;battery.clear();batteryDirty=false;notified=-1;readable=false;linkId=BLE_CONN_HANDLE_INVALID;connecting=false;
 releasePad();
 if(radioAllowed&&!busy)Bluefruit.Scanner.start(0);
}
static void input(BLEClientCharacteristic *c,uint8_t *p,uint16_t n){
 uint32_t stamp=stampUs(0);
 uint8_t x[20];
 if(radioAllowed && linkId!=BLE_CONN_HANDLE_INVALID && c->connHandle()==linkId && convert(x,p,n)){
  bool down=x[3]&4;
  if(homeKey!=2)x[3]&=~4;
  if(down&&!homeDown&&homeKey==232){steamTime=millis();steamPending=true;}
  homeDown=down;
  sendPad(x,stamp);frames++;
  uint32_t now=millis(),gap=now-lastInput;
  if(lastInput){timing.add(gap);if(gap>maxGap)maxGap=gap;}else timing.prev=0;
  lastInput=now;
  keysUpdate((p[n==11?2:1]&3)|(down?4:0));wakePump();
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
 txDb=conn->setTxPower(4)?4:127;
 conn->monitorRssi();signalDb=127;strength=0;sampleTime=millis();
 if(pendingReconnect){history.add(127);reconnectMs=millis()-disconnectedAt;pendingReconnect=false;}
 trend=PowerTrend{};testing=false;
 if(!known){
  saved=conn->getPeerAddr();known=true;
  Adafruit_LittleFS_Namespace::File f(InternalFS);
  if(f.open(path,Adafruit_LittleFS_Namespace::FILE_O_WRITE)){f.write((uint8_t*)&saved,sizeof(saved));f.close();}
 }
 return h==linkId;
}
static void pump(void *){
 // Task notifications from BLE and TinyUSB. Timeout covers HID key
 // releases and endpoint retries even when there is no new input.
 for(;;){usbTick();ulTaskNotifyTake(pdTRUE,1);}
}
// Single-flight worker: Bluefruit calls can wait for an ATT response without
// stalling the USB pump, BLE event task, host detection or serial commands.
static void executeJob(){
 jobOk=false;
 if(ready&&radioAllowed&&jobLink==linkId&&jobEpoch==linkEpoch){
  if(jobMotor)jobOk=motor&&motor->write_resp(jobBytes,4)==4;
  else pollBattery(jobLink);
 }
 __DMB();busy=false;
}
static void worker(void*){
 for(;;){ulTaskNotifyTake(pdTRUE,portMAX_DELAY);__DMB();executeJob();}
}
static void submit(uint16_t h,bool rumble){
 jobLink=h;jobEpoch=linkEpoch;jobMotor=rumble;jobTime=millis();
 jobAlarm=false;waiting=busy=true;__DMB();
 if(workTask)xTaskNotifyGive(workTask);else executeJob();
}
static void healthReport(){
 auto c=ready?Bluefruit.Connection(linkId):nullptr;
 uint32_t room=(uint32_t)((uintptr_t)__HeapLimit-(uintptr_t)_sbrk(0));
 Serial.printf("HEALTH %lu %d %u %u %d %lu %u %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu\r\n",
 millis(),c?signalDb:127,c?c->getConnectionInterval():0,c?c->getSupervisionTimeout():0,c?txDb:127,
 losses,reasonCode,usbErrors,motorErrors,maxGap,usbSent,recoveries,stalls,planned,room,
 (unsigned long)(uxTaskGetStackHighWaterMark(NULL)*sizeof(StackType_t)),
 (unsigned long)(pumpTask?uxTaskGetStackHighWaterMark(pumpTask)*sizeof(StackType_t):0),
 (unsigned long)(workTask?uxTaskGetStackHighWaterMark(workTask)*sizeof(StackType_t):0),lastLoss);
 taskENTER_CRITICAL();Timing copy=timing;taskEXIT_CRITICAL();
 Serial.printf("METRICS %u %u %lu %lu %lu %lu %lu %u %d %u %lu\r\n",copy.rate(),copy.jitter(),copy.unusual,reconnectMs,motorFixed,softFixed,manualCount,adaptive,ready?trend.minutes:-1,ready&&trend.longCharge,copy.count);
 reportLatency();
 // One bounded, contiguous CDC write instead of 120 separate USB flushes.
 static char line[6+120*5+3]="SIGNAL";
 unsigned pos=6;
 for(unsigned i=0;i<history.count;i++)pos+=snprintf(line+pos,sizeof(line)-pos," %d",history.at(i));
 line[pos++]='\r';line[pos++]='\n';
 Serial.write((const uint8_t*)line,pos);
}
void setup(){
 startUSB();
 xTaskCreate(pump,"xpad",640,nullptr,TASK_PRIO_HIGH,&pumpTask);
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
 Bluefruit.Central.setConnInterval(6,6);
 Bluefruit.Central.setConnectCallback(onConnect);
 Bluefruit.Central.setDisconnectCallback(onLost);
 Bluefruit.Scanner.restartOnDisconnect(false);
 Bluefruit.Scanner.setRxCallback(scan);
 Bluefruit.Scanner.setInterval(160,120);
 Bluefruit.Scanner.useActiveScan(true);
 xTaskCreate(worker,"gatt",1024,nullptr,1,&workTask);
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
   if(!strcmp(cmd,"REFRESH")&&ready)refreshRequested=true;
   if(!strcmp(cmd,"HEALTH"))healthReport();
   if(!strcmp(cmd,"RESETSTATS")){
    taskENTER_CRITICAL();
    timing=Timing{};lastInput=frames=maxGap=losses=reasonCode=lastLoss=planned=manualCount=usbSent=usbErrors=motorErrors=0;
    taskEXIT_CRITICAL();
    clearLatency();history=SignalHistory{};usbGuard=UsbGuard{};soft=false;
    softFixed=motorFixed=stalls=recoveries=reconnectMs=0;healthReport();
   }
   if(!strcmp(cmd,"TXAUTO 1"))adaptive=true;
   if(!strcmp(cmd,"TXAUTO 0"))adaptive=false;
   if(!strcmp(cmd,"DFU"))enterUf2Dfu();
   if(!strcmp(cmd,"PAIR")&&linkId==BLE_CONN_HANDLE_INVALID){
    InternalFS.remove(path);known=false;
   }
   if(!strcmp(cmd,"STATS"))Serial.printf("uptime=%lu losses=%lu reason=%u lastLoss=%lu lastInput=%lu usbSent=%lu usbErrors=%lu motorErrors=%lu\r\n",millis(),losses,reasonCode,lastLoss,lastInput,usbSent,usbErrors,motorErrors);
   if(!strcmp(cmd,"STATUS"))Serial.printf("Stadia v1.9 saved=%u connecting=%u link=%u ready=%u frames=%lu rumble=%u keys=%u,%u battery=%d raw=%d notify=%d home=%u charge=%u usb=%u\r\n",known,connecting,linkId,ready,frames,ready&&motor,captureKey,assistantKey,ready?trayBattery():-1,ready?int(battery.raw):-1,ready&&millis()-notifiedAt<75000u?int(notified):-1,homeKey,chargeState(),usbState());
  }else if(len<15)cmd[len++]=k;
 }
}
static bool hostActive(){
 bool permitted=host.update(tud_ready(),millis());
 if(!permitted){
  bool first=radioAllowed;
  radioAllowed=false;
  if(Bluefruit.Scanner.isRunning())Bluefruit.Scanner.stop();
  if(connecting){sd_ble_gap_connect_cancel();connecting=false;}
  uint16_t h=linkId;
  if(first){
   uint8_t neutral[20]={0,20},off[4]={};
   releasePad();steamPending=false;
   feedback.reset();
   if(!busy&&ready&&motor&&h!=BLE_CONN_HANDLE_INVALID)motor->write_resp(off,4);
  }
  if(h!=BLE_CONN_HANDLE_INVALID&&h==linkId)Bluefruit.disconnect(h);
  return false;
 }
 if(!radioAllowed){
  if(pendingReconnect)disconnectedAt=millis();
  radioAllowed=true;
  if(linkId==BLE_CONN_HANDLE_INVALID&&!connecting&&!busy)Bluefruit.Scanner.start(0);
 }
 return true;
}
void loop(){
 if(!pumpTask)usbTick();
 // Do not recycle a connection handle while an ATT operation still owns it.
 if(busy&&millis()-jobTime>10000u&&linkId==BLE_CONN_HANDLE_INVALID)NVIC_SystemReset();
 if(!hostActive()){delay(20);return;}
 console();
 uint16_t h=linkId;
 uint32_t now=millis();
 uint32_t elapsed=now-started;
 if(soft){
  if(!ready||!tud_ready())soft=false;
  else if(usbSent!=softSent){softFixed++;soft=false;}
  else if(now-softAt>=1500u&&usbErrors-softErrors>=4){soft=false;recoveries++;recoverUsb();return;}
 }else if(usbGuard.update(now,tud_ready()&&ready,usbSent,usbErrors)){
  soft=true;softAt=now;softSent=usbSent;softErrors=usbErrors;retryUsb();
 }
 if(busy){
  if(!jobAlarm&&ready&&h==jobLink&&linkEpoch==jobEpoch&&now-jobTime>2500u){
   jobAlarm=true;stalls++;Bluefruit.disconnect(h);
  }
  delay(2);return;
 }
 __DMB();
 if(waiting){
  waiting=false;
  if(jobMotor&&jobEpoch==linkEpoch&&ready){
   if(!jobOk)motorErrors++;else if(feedback.failures)motorFixed++;
   feedback.result(jobOk);
  }
 }
 uint8_t request=takeAction();
 if(request==1&&ready&&h!=BLE_CONN_HANDLE_INVALID){
  manual=true;if(!Bluefruit.disconnect(h))manual=false;
  delay(5);return;
 }
 if(h==BLE_CONN_HANDLE_INVALID){
  if(connecting && elapsed>10000){
   sd_ble_gap_connect_cancel();connecting=false;Bluefruit.Scanner.stop();Bluefruit.Scanner.start(0);
  }
  static uint32_t scanCheck=0;
  if(!connecting && millis()-scanCheck>=200u){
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
    refreshRequested=false;
    uint8_t stale[4];motorData(stale);feedback.reset();
    battery.clear();powerPending=false;checkedPower=false;nextBattery=millis()+500;ready=true;
   }
   else Bluefruit.disconnect(h);
  }else if(elapsed>16000)Bluefruit.disconnect(h);
  else if(!asked&&elapsed>(c->bonded()?1000u:250u)){asked=c->requestPairing();}
  delay(10);return;
 }
 if(now-sampleTime>=1000u){
  sampleTime=now;int8_t db=0;uint8_t channel=0;
  signalDb=sd_ble_gap_rssi_get(h,&db,&channel)==NRF_SUCCESS?db:127;
  history.add(signalDb);
  trend.update(now,trayBattery(),chargeState(),usbState());
  int target=adaptive?txDb:4;
  if(adaptive){
   if(signalDb==127)strength=0;
   else if(signalDb < -74)strength=strength>0?-1:strength-1;
   else if(signalDb > -55)strength=strength<0?1:strength+1;
   else strength=0;
   if(strength<=-3)target=4;
   if(strength>=10)target=0;
  }
  auto link=Bluefruit.Connection(h);
  if(link&&target!=txDb&&link->setTxPower(target))txDb=target;

 }
 if(refreshRequested){refreshRequested=false;nextBattery=now;powerPending=true;powerDue=now+250;}
 uint32_t due=powerPending?powerDue:nextBattery;
 if(motor){
  uint8_t m[4];
  if(motorData(m)){testing=false;feedback.push(m,now);}
  else if(request==2&&!feedback.pending&&!feedback.active){
   uint8_t pulse[4]={0,96,0,80};testing=true;testAt=now;feedback.push(pulse,now);
  }else if(testing&&now-testAt>=320u){uint8_t stop[4]={};testing=false;feedback.push(stop,now);}
  if(feedback.due(now) && (int32_t(now-due)<3000 || (!feedback.bytes[1]&&!feedback.bytes[3]&&!feedback.failures))){
   feedback.start(now);memcpy(jobBytes,feedback.bytes,4);
   submit(h,true);delay(1);return;
  }
 }
 // Coalesce incoming battery indications until an idle slot, but cap the
 // delay so continuous gameplay does not starve battery/charge updates.
 static uint32_t dirtySince=0;
 static bool queuedDirty=false;
 if(batteryDirty&&!queuedDirty){dirtySince=now;queuedDirty=true;}
 if(!batteryDirty)queuedDirty=false;
 if((queuedDirty&&!postponeBattery(now,dirtySince,lastInput,feedback.attempt))||
    (int32_t(now-due)>=0&&!postponeBattery(now,due,lastInput,feedback.attempt)))
  submit(h,false);
 delay(1);
}
