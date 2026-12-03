// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
// Debug output must never hold the UI hostage to USB host backpressure.
// Keep a reference before the local Serial alias below; vendor libraries are
// included before this header and retain their normal SDK transport.
using DreadHardwareSerialType=decltype(Serial);
inline DreadHardwareSerialType &dreadHardwareSerial=Serial;
inline unsigned dreadSerialReplyDepth=0;
struct DreadSerialReplyScope {DreadSerialReplyScope(){++dreadSerialReplyDepth;}~DreadSerialReplyScope(){--dreadSerialReplyDepth;}};
class DreadSerialPort:public Print {
public:
 using Print::write;
 size_t write(uint8_t byte)override{return write(&byte,1);}
 size_t write(const uint8_t *data,size_t size)override{
  size_t sent=0;uint32_t progress=millis();
  do {int room=dreadHardwareSerial.availableForWrite();
   if(room>0){size_t wrote=dreadHardwareSerial.write(data+sent,min(size-sent,size_t(room)));if(wrote){sent+=wrote;progress=millis();}}
   if(!dreadSerialReplyDepth||sent==size)break;
   if(millis()-progress>=2000)break;delay(1);
  }while(sent<size);
  return sent;
 }
 int available(){return dreadHardwareSerial.available();}
 int read(){return dreadHardwareSerial.read();}
 int peek(){return dreadHardwareSerial.peek();}
 int availableForWrite(){return dreadHardwareSerial.availableForWrite();}
 explicit operator bool()const{return bool(dreadHardwareSerial);}
 void begin(unsigned long baud){dreadHardwareSerial.begin(baud);}
 size_t setTxBufferSize(size_t size){return dreadHardwareSerial.setTxBufferSize(size);}
 void setTxTimeoutMs(uint32_t ms){dreadHardwareSerial.setTxTimeoutMs(ms);}
 // Shutdown already has a short explicit grace delay. Debug data may be
 // dropped when no host reads it; flushing must not prevent power-off.
 void flush(){}
};
inline DreadSerialPort dreadSerial;
#undef Serial
#define Serial dreadSerial
inline bool dreadSerialWriteAll(const uint8_t *data,size_t size,uint32_t stallMs=2000){
 uint32_t progress=millis();while(size){int room=Serial.availableForWrite();
  if(room>0){size_t wrote=Serial.write(data,min(size,min(size_t(room),size_t(512))));if(wrote){data+=wrote;size-=wrote;progress=millis();continue;}}
  if(millis()-progress>=stallMs)return false;delay(1);
 }return true;
}
inline bool dreadSerialText(const char *text){return dreadSerialWriteAll((const uint8_t*)text,strlen(text));}
