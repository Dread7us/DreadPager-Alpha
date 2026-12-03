#pragma once
#include "SpaceServices.h"
namespace space {
bool mapView=false,passDetail=false,revealPassword=false;String orbitImport;
// Computed cooperatively, only while the live page is open.
dreadspace::Position mapTrail[49],skyTrail[25];int mapCount=0,skyCount=0;double mapFrom=0,skyRise=0,skySet=0;uint32_t mapAt=0;
int passIndices[8]={},visiblePasses=0;
void refreshPassList(){visiblePasses=0;double t=now();for(int i=0;i<search.count;i++)if(search.passes[i].set>t)passIndices[visiblePasses++]=i;}
void show(int next){view=next;row=0;offset=0;passDetail=false;lastPaint=0;uiForcePaint=true;}
void open(int from=0){parent=from;show(HUB);if(usableOrbit()&&observer.valid&&(!search.count||now()>search.passes[search.count-1].set))recalculate();}
void close(){cancel();view=CLOSED;inputStage=0;revealPassword=false;entry="";pendingSSID="";free(imagePixels);imagePixels=nullptr;decodedImage=-1;++imageGeneration;lastPaint=0;}
void startEntry(int stage){inputStage=stage;entry="";inputAction=0;revealPassword=false;show(ENTRY);message=stage==1?"Network name / Enter continues":stage==2?"Password stays on this device":"Latitude,longitude[,altitude metres]";}
bool saveEntry(){
 if(inputStage==1){if(entry.isEmpty()||entry.length()>32){message="SSID must be1-32 bytes";return false;}pendingSSID=entry;startEntry(2);return true;}
 if(inputStage==2){bool hex=entry.length()==64;for(size_t i=0;i<entry.length()&&hex;i++)hex=isxdigit(entry[i]);if(entry.length()&&((entry.length()<8||entry.length()>63)&&!hex)){message="Password:8-63 characters,64 hex,or empty";return false;}if(settings.putString("sp_ssid",pendingSSID)!=pendingSSID.length()||settings.putString("sp_psk",entry)!=entry.length()){message="Could not save network settings";return false;}ssid=pendingSSID;password=entry;wifiTestResult=0;wifiTestDetail="Profile changed / test again";useSystemWiFi=false;settings.putBool("sp_system",false);entry="";pendingSSID="";inputStage=0;show(WIFI);message="Wi-Fi saved privately / no automatic connection";return true;}
 if(inputStage==3){double lat=0,lon=0,alt=0;int consumed=0;char extra=0;int n=sscanf(entry.c_str(),"%lf,%lf,%lf%c",&lat,&lon,&alt,&extra);if(n==2){if(sscanf(entry.c_str(),"%lf,%lf%n",&lat,&lon,&consumed)!=2||consumed!=int(entry.length()))n=0;}dreadspace::Observer candidate;candidate.lat=lat;candidate.lon=lon;candidate.altMeters=alt;candidate.valid=true;if((n!=2&&n!=3)||!dreadspace::validObserver(candidate)){message="Enter valid latitude,longitude[,altitude]";return false;}observer=candidate;manualObserver=true;saveObserver();inputStage=0;entry="";show(OBSERVER);message="Manual observer saved on this device";recalculate();return true;}
 return false;
}
bool input(char key){if(view!=ENTRY)return false;if(key=='\r'||key=='\n'){saveEntry();}else if(key==27){bool location=inputStage==3;entry="";pendingSSID="";inputStage=0;show(location?OBSERVER:WIFI);}else if(key=='\b'||key==127){if(entry.length())entry.remove(entry.length()-1);else{bool location=inputStage==3;inputStage=0;show(location?OBSERVER:WIFI);}}else if(key>=32&&key<=126&&entry.length()<64)entry+=key;lastPaint=0;uiForcePaint=true;return true;}
bool back(){
 if(view==CLOSED)return false;
 if(view==ENTRY){bool location=inputStage==3;inputStage=0;entry="";pendingSSID="";show(location?OBSERVER:WIFI);}
 else if(view==HUB)close();else if(view==LIVE){show(HUB);row=0;}else if(view==PASSES&&passDetail){passDetail=false;row=selectedPass;}
 else if(view==PASSES){show(HUB);row=1;}else if(view==GALLERY){show(HUB);row=2;}else if(view==IMAGE){show(GALLERY);row=imageIndex;fullImage=false;}
 else if(view==ALERTS){show(HUB);row=4;}else if(view==OBSERVER){show(HUB);row=5;}else if(view==WIFI){show(HUB);row=6;}
 else if(view==WIFI_LIST)show(WIFI);else if(view==STATUS){show(HUB);row=7;}else{show(HUB);row=8;}lastPaint=0;return true;
}
bool navigate(int delta){
 if(view==CLOSED)return false;if(view==ENTRY){int choices=inputStage==2?3:2;inputAction=(inputAction+delta+choices)%choices;}else if(view==HUB)row=(row+delta+10)%10;else if(view==GALLERY)row=(row+delta+6)%6;else if(view==ALERTS)row=(row+delta+7)%7;else if(view==OBSERVER)row=(row+delta+4)%4;else if(view==WIFI)row=(row+delta+6)%6;
 else if(view==WIFI_LIST)row=constrain(row+delta,0,recon.apCount+1);else if(view==PASSES){refreshPassList();if(passDetail)offset=constrain(offset+delta,0,20);else row=constrain(row+delta,0,visiblePasses);}else if(view==IMAGE){imageIndex=(imageIndex+delta+4)%4;if(!loadImage(imageIndex)){decodedImage=-1;message="Not cached / press to download";}}else if(view==LIVE)mapView=!mapView;else offset=constrain(offset+delta,0,100);lastPaint=0;return true;
}
bool activate(){
 if(view==CLOSED)return false;
 if(view==HUB){int selected=row;if(selected==0){show(LIVE);lastPosition=0;}else if(selected==1){show(PASSES);refreshPassList();}else if(selected==2)show(GALLERY);else if(selected==3){if(netBusy)cancel();else startNetwork(1);}else if(selected==4){show(ALERTS);message="Preview works even when pass warnings are off";}else if(selected==5)show(OBSERVER);else if(selected==6)show(WIFI);else if(selected==7)show(STATUS);else if(selected==8)show(HELP);else close();}
 else if(view==LIVE)mapView=!mapView;
 else if(view==PASSES){refreshPassList();if(passDetail){passDetail=false;row=selectedPass;}else if(row==visiblePasses)back();else{selectedPass=row;passDetail=true;offset=0;}}
 else if(view==GALLERY){if(row==5)back();else if(row==4){show(IMAGE);if(netBusy)cancel();else startNetwork(2,imageIndex,true);}else{imageIndex=row;fullImage=false;show(IMAGE);if(!loadImage(imageIndex)){decodedImage=-1;message="Not cached / press to download";}}}
 else if(view==IMAGE){if(netBusy)cancel();else if(decodedImage!=imageIndex)startNetwork(2,imageIndex);else fullImage=!fullImage;}
 else if(view==ALERTS){if(row==0){leadMinutes=leadMinutes==0?1:leadMinutes==1?5:leadMinutes==5?10:0;settings.putInt("sp_lead",leadMinutes);if(leadMinutes&&!search.running)recalculate();message=leadMinutes?"Alerts armed / geometric passes only":"Pass alerts disabled";}else if(row==1){minElevation=minElevation==0?5:minElevation==5?10:minElevation==10?20:minElevation==20?30:0;settings.putInt("sp_elev",minElevation);recalculate();}else if(row==2){hapticStrength=(hapticStrength+1)%3;settings.putInt("haptic_level",hapticStrength);message="Haptic strength saved / applies to all alerts";}else if(row==3){hapticPattern=(hapticPattern+1)%4;settings.putInt("haptic_style",hapticPattern);message="Haptic pattern saved / applies to all alerts";}else if(row==4){alerts=!alerts;settings.putBool("alerts",alerts);message=alerts?"Scheduled haptics enabled":"Scheduled haptics muted / manual preview still works";}else if(row==5){bool ok=playHaptic(true);message=ok?String("Preview: ")+hapticPatternName()+" / "+hapticStrengthName()+(alerts?"":" / schedule muted"):"Haptic driver unavailable / preview could not start";Serial.printf("HAPTIC_TEST started=%d pattern=%d strength=%d muted=%d\n",ok,hapticPattern,hapticStrength,!alerts);}else back();}
 else if(view==OBSERVER){if(row==0){manualObserver=false;observer.valid=false;positionValid=false;search.running=false;search.count=0;lastObserverSave=0;settings.putBool("sp_manual",false);settings.putBool("sp_loc",false);message="Auto GPS selected / waiting for a fresh position fix";}else if(row==1)startEntry(3);else if(row==2){clearObserver();message="Saved observer cleared";}else back();}
 else if(view==WIFI){if(row==0){if(netBusy||recon.running||spectrumRunning||bleLabActive||fileShareActive){message="Stop radio jobs before Wi-Fi setup";}else if(recon.scan()){show(WIFI_LIST);message="Passive2.4GHz survey / choose network";}}else if(row==1)startEntry(1);else if(row==2){if(netBusy)cancel();else startNetwork(3);}else if(row==3){useSystemWiFi=!useSystemWiFi;wifiTestResult=0;settings.putBool("sp_system",useSystemWiFi);message="System profile used only if app SSID empty";}else if(row==4){settings.remove("sp_ssid");settings.remove("sp_psk");wifiTestResult=0;ssid="";password="";useSystemWiFi=false;settings.putBool("sp_system",false);message="App Wi-Fi forgotten / system profile untouched";}else back();}
 else if(view==WIFI_LIST){if(recon.scanActive)return true;if(row==0)startEntry(1);else if(row==recon.apCount+1)back();else{pendingSSID=recon.aps[row-1].ssid;if(pendingSSID.isEmpty())message="Hidden SSID / use manual entry";else startEntry(2);}}
 else if(view==ENTRY){if(inputAction==0)saveEntry();else if(inputStage==2&&inputAction==1)revealPassword=!revealPassword;else back();}
 else if(view==STATUS){if(netBusy)cancel();else message="Network idle / cached operation";}lastPaint=0;return true;
}
void status(){refreshPassList();Serial.printf("SPACE_TLS psram=%d hook=%d external_allocs=%lu internal_allocs=%lu\n",(int)tlsPreferPSRAM.load(),tlsAllocatorReady,(unsigned long)tlsExternalAllocs.load(),(unsigned long)tlsInternalAllocs.load());Serial.printf("SPACE_DIAG loop_max_ms=%lu loop_last_ms=%lu wifi_stage=%d wifi_reason=%d tls=%d lab=%d\n",(unsigned long)loopMaxMs,(unsigned long)lastLoopMs,lastWiFiStage,lastWiFiReason,lastTLS,labWiFi);Serial.printf("SPACE_HEALTH stack_free=%u progress=%d message=%s\n",unsigned(uxTaskGetStackHighWaterMark(nullptr)),search.end>search.started?constrain(int(100*(search.cursor-search.started)/(search.end-search.started)),0,100):0,message.c_str());Serial.printf("SPACE view=%d row=%d orbit=%d usable=%d observer=%d manual=%d plan_running=%d passes=%d upcoming=%d min_el=%d lead=%d net=%d phase=%d image=%d decoded=%d width=%d height=%d epoch=%.3f now=%.3f next_wake=%lu\n",view,row,orbit.valid,usableOrbit(),observer.valid,manualObserver,search.running,search.count,visiblePasses,minElevation,leadMinutes,(int)netBusy.load(),(int)netPhase.load(),imageIndex,decodedImage,imageWidth,imageHeight,orbit.epoch,now(),(unsigned long)nextWake());for(int i=0;i<search.count;i++){auto &p=search.passes[i];Serial.printf("SPACE_PASS rise=%.3f peak=%.3f set=%.3f max_el=%.5f rise_az=%.5f set_az=%.5f\n",p.rise,p.peak,p.set,p.maxEl,p.riseAz,p.setAz);}}
bool command(const String &line){
 if(line=="space-wifi-info"){Serial.printf("SPACE_WIFI profile_bytes=%u password_bytes=%u pinned=%d peer=%02x:%02x:%02x:%02x:%02x:%02x\n",(unsigned)ssid.length(),(unsigned)password.length(),diagnosticChannel!=0,lastWiFiPeer[0],lastWiFiPeer[1],lastWiFiPeer[2],lastWiFiPeer[3],lastWiFiPeer[4],lastWiFiPeer[5]);}
 else if(line=="space-wifi-auto"){if(!netBusy){diagnosticChannel=0;diagnosticAPSSID="";Serial.println("SPACE_WIFI pinned=0");}}
 else if(line.startsWith("space-wifi-ap ")){const char *begin=line.c_str()+14;char *end=nullptr;long index=strtol(begin,&end,10);bool ok=begin!=end&&!*end&&!netBusy&&!recon.scanActive&&index>=0&&index<recon.apCount&&recon.aps[index].ssid==ssid&&!ssid.isEmpty();if(ok){auto &ap=recon.aps[index];unsigned b[6];ok=sscanf(ap.bssid.c_str(),"%x:%x:%x:%x:%x:%x",&b[0],&b[1],&b[2],&b[3],&b[4],&b[5])==6;if(ok){for(int i=0;i<6;i++)diagnosticAP[i]=uint8_t(b[i]);diagnosticChannel=ap.channel;diagnosticAPSSID=ssid;}}Serial.printf("SPACE_WIFI pinned=%d accepted=%d\n",diagnosticChannel!=0,ok);}
 else if(line=="space-perf-reset"){loopMaxMs=lastLoopMs=0;Serial.println("SPACE_PERF reset=1");}
 else if(line=="space-tls-internal"||line=="space-tls-psram"){if(!netBusy){tlsPreferPSRAM=line=="space-tls-psram";Serial.printf("SPACE_TLS psram=%d hook=%d\n",(int)tlsPreferPSRAM.load(),tlsAllocatorReady);}}
 else if(line=="space-lab-clear"){if(netBusy){cancel();Serial.println("SPACE_LAB busy");}else{labWiFi=false;for(size_t i=0;i<labPassword.length();i++)labPassword.setCharAt(i,' ');labSSID="";labPassword="";wifiTestResult=0;message="Temporary profile cleared / saved Wi-Fi restored";Serial.println("SPACE_LAB active=0");}}
 else if(line.startsWith("space-lab ")){if(netBusy){Serial.println("SPACE_LAB busy");return true;}String args=line.substring(10),name,psk;int split=args.indexOf(' ');auto decode=[](const String &hex,String &out){if(hex.length()%2)return false;for(size_t i=0;i<hex.length();i+=2){if(!isxdigit(hex[i])||!isxdigit(hex[i+1]))return false;char b[3]={hex[i],hex[i+1],0};int value=strtol(b,nullptr,16);if(value<32||value>126)return false;out+=char(value);}return true;};bool ok=split>0&&args.indexOf(' ',split+1)<0&&decode(args.substring(0,split),name)&&decode(args.substring(split+1),psk)&&name.length()>0&&name.length()<=32&&psk.length()>=8&&psk.length()<=63;if(ok){labSSID=name;labPassword=psk;labWiFi=true;wifiTestResult=0;message="Temporary USB test profile / not saved";}Serial.printf("SPACE_LAB active=%d accepted=%d\n",labWiFi,ok);}
 else if(line=="space-import-begin"){orbitImport="";Serial.println("SPACE_IMPORT ready");}
 else if(line.startsWith("space-import-add ")){String data=line.substring(17);bool valid=data.length()%2==0&&orbitImport.length()+data.length()/2<=4096;for(size_t i=0;i<data.length()&&valid;i++)valid=isxdigit(data[i]);if(!valid){orbitImport="";Serial.println("SPACE_IMPORT rejected");}else{for(size_t i=0;i<data.length();i+=2){char b[3]={data[i],data[i+1],0};orbitImport+=char(strtoul(b,nullptr,16));}Serial.println("SPACE_IMPORT chunk");}}
 else if(line=="space-import-end"){dreadspace::Orbit candidate;bool ok=!netBusy&&now()>0&&candidate.loadCSV(orbitImport.c_str())&&candidate.catalogId==25544&&fabs(now()-candidate.epoch)<DREAD_ORBIT_EXPIRE_SECONDS&&saveText("iss.csv",orbitImport);orbitImport="";if(ok){orbit=candidate;orbitLoaded=true;orbitChecked=uint32_t(now());settings.putUInt("sp_orbitcheck",orbitChecked);recalculate();message="Verified ISS cache imported over USB";}Serial.printf("SPACE_IMPORT ok=%d error=%s\n",ok,ok?"none":candidate.error);}
 else if(line=="space-open")open();else if(line=="space-status")status();else if(line=="space-refresh-orbit")startNetwork(1);else if(line=="space-cancel")cancel();else if(line=="space-wifi-test")startNetwork(3);
 else if(line.startsWith("space-image-refresh ")){String value=line.substring(20);if(value.length()!=1||value[0]<'0'||value[0]>'3')return true;imageIndex=value[0]-'0';show(IMAGE);loadImage(imageIndex);startNetwork(2,imageIndex,true);}
 else if(line.startsWith("space-image ")){String value=line.substring(12);if(value.length()!=1||value[0]<'0'||value[0]>'3')return true;int i=value[0]-'0';imageIndex=i;show(IMAGE);if(!loadImage(i))startNetwork(2,i);}
 else if(line.startsWith("space-observer ")){entry=line.substring(15);inputStage=3;saveEntry();}
 else if(line=="space-use-gps"){manualObserver=false;observer.valid=false;positionValid=false;search.running=false;search.count=0;lastObserverSave=0;settings.putBool("sp_manual",false);settings.putBool("sp_loc",false);}
 else if(line=="space-clear-observer"){clearObserver();}
 else if(line=="haptic-test"){bool ok=playHaptic(true);Serial.printf("HAPTIC_TEST started=%d pattern=%d strength=%d muted=%d\n",ok,hapticPattern,hapticStrength,!alerts);}
 else if(line=="space-replan")recalculate();else return false;if(line!="space-status"){lastPaint=0;uiForcePaint=true;}return true;
}
void trails(){if(view!=LIVE||!usableOrbit()||!observer.valid)return;if(mapView){if(!mapAt||millis()-mapAt>300000){mapAt=millis();mapFrom=now()-1200;mapCount=0;}if(mapCount<49&&orbit.position(mapFrom+mapCount*120,observer,mapTrail[mapCount]))++mapCount;}else{refreshPassList();if(!visiblePasses)return;auto &p=search.passes[passIndices[0]];if(fabs(skyRise-p.rise)>.1){skyRise=p.rise;skySet=p.set;skyCount=0;}if(skyCount<25&&orbit.position(skyRise+(skySet-skyRise)*skyCount/24,observer,skyTrail[skyCount]))++skyCount;}}
}
void openSpace(int parent=0){space::open(parent);}
void closeSpace(){space::close();}
bool spaceNavigate(int delta){return space::navigate(delta);}
bool spaceActivate(){return space::activate();}
bool spaceBack(){return space::back();}
bool spaceKeyboardInput(char key){return space::input(key);}
bool spaceConsole(const String &line){return space::command(line);}
bool spaceLiveView(){return space::view==space::LIVE||space::view==space::STATUS||space::netBusy;}
void spaceBegin(){space::begin();}
void spaceLoop(){space::tick();space::trails();}

bool spaceIsOpen(){return space::view!=space::CLOSED;}
