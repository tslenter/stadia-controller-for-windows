#include "xinput_pc_mouse.h"
#include "xinput_descriptors.h"
#include "usb_app_drivers.h"
#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <string.h>
struct XiState {
	volatile bool inUse;
	volatile int8_t bond;
	volatile bool txPending;
 // Keep the sample associated with this transfer until the class callback,
 // even if TinyUSB has already cleared its internal endpoint busy bit.
 volatile bool inFlight;
	volatile bool neutralPending;
	volatile bool outRearm;
	uint8_t claimedInterfaces;
	uint8_t rhport;
	uint8_t latest[20];
	CFG_TUD_MEM_ALIGN uint8_t inBuf[32];
	CFG_TUD_MEM_ALIGN uint8_t outBuf[32];
	volatile uint16_t rumbleLow, rumbleHigh;
	volatile unsigned long rumbleMs;
	volatile bool rumblePending;
	volatile int8_t rumbleBond;
	volatile uint8_t player;
};

volatile uint32_t usbSent=0,usbErrors=0;
#include "latency.h"
static Latency latency;
extern void wakePump();
// TIMER4 is reserved exclusively for timing. Separate capture channels
// prevent task preemption from replacing a different task's timestamp.
uint32_t stampUs(unsigned ch){
 NRF_TIMER4->TASKS_CAPTURE[ch]=1;
 return NRF_TIMER4->CC[ch];
}
void clearLatency(){taskENTER_CRITICAL();latency=Latency{};taskEXIT_CRITICAL();}
void reportLatency(){
 taskENTER_CRITICAL();Latency l=latency;taskEXIT_CRITICAL();
 Serial.printf("LATENCY %lu %lu %lu %lu %lu %lu\r\n",l.samples,l.mean(l.sumQueue),l.peakQueue,l.mean(l.sumUsb),l.peakUsb,l.coalesced);
}
static XiState g_xi;
static volatile uint32_t g_xiGeneration;
// Reset callbacks must stop the old RF destination later, never a replacement.
static volatile uint8_t g_stopBonds;
static void xiNeutral(uint8_t *report)
{
	memset(report, 0, 20);
	report[1] = 20;
}

// Only used before attach or after TinyUSB has cancelled endpoint DMA.
static void xiClear(void)
{
	uint32_t pm = __get_PRIMASK();
	__disable_irq();
	if (g_xi.inUse && g_xi.bond >= 0)
		g_stopBonds |= 1u << g_xi.bond;
	g_xiGeneration++;latency.cancel();
	memset(&g_xi, 0, sizeof g_xi);
	g_xi.bond = g_xi.rumbleBond = -1;
	xiNeutral(g_xi.latest);
	xiNeutral(g_xi.inBuf);
	g_xi.neutralPending = true;
	__set_PRIMASK(pm);
}

static void xi_init(void)
{
	xiClear();
}

static bool xi_deinit(void)
{
	xiClear();
	return true;
}

static void xi_reset(uint8_t rhport)
{
	(void)rhport;
	xiClear();
}

static constexpr uint8_t XI_INTERFACE_COUNT = 1;

