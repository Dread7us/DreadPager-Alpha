#pragma once
#include "BlePayload.h"
bool spectrumIsRunning();
bool bleLabFocus=false,bleLabActive=false,bleLabConfirm=false;
bool bleLabStopping=false;
int bleLabRow=0,bleLabPreset=dreadble::WINDOWS,bleLabDuration=30,bleLabInterval=250;
int bleLabSavedPower=0;
uint32_t bleLabStarted=0,bleLabNext=0,bleLabUpdates=0,bleLabErrors=0;
String bleLabMessage="Select preset, then Start / off at boot";
void bleLabStop(const char *reason="Stopped"){
 if(bleLabActive){
  if(!NimBLEDevice::getAdvertising()->stop()){
   ++bleLabErrors;bleLabStopping=true;bleLabNext=millis()+250;
   bleLabMessage="BLE stop error / retrying";lastPaint=0;uiForcePaint=true;return;
  }
  if(!NimBLEDevice::setPower(bleLabSavedPower,NimBLETxPowerType::Advertise))++bleLabErrors;
 }
 bleLabActive=false;bleLabStopping=false;bleLabConfirm=false;bleLabMessage=reason;lastPaint=0;uiForcePaint=true;
 Serial.printf("BLE_TX_STOP updates=%lu errors=%lu reason=%s\n",(unsigned long)bleLabUpdates,(unsigned long)bleLabErrors,reason);
}
bool bleLabUpdate(){
 auto adv=NimBLEDevice::getAdvertising();uint8_t bytes[31];
 // ALL cycles Windows, Apple/macOS, Android, Apple/iOS; Android alternates
 // Google and Samsung on successive Android visits, not merely loop parity.
 uint32_t sequence=bleLabPreset==dreadble::ALL?(bleLabUpdates/4):bleLabUpdates;
 int preset=bleLabPreset==dreadble::ALL?bleLabUpdates%4:bleLabPreset;
 size_t size=dreadble::payload(preset,sequence,bytes,sizeof(bytes));NimBLEAdvertisementData data;
 if(!size||!data.addData(bytes,size)||!adv->stop()||!adv->setAdvertisementData(data)||!adv->start()){++bleLabErrors;return false;}
 ++bleLabUpdates;return true;
}
bool bleLabStart(){
 if(bleLabActive)return !bleLabStopping;
 if(discoveryBusy()||spaceNetworkBusy()||energyBenchmark||fileShareActive||recon.running||recon.scanActive||spectrumIsRunning()||autoSurveySeconds||NimBLEDevice::getScan()->isScanning()){
  bleLabMessage="Stop Wi-Fi/BLE/Spectrum/auto jobs first";bleLabConfirm=false;return false;
 }
 auto adv=NimBLEDevice::getAdvertising();adv->stop();adv->enableScanResponse(false);
 if(!adv->setConnectableMode(BLE_GAP_CONN_MODE_NON)||!adv->setDiscoverableMode(BLE_GAP_DISC_MODE_NON)){
  bleLabMessage="Advertising configuration failed";bleLabConfirm=false;return false;
 }
 bleLabSavedPower=NimBLEDevice::getPower(NimBLETxPowerType::Advertise);
 if(!NimBLEDevice::setPower(0,NimBLETxPowerType::Advertise)){bleLabMessage="BLE power setup failed";bleLabConfirm=false;return false;}
 uint16_t units=uint16_t(bleLabInterval*8/5);adv->setMinInterval(units);adv->setMaxInterval(units);
 bleLabActive=true;bleLabStopping=false;bleLabConfirm=false;bleLabUpdates=bleLabErrors=0;bleLabStarted=millis();bleLabNext=millis()+bleLabInterval;
 if(!bleLabUpdate()){bleLabStop("Advertising start failed");return false;}
 bleLabMessage="Advertising / Back stops immediately";lastPaint=0;uiForcePaint=true;
 Serial.printf("BLE_TX_START preset=%d duration=%d interval=%d power_dbm=0\n",bleLabPreset,bleLabDuration,bleLabInterval);return true;
}
void bleLabTick(){
 if(!bleLabActive)return;
 if(bleLabStopping){if(int32_t(millis()-bleLabNext)>=0)bleLabStop("Stopped after retry");return;}
 if(millis()-bleLabStarted>=uint32_t(bleLabDuration)*1000){bleLabStop("Timer complete");return;}
 if(int32_t(millis()-bleLabNext)>=0){bleLabNext=millis()+bleLabInterval;if(!bleLabUpdate())bleLabStop("Advertising update failed");}
}
void bleLabSelect(){
 if(bleLabActive){bleLabStop();return;}
 if(bleLabConfirm){bleLabStart();return;}
 if(bleLabRow==0)bleLabPreset=(bleLabPreset+1)%dreadble::PRESET_COUNT;
 else if(bleLabRow==1)bleLabDuration=bleLabDuration==15?30:bleLabDuration==30?60:15;
 else if(bleLabRow==2)bleLabInterval=bleLabInterval==100?250:bleLabInterval==250?1000:100;
 else if(bleLabRow==3){bleLabConfirm=true;bleLabMessage="Your nearby test devices only / Press Start";}
 else bleLabFocus=false;
 lastPaint=0;
}
bool bleLabBack(){if(!bleLabFocus&&!bleLabActive)return false;if(bleLabActive)bleLabStop();else if(bleLabConfirm)bleLabConfirm=false;else bleLabFocus=false;lastPaint=0;return true;}
void printBleLabStatus(){Serial.printf("BLE_TX advertising=%d active=%d focus=%d row=%d confirm=%d preset=%d duration=%d interval=%d updates=%lu errors=%lu remaining=%lu\n",NimBLEDevice::getAdvertising()->isAdvertising(),bleLabActive,bleLabFocus,bleLabRow,bleLabConfirm,bleLabPreset,bleLabDuration,bleLabInterval,(unsigned long)bleLabUpdates,(unsigned long)bleLabErrors,(unsigned long)(bleLabActive?max(0L,long(bleLabDuration-(millis()-bleLabStarted)/1000)):0));}
bool bleLabCommand(const String &line){
 if(line=="ble-tx-status"){printBleLabStatus();Serial.printf("BLE_TX_ADDRESS mac=%s\n",NimBLEDevice::getAddress().toString().c_str());}
 else if(line=="ble-tx-stop")bleLabStop();
 else if(line=="ble-tx-preview"){
  for(int preset=0;preset<dreadble::PRESET_COUNT;preset++)for(int sample=0;sample<4;sample++){uint8_t bytes[31];size_t size=dreadble::payload(preset,sample,bytes,sizeof(bytes));Serial.printf("BLE_PAYLOAD preset=%d sequence=%d bytes=%u data=",preset,sample,unsigned(size));for(size_t i=0;i<size;i++)Serial.printf("%02x",bytes[i]);Serial.println();}
 }else return false;return true;
}
