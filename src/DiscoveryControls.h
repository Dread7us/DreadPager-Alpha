// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DiscoveryStore.h"
#include "DiscoveryTelemetry.h"
namespace discovery {
enum View {Closed=-1,Hub,Observed,Saved,Detail,Draft,Edit,Find,Help,Profiles,ImportConfirm,DeleteConfirm,LinkSaved,IdentityDetails,Companion,SensorList,SensorDetail,PairingDetails,LinkGuide,ForgetPairing};
View view=Closed,editReturn=Draft,sensorReturn=SensorList;int cursor=0,offset=0,selected=-1,observation=-1,identity=0,editField=0;
char draftName[33]={},draftTag[25]={},draftNotes[49]={};String editText;
bool finding=false,paused=false,ownsWifi=false,ownsBLE=false,foundAlert=true,wasFresh=false;
uint32_t findStarted=0,nextScan=0,lastClientPoll=0;dreadassets::SignalTrend trend;
char clientKeys[DreadRecon::MAX_STATIONS][18]={};uint32_t clientSeen[DreadRecon::MAX_STATIONS]={};
Kind findKind=Kind::WiFiAP;char findKey[81]={};
bool busy(){return finding;}
void stopFinder(){
 if(ownsWifi&&recon.scanActive){WiFi.scanDelete();WiFi.mode(WIFI_OFF);recon.scanActive=false;recon.message="Discovery scan stopped";}
 if(ownsBLE&&NimBLEDevice::getScan()->isScanning()){NimBLEDevice::getScan()->stop();NimBLEDevice::getScan()->clearResults();bleCount=-1;}
 ownsWifi=ownsBLE=finding=paused=false;
 if(dirty&&!storageBlocked)commit(*catalog);
}
void close(){stopFinder();pinnedObservation=-1;view=Closed;lastPaint=0;}
void open(){pinnedObservation=-1;view=Hub;cursor=offset=0;lastPaint=0;}
bool radiosAvailable(){return !companionBusy()&&!spaceNetworkBusy()&&!bleLabActive&&!fileShareActive&&!recon.running&&!recon.scanActive&&!spectrumIsRunning()&&!NimBLEDevice::getScan()->isScanning()&&!autoSurveySeconds;}
void scanWifi(){if(!radiosAvailable()){message="Stop other radio jobs / auto survey first";return;}if(!recon.scan())message="Wi-Fi scan could not start";else message="Passive Wi-Fi scan / wait for results";}
void scanBLE(){if(!radiosAvailable()){message="Stop other radio jobs / auto survey first";return;}startBleSurvey();message=bleCount==-2?"Passive BLE scan / wait for results":"BLE scan could not start";}
void finderObservation(Kind kind,const char *key,int rssi,uint32_t at,const char *receiver){if(finding&&!paused&&!strcmp(receiver,"Pager")&&kind==findKind&&!strcmp(key,findKey)){bool fresh=trend.fresh(at);trend.observe(rssi,at);if(!fresh&&foundAlert)notify();wasFresh=true;}}
void observeWifi(){for(int i=0;i<recon.apCount;i++){auto &a=recon.aps[i];observe(Kind::WiFiAP,a.bssid,a.ssid,a.rssi,true,dreadassets::addressHint(Kind::WiFiAP,a.bssid.c_str()));}ownsWifi=false;}
void observeBLE(){
 bool duplicate[50]={};for(int i=0;i<bleCount;i++)for(int j=i+1;j<bleCount;j++)if(bleBeaconKeys[i].length()&&bleBeaconKeys[i]==bleBeaconKeys[j]&&!bleAddresses[i].equalsIgnoreCase(bleAddresses[j]))duplicate[i]=duplicate[j]=true;
 for(int i=0;i<bleCount;i++)if(duplicate[i]){bleBeaconKeys[i]="";message="Duplicate beacon IDs / use BLE address";}
 for(int i=0;i<bleCount;i++){
  observe(Kind::BLEAddress,bleAddresses[i],bleNames[i],bleRSSI[i],true,bleAddressHints[i]);
  if(!bleBeaconKeys[i].length())continue;bool ambiguous=false;
  for(int j=0;j<bleCount;j++)if(j!=i&&bleBeaconKeys[j]==bleBeaconKeys[i]&&!bleAddresses[j].equalsIgnoreCase(bleAddresses[i]))ambiguous=true;
  if(ambiguous){bleBeaconKeys[i]="";message="Duplicate beacon IDs / use BLE address";continue;}
  observe(Kind::IBeacon,bleBeaconKeys[i],bleNames[i],bleRSSI[i],true,Hint::ProtocolID);
 }ownsBLE=false;
}
bool startFinder(){
 if(!ready||selected<0||unsigned(selected)>=catalog->count)return false;auto &a=catalog->assets[selected];identity=constrain(identity,0,int(a.identifierCount)-1);auto &id=a.identifiers[identity];
 if(id.kind!=Kind::WiFiAP&&id.kind!=Kind::BLEAddress&&id.kind!=Kind::IBeacon){message="Live finder supports Wi-Fi AP / BLE only";return false;}
 if(!radiosAvailable()){message="Stop other radio jobs / auto survey first";return false;}
 findKind=id.kind;strcpy(findKey,id.value);trend=dreadassets::SignalTrend();finding=true;paused=false;wasFresh=false;findStarted=millis();nextScan=millis();view=Find;cursor=offset=0;message="Walk slowly / compare signal strength";return true;
}
void tick(){
 if(!ready)return;
 if(recon.running&&millis()-lastClientPoll>=1000){lastClientPoll=millis();for(int i=0;i<recon.stationCount;i++){auto &s=recon.stations[i];char key[18];marauder::formatMacAddress(s.mac,key);if(millis()-s.lastSeen>2000||(!strcmp(clientKeys[i],key)&&clientSeen[i]==s.lastSeen))continue;strcpy(clientKeys[i],key);clientSeen[i]=s.lastSeen;observe(Kind::WiFiClient,key,"Observed client",s.rssi,true,dreadassets::addressHint(Kind::WiFiClient,key));}}
 if(finding){
  if(millis()-findStarted>=180000){stopFinder();message="Finder ended after 3 minutes";}
  else if(!paused&&int32_t(millis()-nextScan)>=0&&!recon.scanActive&&!NimBLEDevice::getScan()->isScanning()&&bleCount!=-2){
   if(findKind==Kind::WiFiAP){ownsWifi=recon.scan();nextScan=millis()+8000;}
   else{auto scan=NimBLEDevice::getScan();scan->clearResults();scan->setActiveScan(false);scan->setMaxResults(50);ownsBLE=scan->start(3000,false);if(ownsBLE)bleCount=-2;nextScan=millis()+6000;}
  }
 }
 if(dirty&&!storageBlocked&&!finding&&millis()-lastSave>=60000&&!spaceWorking())commit(*catalog);
}
int count(){if(!ready)return 1;switch(view){case Hub:return 10;case Observed:return observedCount+1;case Saved:case LinkSaved:return catalog->count+1;case Detail:return 9;case Draft:return 6;case Edit:return 3;case Find:return 3;case Companion:return 7;case SensorList:return remoteSampleCount+1;case ImportConfirm:case DeleteConfirm:case ForgetPairing:return 2;default:return 1;}}
void selectAsset(int i){pinnedObservation=-1;selected=i;identity=0;cursor=offset=0;view=Detail;}
void prepareDraft(){pinnedObservation=observation;auto &o=observed[observation];safeDefaultLabel(o.label,draftName,sizeof(draftName));draftTag[0]=draftNotes[0]=0;view=Draft;cursor=offset=0;}
void edit(int field,View parent){editField=field;editReturn=parent;if(parent==Detail){auto &a=catalog->assets[selected];strcpy(draftName,a.name);strcpy(draftTag,a.tag);strcpy(draftNotes,a.notes);}editText=field==0?draftName:field==1?draftTag:draftNotes;view=Edit;cursor=offset=0;}
void back(){if(view==Hub)close();else if(view==Edit){view=editReturn;cursor=offset=0;}else if(view==Find){stopFinder();view=Detail;cursor=0;}else if(view==DeleteConfirm||view==IdentityDetails){view=Detail;cursor=offset=0;}else if(view==PairingDetails||view==LinkGuide||view==SensorList||view==ForgetPairing){view=Companion;cursor=offset=0;}else if(view==SensorDetail){view=sensorReturn;cursor=offset=0;}else if(view==Profiles){view=Companion;cursor=offset=0;}else{pinnedObservation=-1;view=Hub;cursor=offset=0;}lastPaint=0;}
bool activate(){
 if(view==Closed)return false;if(!ready){close();return true;}
 if(view==Hub){switch(cursor){case 0:scanWifi();break;case 1:scanBLE();break;case 2:view=Observed;break;case 3:view=Saved;break;case 4:view=Companion;break;case 5:exportFile(false);break;case 6:exportFile(true);break;case 7:if(readCatalog("/DreadPagerAlpha/discovery/import.csv",*staging,false)){view=ImportConfirm;message=String(staging->count)+" devices validated / replace saved list?";}else message="Invalid import.csv / current list retained";break;case 8:view=Help;break;default:close();}cursor=offset=0;}
 else if(view==Observed){if(recon.scanActive||NimBLEDevice::getScan()->isScanning()||bleCount==-2){message="Wait for the active survey to finish";return true;}if(unsigned(cursor)>=observedCount)back();else{observation=cursor;auto &o=observed[cursor];int i=assetFor(o.kind,o.key);if(i>=0)selectAsset(i);else prepareDraft();}}
 else if(view==Saved){if(unsigned(cursor)>=catalog->count)back();else selectAsset(cursor);}
 else if(view==Draft){if(cursor<3)edit(cursor,Draft);else if(cursor==3){*staging=*catalog;int i=staging->create(draftName,draftTag,draftNotes);auto &o=observed[observation];if(i<0||!staging->addIdentifier(i,o.kind,o.key,o.hint))message="Name invalid / device list full";else if(commit(*staging))selectAsset(i);}else if(cursor==4){view=LinkSaved;cursor=0;message="Only link identifiers you know belong together";}else back();}
 else if(view==LinkSaved){if(unsigned(cursor)>=catalog->count){view=Draft;cursor=0;}else{*staging=*catalog;auto &o=observed[observation];if(!staging->addIdentifier(cursor,o.kind,o.key,o.hint))message="Identifier conflict / maximum 4 IDs";else if(commit(*staging))selectAsset(cursor);}}
 else if(view==Detail){if(cursor==0)startFinder();else if(cursor<=3)edit(cursor-1,Detail);else if(cursor==4){view=IdentityDetails;cursor=offset=0;}else if(cursor==5){auto &a=catalog->assets[selected];selectedRemote=-1;for(unsigned i=0;i<a.identifierCount;i++){int found=remoteSampleFor(a.identifiers[i].kind,a.identifiers[i].value);if(found>=0){selectedRemote=found;break;}}if(selectedRemote<0)message="No M1 readings for this device yet";else{sensorReturn=Detail;view=SensorDetail;cursor=offset=0;}}else if(cursor==6){if(commit(*catalog))message="Device list saved and verified";}else if(cursor==7){view=DeleteConfirm;cursor=0;}else back();}
 else if(view==Companion){if(cursor==0){if(companionBusy())companionStop();else companionStart();}else if(cursor==1){view=SensorList;cursor=0;}else if(cursor==2){view=PairingDetails;offset=0;}else if(cursor==3){view=Profiles;offset=0;}else if(cursor==4){view=LinkGuide;offset=0;}else if(cursor==5){view=ForgetPairing;cursor=0;}else back();}
 else if(view==SensorList){if(unsigned(cursor)>=remoteSampleCount)back();else{selectedRemote=cursor;sensorReturn=SensorList;view=SensorDetail;cursor=offset=0;}}
 else if(view==ForgetPairing){if(cursor==0){companionForget();view=Companion;cursor=0;}else back();}
 else if(view==IdentityDetails){identity=(identity+1)%catalog->assets[selected].identifierCount;offset=0;}
 else if(view==Edit){if(cursor==0){char *dst=editField==0?draftName:editField==1?draftTag:draftNotes;size_t limit=editField==0?32:editField==1?24:48;if(!dreadassets::labelValid(editText.c_str(),limit,editField==0))message="Use printable text / no formula prefix";else{strcpy(dst,editText.c_str());if(editReturn==Detail){*staging=*catalog;if(staging->rename(selected,draftName,draftTag,draftNotes)&&commit(*staging)){view=Detail;cursor=0;}}else{view=Draft;cursor=editField;}}}else if(cursor==1)editText="";else back();}
 else if(view==Find){if(cursor==0){paused=!paused;if(paused){bool active=finding;stopFinder();finding=active;paused=true;}else nextScan=millis();}else if(cursor==1)foundAlert=!foundAlert;else back();}
 else if(view==ImportConfirm){if(cursor==0){if(readCatalog("/DreadPagerAlpha/discovery/import.csv",*staging,false)&&commit(*staging)){view=Hub;cursor=0;}else message="Import changed / not committed";}else back();}
 else if(view==DeleteConfirm){if(cursor==0){*staging=*catalog;staging->remove(selected);if(commit(*staging)){view=Saved;cursor=0;}}else back();}
 else back();lastPaint=0;return true;
}
}
bool discoveryBusy(){return discovery::busy()||companionBusy();}
bool discoveryConsole(const String &line){using namespace discovery;if(companionConsole(line))return true;if(line=="discovery")open();else if(line=="discovery-status")Serial.printf("DISCOVERY ready=%d view=%d cursor=%d saved=%u observed=%u dirty=%d storage_blocked=%d backup=%d finding=%d paused=%d samples=%u fresh=%d remote=%u\n",ready,int(view),cursor,ready?catalog->count:0,observedCount,dirty,storageBlocked,usingBackup,finding,paused,trend.samples,trend.fresh(millis()),remoteSampleCount);else if(line=="discovery-stop")stopFinder();else return false;lastPaint=0;return true;}
void discoveryStop(){discovery::stopFinder();companionStop();}
void discoveryClose(){discovery::close();}
void openDiscovery(){discovery::open();}
bool discoveryNavigate(int delta){if(discovery::view==discovery::Closed)return false;if(discovery::view==discovery::Help||discovery::view==discovery::Profiles||discovery::view==discovery::IdentityDetails||discovery::view==discovery::PairingDetails||discovery::view==discovery::LinkGuide||discovery::view==discovery::SensorDetail)discovery::offset=constrain(discovery::offset+delta,0,100);else discovery::cursor=(discovery::cursor+delta+discovery::count())%discovery::count();lastPaint=0;return true;}
bool discoveryBack(){if(discovery::view==discovery::Closed)return false;discovery::back();return true;}
bool discoveryKeyboardInput(char key){using namespace discovery;if(view!=Edit)return false;if(key==27){back();return true;}if(key=='\b'||key==127){if(editText.length())editText.remove(editText.length()-1);}else if(key=='\r'||key=='\n'){cursor=0;activate();}else if(key>=32&&key<=126&&editText.length()<size_t(editField==0?32:editField==1?24:48))editText+=key;lastPaint=0;return true;}