static uint16_t xi_open(uint8_t rhport, tusb_desc_interface_t const *itf,
			uint16_t max_len)
{
	if (!itf || max_len < sizeof(tusb_desc_interface_t) ||
	    itf->bInterfaceNumber >= XI_INTERFACE_COUNT)
		return 0;
	static const uint16_t starts[] = { 0, 40, 104, 129, 144 };
	uint8_t number = itf->bInterfaceNumber;
	uint16_t start = starts[number];
	uint16_t length = starts[number + 1] - start;
	if (max_len < length || (g_xi.claimedInterfaces & (1u << number)))
		return 0;

	const uint8_t *body = (const uint8_t *)itf;
	const tusb_desc_endpoint_t *epIn = nullptr, *epOut = nullptr;
	uint16_t offset = 0;
	while (offset < length) {
		if (length - offset < 2)
			return 0;
		uint8_t size = body[offset], type = body[offset + 1];
		if (size < 2 || size > length - offset ||
		    size != XINPUT_CONFIG_BODY[start + offset])
			return 0;
		// The fixed personality needs exact interface/endpoint numbers and
		// vendor blobs. Only the security string is allocated by Adafruit.
		for (uint16_t i = offset; i < offset + size; i++) {
			if (start + i != XINPUT_SECURITY_STRING_OFFSET &&
			    body[i] != XINPUT_CONFIG_BODY[start + i])
				return 0;
		}
		if (type == TUSB_DESC_ENDPOINT && number == 0) {
			const tusb_desc_endpoint_t *ep =
				(const tusb_desc_endpoint_t *)(body + offset);
			if (ep->bEndpointAddress == 0x81)
				epIn = ep;
			else if (ep->bEndpointAddress == 0x02)
				epOut = ep;
		}
		offset += size;
	}

	// The accessory interfaces identify the genuine pad layout, but no
	// headset or chatpad is present. Do not open or feed their endpoints;
	// input's reserved bytes stay zero (no accessory-presence flags).
	// Claim separately: older TinyUSB versions bind only the first interface
	// of a returned descriptor span when there is no IAD.
	if (number != 0) {
		g_xi.claimedInterfaces |= 1u << number;
		return length;
	}
	if (!epIn || !epOut)
		return 0;
	if (!usbd_edpt_open(rhport, epIn))
		return 0;
	if (!usbd_edpt_open(rhport, epOut)) {
		usbd_edpt_close(rhport, 0x81);
		return 0;
	}
	g_xi.claimedInterfaces |= 1u << number;
	g_xi.rhport = rhport;
	g_xi.inUse = true;
	g_xi.neutralPending = true;
	g_xi.outRearm =
		!usbd_edpt_xfer(rhport, 0x02, g_xi.outBuf, sizeof g_xi.outBuf);
	return length;
}

static bool xi_ctrl(uint8_t rhport, uint8_t stage,
		    tusb_control_request_t const *request)
{
	(void)rhport;
	(void)stage;
	(void)request;
	return false;
}

static bool xi_xfer(uint8_t rhport, uint8_t ep, xfer_result_t result,
		    uint32_t length)
{
	if (!g_xi.inUse || rhport != g_xi.rhport)
		return false;
	if (ep == 0x81) {
  uint32_t end=stampUs(2);
  taskENTER_CRITICAL();
  latency.finish(result==XFER_RESULT_SUCCESS,end);g_xi.inFlight=false;
		if (result != XFER_RESULT_SUCCESS) {
   // Retry the latest snapshot, not an old DMA buffer or a spurious release.
   ++usbErrors;
   g_xi.txPending = true;
  } else ++usbSent;
  taskEXIT_CRITICAL();
  if(g_xi.txPending||g_xi.neutralPending)wakePump();
		return true;
	}
	if (ep != 0x02)
		return false;
	if (result == XFER_RESULT_SUCCESS) {
		const uint8_t *data = g_xi.outBuf;
		if (length == 8 && data[0] == 0 && data[1] == 8 &&
		    data[2] == 0 && data[5] == 0 && data[6] == 0 &&
		    data[7] == 0) {
			g_xi.rumbleLow = (uint16_t)data[3] * 257u;
			g_xi.rumbleHigh = (uint16_t)data[4] * 257u;
			g_xi.rumbleMs = millis();
			g_xi.rumbleBond = g_xi.bond;
			g_xi.rumblePending = true;
		} else if (length == 3 && data[0] == 1 && data[1] == 3) {
			// 2..5 blink then settle; 6..9 immediately select a player.
			uint8_t led = data[2];
			g_xi.player = led >= 2 && led <= 5 ? led - 1 :
				      led >= 6 && led <= 9 ? led - 5 :
							     0;
		}
	}
	g_xi.outRearm =
		!usbd_edpt_xfer(rhport, ep, g_xi.outBuf, sizeof g_xi.outBuf);
	return true;
}

static const usbd_class_driver_t g_xiDriver = {
#if CFG_TUSB_DEBUG >= 2
	.name = "XINPUT",
#endif
	.init = xi_init,
	.deinit = xi_deinit,
	.reset = xi_reset,
	.open = xi_open,
	.control_xfer_cb = xi_ctrl,
	.xfer_cb = xi_xfer,
	.sof = NULL
};

const usbd_class_driver_t *xinputClassDriver(void)
{
	return &g_xiDriver;
}

class Adafruit_USBD_XInput : public Adafruit_USBD_Interface {
    public:
	uint16_t getInterfaceDescriptor(uint8_t itfnum, uint8_t *buf,
					uint16_t bufsize) override
	{
		constexpr uint16_t length = 40;
		if (!buf)
			return length;
		if (itfnum != 0 || bufsize < length)
			return 0;
		TinyUSBDevice.allocInterface(1);
		TinyUSBDevice.allocEndpoint(TUSB_DIR_IN);
		TinyUSBDevice.allocEndpoint(TUSB_DIR_OUT);
		TinyUSBDevice.allocEndpoint(TUSB_DIR_OUT);
		memcpy(buf, XINPUT_CONFIG_BODY, length);
		return length;
	}
	bool begin()
	{
		return TinyUSBDevice.addInterface(*this);
	}
};

