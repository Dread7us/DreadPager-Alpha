// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <new>
#include "AssetCatalog.h"
namespace discovery {
using dreadassets::Kind;using dreadassets::Hint;using dreadassets::Asset;
constexpr unsigned MaxObserved=192;
struct Observation {Kind kind=Kind::WiFiAP;Hint hint=Hint::Observed;char key[81]={},label[49]={},receiver[17]={};int rssi=-127;bool hasSignal=false;uint32_t seenAt=0,seenUTC=0;};
dreadassets::Catalog *catalog=nullptr,*staging=nullptr;dreadassets::CsvFields *csvFields=nullptr;char *fileBuffer=nullptr;Observation *observed=nullptr;
unsigned observedCount=0;int pinnedObservation=-1;bool ready=false,dirty=false,storageBlocked=false,usingBackup=false,catalogDamaged=false;uint32_t lastSave=0;
String message="Name devices to recognize them later";
const char *folder="/DreadPagerAlpha/discovery",*catalogPath="/DreadPagerAlpha/discovery/devices.csv",*previousPath="/DreadPagerAlpha/discovery/devices.previous.csv",*temporaryPath="/DreadPagerAlpha/discovery/devices.new.csv";
bool readCatalog(const char *path,dreadassets::Catalog &target,bool sealed=true){if(!sdReady||!fileBuffer||!csvFields)return false;File f=SD.open(path,FILE_READ);if(!f||f.isDirectory()||f.size()>dreadassets::MaxFileBytes){if(f)f.close();return false;}size_t bytes=f.size();bool ok=f.read((uint8_t*)fileBuffer,bytes)==bytes;f.close();return ok&&dreadassets::parseCSV(fileBuffer,bytes,target,*csvFields,sealed);}
bool damagedName(String &path){for(unsigned i=0;i<100;i++){path=String(folder)+"/devices.damaged-"+String(i)+".csv";if(!SD.exists(path))return true;}return false;}
bool commit(const dreadassets::Catalog &proposed){
 if(!ready||!sdReady){message="microSD required to save device names";return false;}
 size_t bytes=dreadassets::writeCSV(proposed,fileBuffer,dreadassets::MaxFileBytes);if(!bytes){message="Invalid or oversized device list";return false;}uint32_t sum=dreadassets::fnv(fileBuffer,bytes);
 SD.mkdir("/DreadPagerAlpha");SD.mkdir(folder);File f=SD.open(temporaryPath,FILE_WRITE);bool ok=f&&f.write((const uint8_t*)fileBuffer,bytes)==bytes;if(f){f.flush();f.close();}
 if(!ok||!readCatalog(temporaryPath,*staging)||dreadassets::fnv(fileBuffer,bytes)!=sum){storageBlocked=true;message="Device list save failed / original retained";return false;}
 size_t checked=dreadassets::writeCSV(*staging,fileBuffer,dreadassets::MaxFileBytes);if(checked!=bytes||dreadassets::fnv(fileBuffer,checked)!=sum){storageBlocked=true;message="Device list verification failed";return false;}
 if(SD.exists(catalogPath)){
  if(usingBackup||catalogDamaged){String damaged;if(!damagedName(damaged)||!SD.rename(catalogPath,damaged.c_str())){message="Could not preserve damaged device list";return false;}}
  else{if(SD.exists(previousPath)&&!SD.remove(previousPath)){message="Could not retain previous device list";return false;}if(!SD.rename(catalogPath,previousPath)){message="Could not preserve current device list";return false;}}
 }
 if(!SD.rename(temporaryPath,catalogPath)){if(!SD.exists(catalogPath)&&SD.exists(previousPath))SD.rename(previousPath,catalogPath);storageBlocked=true;message="Device list commit failed / backup retained";return false;}
 *catalog=*staging;dirty=storageBlocked=usingBackup=catalogDamaged=false;lastSave=millis();message="Device list saved and verified";return true;
}
void begin(){
 void *a=ps_malloc(sizeof(dreadassets::Catalog)),*b=ps_malloc(sizeof(dreadassets::Catalog));catalog=a?new(a)dreadassets::Catalog:nullptr;staging=b?new(b)dreadassets::Catalog:nullptr;
 csvFields=(dreadassets::CsvFields*)ps_malloc(sizeof(dreadassets::CsvFields));fileBuffer=(char*)ps_malloc(dreadassets::MaxFileBytes);void *o=ps_malloc(sizeof(Observation)*MaxObserved);observed=(Observation*)o;if(observed)for(unsigned i=0;i<MaxObserved;i++)new(observed+i)Observation;
 ready=catalog&&staging&&csvFields&&fileBuffer&&observed;if(!ready){message="Discovery memory unavailable";return;}if(!sdReady){message="microSD needed for persistent names";return;}
 if(readCatalog(catalogPath,*staging)){*catalog=*staging;message="Saved device list loaded";return;}
 bool existed=SD.exists(catalogPath);
 if(readCatalog(previousPath,*staging)){*catalog=*staging;usingBackup=storageBlocked=true;catalogDamaged=existed;message="Previous list loaded / Save to recover";}
 else if(existed||SD.exists(previousPath)){storageBlocked=catalogDamaged=true;message="Device list unreadable / files preserved";}
}
int assetFor(Kind kind,const char *key){return ready?catalog->find(kind,key):-1;}
String alias(Kind kind,const String &key,const String &fallback){int index=assetFor(kind,key.c_str());return index>=0?String(catalog->assets[index].name):fallback;}
int resolveBLE(const String &address,const String &beacon){int a=assetFor(Kind::BLEAddress,address.c_str()),b=beacon.length()?assetFor(Kind::IBeacon,beacon.c_str()):-1;return a>=0&&b>=0&&a!=b?-2:b>=0?b:a;}
String bleAlias(const String &address,const String &beacon,const String &fallback){int i=resolveBLE(address,beacon);return i>=0?String(catalog->assets[i].name):fallback;}
void safeDefaultLabel(const String &input,char *out,size_t capacity){size_t at=0;for(size_t i=0;i<input.length()&&at+1<capacity;i++){unsigned char c=input[i];if(c>=32&&c<=126)out[at++]=c;}out[at]=0;if(!dreadassets::labelValid(out,capacity-1,true))snprintf(out,capacity,"Unnamed device");}
void finderObservation(Kind kind,const char *key,int rssi,uint32_t observedAt,const char *receiver);
void observe(Kind kind,const String &identity,const String &label,int rssi,bool signal,Hint hint,const char *receiver="Pager"){
 if(!ready||!dreadassets::labelValid(receiver,16,true))return;char key[81];if(!dreadassets::normalize(kind,identity.c_str(),key,sizeof(key)))return;unsigned index=0;while(index<observedCount&&(observed[index].kind!=kind||strcmp(observed[index].key,key)||strcmp(observed[index].receiver,receiver)))++index;
 if(index==observedCount){if(observedCount>=MaxObserved){index=pinnedObservation==0?1:0;for(unsigned i=0;i<observedCount;i++)if(int(i)!=pinnedObservation&&uint32_t(millis()-observed[i].seenAt)>uint32_t(millis()-observed[index].seenAt))index=i;}else ++observedCount;observed[index]=Observation();observed[index].kind=kind;strcpy(observed[index].key,key);strcpy(observed[index].receiver,receiver);}
 auto &item=observed[index];item.hint=hint;safeDefaultLabel(label,item.label,sizeof(item.label));item.rssi=rssi;item.hasSignal=signal&&rssi>=-127&&rssi<0;item.seenAt=millis();item.seenUTC=uint32_t(displayEpoch());
 int asset=catalog->find(kind,key);if(asset>=0){auto &a=catalog->assets[asset];if(item.seenUTC)a.lastSeen=item.seenUTC;strcpy(a.lastReceiver,receiver);if(item.hasSignal)a.rssi=rssi;auto &g=instance.gps;if(!strcmp(receiver,"Pager")&&item.seenUTC&&g.location.isValid()&&isfinite(g.location.lat())&&isfinite(g.location.lng())&&g.location.age()<2000&&g.hdop.isValid()&&g.hdop.hdop()<=5){a.latitude=g.location.lat();a.longitude=g.location.lng();a.hdop=g.hdop.hdop();a.positionTime=item.seenUTC;a.positionValid=item.seenUTC>0;}dirty=true;}
 if(item.hasSignal)finderObservation(kind,key,rssi,item.seenAt,receiver);
}
bool exportFile(bool json){if(!ready||!sdReady){message="microSD required";return false;}size_t n=json?dreadassets::writeJSON(*catalog,fileBuffer,dreadassets::MaxFileBytes):dreadassets::writeCSV(*catalog,fileBuffer,dreadassets::MaxFileBytes);if(!n){message="Could not encode device list";return false;}String path=String(folder)+(json?"/devices.export.json":"/devices.export.csv");SD.mkdir("/DreadPagerAlpha");SD.mkdir(folder);File f=SD.open(path,FILE_WRITE);bool ok=f&&f.write((const uint8_t*)fileBuffer,n)==n;if(f){f.flush();f.close();}message=ok?"Exported private device list to microSD":"Device export failed";return ok;}
}
String deviceAlias(dreadassets::Kind kind,const String &key,const String &fallback){return discovery::alias(kind,key,fallback);}
String deviceBLEAlias(int index){if(index<0||index>=50)return "Unknown advertiser";return discovery::bleAlias(bleAddresses[index],bleBeaconKeys[index],bleNames[index]);}
