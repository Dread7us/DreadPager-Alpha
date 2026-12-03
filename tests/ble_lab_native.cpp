// Host tests execute the same packet builder and session controller as firmware.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
using String=std::string;
using std::max;
uint32_t now=0,lastPaint=0;
bool uiForcePaint=false,energyBenchmark=false,fileShareActive=false;
int autoSurveySeconds=0;
uint32_t millis(){return now;}
struct {bool running=false,scanActive=false;} recon;
bool spectrum=false;
bool spectrumIsRunning(){return spectrum;}
bool spaceNetworkBusy(){return false;}
bool discoveryBusy(){return false;}
struct SerialMock {template<typename... A>void printf(const char *f,A... a){std::printf(f,a...); }void println(){std::puts("");} } Serial;
enum class NimBLETxPowerType{Advertise};
constexpr int BLE_GAP_CONN_MODE_NON=0,BLE_GAP_DISC_MODE_NON=0;
struct NimBLEAdvertisementData {
 std::vector<uint8_t> bytes;
 bool addData(const uint8_t *p,size_t n){if(n>31)return false;bytes.assign(p,p+n);return true;}
};
struct MockScan{bool running=false;bool isScanning(){return running;}};
struct MockAdv{
 bool active=false,failStart=false,failStop=false;int starts=0;uint16_t low=0,high=0;std::vector<uint8_t> bytes;
 bool stop(){if(failStop)return false;active=false;return true;}
 bool isAdvertising(){return active;}
 bool start(){if(failStart)return false;active=true;++starts;return true;}
 bool setAdvertisementData(const NimBLEAdvertisementData &d){bytes=d.bytes;return true;}
 bool setConnectableMode(int mode){assert(mode==0);return true;}
 bool setDiscoverableMode(int mode){assert(mode==0);return true;}
 void enableScanResponse(bool enabled){assert(!enabled);}
 void setMinInterval(uint16_t v){low=v;}void setMaxInterval(uint16_t v){high=v;}
};
struct NimBLEDevice {
 struct Address{std::string toString(){return "02:00:00:00:00:01";}};static Address getAddress(){return Address();}
 static MockAdv adv;static MockScan scan;static int power;
 static MockAdv *getAdvertising(){return &adv;}static MockScan *getScan(){return &scan;}
 static int getPower(NimBLETxPowerType){return power;}
 static bool setPower(int value,NimBLETxPowerType){power=value;return true;}
};
MockAdv NimBLEDevice::adv;MockScan NimBLEDevice::scan;int NimBLEDevice::power=9;
#include "../src/BleLab.h"
int main(){
 // Parse complete BLE AD fields, rather than comparing an implementation copy.
 for(int preset=0;preset<dreadble::PRESET_COUNT;preset++)for(uint32_t seq=0;seq<1000;seq++){
  uint8_t out[33];std::fill(out,out+33,0xa5);size_t n=dreadble::payload(preset,seq,out,31);
  assert(n>0&&n<=31&&out[31]==0xa5&&out[32]==0xa5);
  size_t pos=0;int fields=0;while(pos<n){size_t len=out[pos];assert(len>=1&&pos+len+1<=n);pos+=len+1;++fields;}assert(pos==n&&fields>0);
  uint8_t shortOut[32];std::fill(shortOut,shortOut+32,0xa5);
  assert(dreadble::payload(preset,seq,shortOut,n-1)==0);for(auto b:shortOut)assert(b==0xa5);
  assert(dreadble::payload(preset,seq,nullptr,31)==0);
 }
 uint8_t out[31];assert(dreadble::payload(-1,0,out,31)==0&&dreadble::payload(99,0,out,31)==0);
 assert(!bleLabActive&&!NimBLEDevice::adv.active);
 // Every radio owner blocks startup without powering/transmitting the advertiser.
 bool *owners[]={&energyBenchmark,&fileShareActive,&recon.running,&recon.scanActive,&spectrum,&NimBLEDevice::scan.running};
 for(auto p:owners){*p=true;assert(!bleLabStart()&&!bleLabActive&&!NimBLEDevice::adv.active);*p=false;}
 autoSurveySeconds=30;assert(!bleLabStart());autoSurveySeconds=0;
 // Arming/cancelling does not transmit. Native confirmation is a distinct step.
 bleLabFocus=true;bleLabRow=3;bleLabSelect();assert(bleLabConfirm&&!bleLabActive);assert(bleLabBack()&&!bleLabConfirm&&!bleLabActive);
 // Clock wrap, timer expiry, Back stop, failure cleanup and power restoration.
 now=UINT32_MAX-5000;bleLabDuration=15;bleLabInterval=250;bleLabPreset=dreadble::ALL;
 assert(bleLabStart()&&bleLabActive&&NimBLEDevice::adv.active&&NimBLEDevice::power==0);
 assert(NimBLEDevice::adv.low==400&&NimBLEDevice::adv.high==400);
 now+=249;bleLabTick();assert(bleLabUpdates==1);now+=1;bleLabTick();assert(bleLabUpdates==2);
 for(int i=0;i<58;i++){now+=250;bleLabTick();}assert(bleLabActive);now+=250;bleLabTick();
 assert(!bleLabActive&&!NimBLEDevice::adv.active&&NimBLEDevice::power==9);
 assert(bleLabStart());assert(bleLabBack());assert(!bleLabActive&&!NimBLEDevice::adv.active);
 assert(bleLabStart());bleLabSelect();assert(!bleLabActive&&!NimBLEDevice::adv.active);
 assert(bleLabStart());NimBLEDevice::adv.failStop=true;bleLabStop();assert(bleLabActive&&bleLabStopping&&NimBLEDevice::adv.active);
 int starts=NimBLEDevice::adv.starts;now+=1000;bleLabTick();assert(bleLabActive&&NimBLEDevice::adv.starts==starts);
 NimBLEDevice::adv.failStop=false;now+=250;bleLabTick();assert(!bleLabActive&&!bleLabStopping&&NimBLEDevice::power==9);
 NimBLEDevice::adv.failStart=true;assert(!bleLabStart()&&!bleLabActive&&NimBLEDevice::power==9);NimBLEDevice::adv.failStart=false;
 // All visits Android with both Google service data and Samsung manufacturer data.
 bleLabPreset=dreadble::ALL;assert(bleLabStart());bool google=false,samsung=false;
 for(int i=0;i<12;i++){if(NimBLEDevice::adv.bytes[1]==3)google=true;if(NimBLEDevice::adv.bytes[1]==0xff&&NimBLEDevice::adv.bytes[2]==0x75)samsung=true;now+=250;bleLabTick();}
 assert(google&&samsung);bleLabStop();
 std::puts("PASS: 5000 packet cases; buffer boundaries; radio guards; confirmation; timer wrap; stop/failure cleanup; All rotation.");
}