static Adafruit_USBD_XInput g_xinput;
static void xiTxDrain(void)
{
	if (!tud_ready() || !g_xi.inUse)
		return;
	uint32_t generation = g_xiGeneration;
	uint8_t rhport = g_xi.rhport;
	if (g_xi.outRearm && !usbd_edpt_busy(rhport, 0x02) &&
	    usbd_edpt_claim(rhport, 0x02)) {
		g_xi.outRearm = false;
		if (!usbd_edpt_xfer(rhport, 0x02, g_xi.outBuf,
				    sizeof g_xi.outBuf)) {
			if (generation == g_xiGeneration)
				g_xi.outRearm = true;
			usbd_edpt_release(rhport, 0x02);
		}
	}
	if (generation != g_xiGeneration || !g_xi.inUse ||
	    g_xi.inFlight || (!g_xi.txPending && !g_xi.neutralPending) ||
	    usbd_edpt_busy(rhport, 0x81) || !usbd_edpt_claim(rhport, 0x81))
		return;
	uint32_t pm = __get_PRIMASK();
	__disable_irq();
	if (generation != g_xiGeneration) {
		__set_PRIMASK(pm);
		usbd_edpt_release(rhport, 0x81);
		return;
	}
	bool neutral = g_xi.neutralPending;
	if (neutral) {
		xiNeutral(g_xi.inBuf);
		g_xi.neutralPending = false;
	} else {
		memcpy(g_xi.inBuf, g_xi.latest, sizeof g_xi.latest);
		g_xi.txPending = false;
 }
 g_xi.inFlight=true;latency.submit(neutral,stampUs(1));
 __set_PRIMASK(pm);
	if (!usbd_edpt_xfer(rhport, 0x81, g_xi.inBuf, 20)) {
  ++usbErrors;
		pm = __get_PRIMASK();
		__disable_irq();
		if (generation == g_xiGeneration) {
			g_xi.inFlight=false;latency.finish(false,0);
   if (neutral)
				g_xi.neutralPending = true;
			else
				g_xi.txPending = true;
		}
		__set_PRIMASK(pm);
		usbd_edpt_release(rhport, 0x81);
	}
}

static void usbIdentity()
{
	USBDevice.setID(XinputPc::VID, XinputPc::PID);
	USBDevice.setVersion(0x0200);
	USBDevice.setDeviceVersion(0x0190);
	USBDevice.setManufacturerDescriptor("OpenPuck");
	USBDevice.setProductDescriptor("Stadia XInput 1.9 USB Sleep");
	tusb_desc_device_t *device =
		(tusb_desc_device_t *)tud_descriptor_device_cb();
	device->bDeviceClass = 0xef;
	device->bDeviceSubClass = 2;
	device->bDeviceProtocol = 1;
}

extern "C" bool
__real_tud_vendor_control_xfer_cb(uint8_t rhport, uint8_t stage,
				  const tusb_control_request_t *request);
