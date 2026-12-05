// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DiscoveryWire.h"
namespace discovery {
constexpr unsigned RemoteSampleLimit=64;
struct RemoteSample {dl_observation data;uint32_t receivedAt=0;char receiver[17]={};};
RemoteSample *remoteSamples=nullptr;unsigned remoteSampleCount=0;int selectedRemote=-1;bool lastTelemetryNew=false;
bool telemetryReady(){if(remoteSamples)return true;void *p=ps_malloc(sizeof(RemoteSample)*RemoteSampleLimit);if(!p)return false;remoteSamples=(RemoteSample*)p;for(unsigned i=0;i<RemoteSampleLimit;i++)new(remoteSamples+i)RemoteSample;return true;}
int remoteSampleFor(Kind kind,const char *key){for(unsigned i=0;i<remoteSampleCount;i++)if(remoteSamples[i].data.kind==unsigned(kind)&&!strcmp(remoteSamples[i].data.identifier,key))return i;return -1;}
uint32_t remoteAge(const RemoteSample &sample){if(sample.data.age_ms==DL_UNKNOWN_AGE)return DL_UNKNOWN_AGE;uint32_t elapsed=millis()-sample.receivedAt;return elapsed>UINT32_MAX-sample.data.age_ms?DL_UNKNOWN_AGE:sample.data.age_ms+elapsed;}
uint8_t receiveTelemetry(const dl_observation &input,const char *receiver){
 lastTelemetryNew=false;uint32_t currentUTC=uint32_t(displayEpoch());if(currentUTC&&input.sample_utc&&input.sample_utc>currentUTC+300)return DL_INVALID;
 if(!ready||!dl_observation_valid(&input)||!strcmp(receiver,"Pager")||!dreadassets::labelValid(receiver,16,true))return DL_INVALID;
 char key[81];if(!dreadassets::normalize(Kind(input.kind),input.identifier,key,sizeof(key))||strcmp(key,input.identifier))return DL_INVALID;
 if(!telemetryReady())return DL_FULL;int index=remoteSampleFor(Kind(input.kind),key);
 if(index>=0){auto &prior=remoteSamples[index].data;if(prior.boot_id==input.boot_id&&input.sequence<=prior.sequence)return input.sequence==prior.sequence?DL_OK:DL_STALE;if(prior.sample_utc&&input.sample_utc&&input.sample_utc<prior.sample_utc)return DL_STALE;}
 else if(remoteSampleCount>=RemoteSampleLimit)return DL_FULL;
 else index=remoteSampleCount++;
 auto &sample=remoteSamples[index];sample.data=input;sample.receivedAt=millis();snprintf(sample.receiver,sizeof(sample.receiver),"%s",receiver);lastTelemetryNew=true;
 String label=input.metrics?String(input.protocol)+" "+String(input.sensor_id,HEX):String(key);if(!strncmp(input.protocol,"test_",5))label="TEST / "+label;
 bool fresh=input.age_ms!=DL_UNKNOWN_AGE&&input.age_ms<=15000;
 // The general observed list records reception provenance. Override its sample
 // clock afterward so cached / queued samples are never advertised as fresh.
 int asset=assetFor(Kind(input.kind),key);uint32_t oldSeen=asset>=0?catalog->assets[asset].lastSeen:0;int oldRSSI=asset>=0?catalog->assets[asset].rssi:-127;char oldReceiver[17]={};if(asset>=0)strcpy(oldReceiver,catalog->assets[asset].lastReceiver);
 observe(Kind(input.kind),key,label,input.rssi_dbm,input.rssi_dbm!=-32768&&fresh,input.metrics?Hint::ProtocolID:Hint::Observed,receiver);
 uint32_t epoch=input.sample_utc;uint32_t now=uint32_t(displayEpoch());if(!epoch&&input.age_ms!=DL_UNKNOWN_AGE&&now>input.age_ms/1000)epoch=now-input.age_ms/1000;
 for(unsigned i=0;i<observedCount;i++)if(observed[i].kind==Kind(input.kind)&&!strcmp(observed[i].key,key)&&!strcmp(observed[i].receiver,receiver)){observed[i].seenAt=millis()-(input.age_ms==DL_UNKNOWN_AGE?86400001:input.age_ms);observed[i].seenUTC=epoch;break;}
 if(asset>=0){auto &a=catalog->assets[asset];if(!oldSeen||(epoch&&epoch>=oldSeen)){a.lastSeen=epoch;a.rssi=input.rssi_dbm==-32768?-127:input.rssi_dbm;}else{a.lastSeen=oldSeen;a.rssi=oldRSSI;strcpy(a.lastReceiver,oldReceiver);}}
 if(logging&&sdReady){File f=SD.open(logPath,FILE_APPEND);if(f){f.printf("%lu,\"companion receiver=%s kind=%u id=%s seq=%lu temp_mC=%ld humidity_permille=%u pressure_Pa=%lu metrics=%u\"\n",(unsigned long)millis(),receiver,unsigned(input.kind),key,(unsigned long)input.sequence,(long)input.temperature_millic,unsigned(input.humidity_permille),(unsigned long)input.pressure_pa,unsigned(input.metrics));f.flush();f.close();}}
 return DL_OK;
}
String remoteSampleText(int index){
 if(index<0||unsigned(index)>=remoteSampleCount)return "No companion readings yet";auto &s=remoteSamples[index];auto &o=s.data;uint32_t age=remoteAge(s);String text=String(s.receiver)+" / "+(age==DL_UNKNOWN_AGE?"sample age unknown":String(age/1000)+"s old")+"\n"+o.identifier;
 if(!strncmp(o.protocol,"test_",5))text="TEST DATA / not actual RF\n"+text;
 if(o.metrics){text+="\n"+String(o.protocol)+" / "+String(o.frequency_hz/1000000.0,3)+" MHz";if(o.metrics&DL_TEMP)text+="\nTemperature "+displayTemperature(o.temperature_millic/1000.0);if(o.metrics&DL_HUMIDITY)text+="\nHumidity "+String(o.humidity_permille/10.0,1)+"%";if(o.metrics&DL_PRESSURE)text+="\nPressure "+(displayPrefs.distance?String(o.pressure_pa/6894.757293,2)+" psi":String(o.pressure_pa/1000.0,2)+" kPa");if(o.metrics&DL_BATTERY)text+="\nSensor battery "+String(o.battery_low?"LOW":"normal");text+="\nDecoder checksum reported by M1";}
 if(o.rssi_dbm!=-32768)text+="\nRSSI "+String(o.rssi_dbm)+" dBm / "+s.receiver;
 text+="\n"+(o.sample_utc?displayStamp(o.sample_utc,true,true):String("Sensor UTC time unavailable"));return text;
}
}