extern "C" bool
__wrap_tud_vendor_control_xfer_cb(uint8_t rhport, uint8_t stage,
				  const tusb_control_request_t *request)
{
	if (request->bRequest == XinputPc::MS_VENDOR_CODE) {
		if (request->bmRequestType != 0xc0 ||
		    request->bRequest != XinputPc::MS_VENDOR_CODE ||
		    request->wIndex != 4 || request->wValue != 0)
			return false;
		if (stage != CONTROL_STAGE_SETUP)
			return true;
		return tud_control_xfer(rhport, request,
					(void *)XinputPc::MS_COMPAT_ID,
					sizeof XinputPc::MS_COMPAT_ID);
	}

	return __real_tud_vendor_control_xfer_cb(rhport, stage, request);
}
#include "shortcuts.h"
static Shortcuts keys;
static Adafruit_USBD_HID keyboard;
static const uint8_t keyboardDesc[]={TUD_HID_REPORT_DESC_KEYBOARD()};
void keysUpdate(uint8_t bits){
 taskENTER_CRITICAL(); keys.update(bits); taskEXIT_CRITICAL();
}
void keysOff(){
 taskENTER_CRITICAL();keys.clear();taskEXIT_CRITICAL();
}
void configureKeys(uint8_t a,uint8_t b,uint8_t c){
 taskENTER_CRITICAL();keys.configure(a,b,c);taskEXIT_CRITICAL();
}
static void keyboardTick(){
 if(!tud_ready() || !keyboard.ready())return;
 uint32_t now=millis();
 taskENTER_CRITICAL();
 uint8_t state=keys.next(now);
 bool change=state!=keys.sent;
 uint8_t report[8];keys.report(state,report);
 taskEXIT_CRITICAL();
 if(!change)return;
 if(keyboard.sendReport(0,report,sizeof(report))){
  taskENTER_CRITICAL();keys.accepted(state,now);taskEXIT_CRITICAL();
 }
}
extern int trayBattery();
extern uint8_t trayFlags();
static Adafruit_USBD_HID meter;
// Vendor page FF52, usage 1. Versioned 8-byte feature, no report ID.
static const uint8_t meterDesc[]={0x06,0x52,0xff,0x09,1,0xa1,1,0x15,0,0x26,0xff,0,0x75,8,0x95,8,0x09,2,0xb1,2,0xc0};
static uint16_t getMeter(uint8_t id,hid_report_type_t type,uint8_t* buf,uint16_t n){
 if(id!=0 || type!=HID_REPORT_TYPE_FEATURE || n<8)return 0;
 int v=trayBattery();
 memcpy(buf,"SXBT",4);buf[4]=2;buf[5]=(uint8_t)v;buf[6]=trayFlags();buf[7]=9;return 8;
}
static volatile uint8_t action=0;
static void setMeter(uint8_t id,hid_report_type_t type,const uint8_t *p,uint16_t n){
 if(!id&&type==HID_REPORT_TYPE_FEATURE&&n==8&&!memcmp(p,"SXCM",4)&&p[4]==1&&
    (p[5]==1||p[5]==2)&&!p[6]&&!p[7])action=p[5];
}
uint8_t takeAction(){
 taskENTER_CRITICAL();uint8_t a=action;action=0;taskEXIT_CRITICAL();return a;
}
void retryUsb(){
 taskENTER_CRITICAL();
 if(g_xi.inUse){g_xi.txPending=true;g_xi.outRearm=true;}
 taskEXIT_CRITICAL();
}
void releasePad(){
 taskENTER_CRITICAL();
 latency.cancel();xiNeutral(g_xi.latest);g_xi.neutralPending=true;g_xi.txPending=false;
 g_xi.rumblePending=false;keys.clear();
 taskEXIT_CRITICAL();wakePump();
}
void startUSB(){
 NRF_TIMER4->TASKS_STOP=1;
 NRF_TIMER4->MODE=TIMER_MODE_MODE_Timer;
 NRF_TIMER4->BITMODE=TIMER_BITMODE_BITMODE_32Bit;
 NRF_TIMER4->PRESCALER=4;
 NRF_TIMER4->TASKS_CLEAR=1;NRF_TIMER4->TASKS_START=1;
 USBDevice.detach();delay(100);
 Serial.end();usbIdentity();g_xinput.begin();Serial.begin(115200);
 keyboard.setStringDescriptor("Stadia Keyboard 1.9");
 keyboard.setReportDescriptor(keyboardDesc,sizeof keyboardDesc);
 keyboard.setPollInterval(2);keyboard.begin();
 meter.setStringDescriptor("Stadia Battery 1.9");
 meter.setPollInterval(64);meter.setReportDescriptor(meterDesc,sizeof meterDesc);
 meter.setReportCallback(getMeter,setMeter);meter.begin();
 USBDevice.attach();
}
void sendPad(const uint8_t *report,uint32_t stamp){
 taskENTER_CRITICAL();
 latency.input(stamp);memcpy(g_xi.latest,report,20);g_xi.txPending=true;
 taskEXIT_CRITICAL();
}
bool motorData(uint8_t *out){
 taskENTER_CRITICAL();
 bool pending=g_xi.rumblePending;
 out[0]=out[2]=0;out[1]=g_xi.rumbleLow>>8;out[3]=g_xi.rumbleHigh>>8;
 g_xi.rumblePending=false;
 taskEXIT_CRITICAL();return pending;
}
static volatile bool recovering=false;
void usbTick(){if(!recovering){xiTxDrain();keyboardTick();}}
void recoverUsb(){
 recovering=true;delay(4);USBDevice.detach();delay(180);USBDevice.attach();recovering=false;
}
