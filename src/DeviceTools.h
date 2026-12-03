#pragma once
#include <lwip/sockets.h>
// Native workflow/services layer; independent RF tasks stay explicitly controlled.
void startEnergyBench(bool resetTest=false);void energyTick();
void syncRtcGps();String rtcUtc();void saveLora();
enum DeviceScreen { DEVICE_HUB=0,DEVICE_BATTERY,DEVICE_SYSTEM,DEVICE_JOBS,DEVICE_FILES,DEVICE_FILE,DEVICE_SHARE,DEVICE_HELP,DEVICE_SD,DEVICE_CLOCK,DEVICE_HISTORY,DEVICE_ENERGY };
int deviceScreen=-1,deviceCursor=0,deviceOffset=0,deviceReturn=-1,deviceHubCursor=0;
bool peripheralFocus=false,peripheralEditing=false,peripheralLive=false;
int peripheralRow=0,peripheralOffset=0;
String deviceMessage="",lastExport,gpsTrackPath;
uint32_t gpsTrackLast=0,gpsTrackPoints=0,radioPackets=0;
int loraFrequency=915000,loraSF=9,loraBW=125,loraCR=7;
constexpr int DEVICE_FILE_LIMIT=128;
String deviceFiles[DEVICE_FILE_LIMIT];uint64_t deviceSizes[DEVICE_FILE_LIMIT];int deviceFileCount=0;bool deviceFilesCapped=false;
String shareSSID,sharePassword,shareRequest,shareTx;
WiFiServer shareServer(80);WiFiClient shareClient,shareProbe;
File shareFile;uint64_t shareRemaining=0;uint32_t shareLast=0,shareOffset=0,shareSent=0,shareRequests=0;
uint8_t shareBuffer[1024];size_t shareBuffered=0,shareBufferOffset=0;
bool shareReply=false,probeActive=false;String probeHeaders;bool probeBody=false;uint32_t probeBytes=0,probeHash=2166136261UL,probeSince=0;
struct SurveyHistoryRow{uint32_t at;int count,peak;uint8_t kind;};
SurveyHistoryRow surveyHistory[16];int surveyHistoryHead=0,surveyHistoryCount=0;
void recordSurveyEvent(uint8_t kind){int count=kind?max(0,bleCount):recon.apCount,peak=-127;for(int i=0;i<count;i++)peak=max(peak,kind?bleRSSI[i]:recon.aps[i].rssi);surveyHistory[surveyHistoryHead]={millis(),count,peak,kind};surveyHistoryHead=(surveyHistoryHead+1)%16;surveyHistoryCount=min(16,surveyHistoryCount+1);Serial.printf("SURVEY_EVENT kind=%s count=%d peak=%d history=%d\n",kind?"ble":"wifi",count,peak,surveyHistoryCount);}
void setAutoSurvey(int seconds){if(seconds!=0&&seconds!=30&&seconds!=60&&seconds!=120){deviceMessage="Choose Off/30/60/120 seconds";return;}if(seconds&&(discoveryBusy()||fileShareActive||bleLabActive)){deviceMessage="Stop file sharing / BLE advertising first";return;}autoSurveySeconds=seconds;autoSurveyNext=millis()+seconds*1000;deviceMessage=seconds?"Passive auto survey every "+String(seconds)+"s":"Automatic survey stopped";Serial.printf("SURVEY_AUTO seconds=%d\n",autoSurveySeconds);}
void cycleAutoSurvey(){setAutoSurvey(!autoSurveySeconds?30:autoSurveySeconds==30?60:autoSurveySeconds==60?120:0);}
String csvQuote(String value){if(value.length()&&(value[0]=='='||value[0]=='+'||value[0]=='-'||value[0]=='@'||value[0]=='\t'||value[0]=='\r'))value="'"+value;value.replace("\"","\"\"");return "\""+value+"\"";}
String htmlText(String value){value.replace("&","&amp;");value.replace("<","&lt;");value.replace(">","&gt;");value.replace("\"","&quot;");value.replace("'","&#39;");return value;}
String encodedPath(const String &value){String out;char b[4];for(size_t i=0;i<value.length();i++){unsigned char c=value[i];if(isalnum(c)||c=='/'||c=='-'||c=='_'||c=='.')out+=char(c);else{snprintf(b,sizeof(b),"%%%02X",c);out+=b;}}return out;}
String decodedPath(const String &value){String out;for(size_t i=0;i<value.length();i++){if(value[i]=='%'&&i+2<value.length()){char h[3]={value[i+1],value[i+2],0};char *end=nullptr;long c=strtol(h,&end,16);if(*end||c<32||c>126)return "";out+=char(c);i+=2;}else out+=value[i];}return out;}
bool safeAppPath(const String &name){if(!name.length()||name.length()>120||name[0]=='/'||name.indexOf("..")>=0)return false;for(size_t i=0;i<name.length();i++){unsigned char c=name[i];if(!(isalnum(c)||c=='/'||c=='_'||c=='-'||c=='.'))return false;}return true;}
String unusedAppFile(const String &prefix,const String &extension){
 if(!sdReady)return "";
 if(!SD.exists("/DreadPagerAlpha")&&!SD.mkdir("/DreadPagerAlpha"))return "";
 for(unsigned i=0;i<100000;i++){String path="/DreadPagerAlpha/"+prefix+String(i)+extension;if(!SD.exists(path))return path;}
 return "";
}
void toggleCsvLog(){
 if(logging){logEvent("logging stopped");logging=false;deviceMessage="Session flushed / stopped";return;}
 logPath=unusedAppFile("session-",".csv");if(!logPath.length()){deviceMessage="SD unavailable / filename limit";return;}
 File f=SD.open(logPath,FILE_WRITE);if(!f){deviceMessage="Could not create session";return;}
 bool ok=f.println("uptime_ms,event")>0;f.flush();f.close();logging=ok;
 deviceMessage=ok?"CSV session recording":"SD header write failed";if(ok)logEvent("DreadPager Alpha v" DREAD_VERSION " logging started");
}
bool gpsFresh(){return instance.gps.location.isValid()&&instance.gps.location.age()<10000;}
String gpsCsvHeader();
void stopGpsTrack(){gpsTracking=false;}
void toggleGpsTrack(){
 if(gpsTracking){stopGpsTrack();deviceMessage="GPS track flushed / stopped";return;}
 gpsTrackPath=unusedAppFile("gps-track-",".csv");if(!gpsTrackPath.length()){deviceMessage="microSD required for GPS tracking";return;}
 File f=SD.open(gpsTrackPath,FILE_WRITE);if(!f){deviceMessage="GPS track file open failed";return;}
 bool ok=f.println(gpsCsvHeader())>0;f.flush();f.close();gpsTracking=ok;gpsTrackPoints=0;gpsTrackLast=0;deviceMessage=ok?"GPS track armed / fresh fixes only":"GPS header write failed";
}
String gpsUtcTime(){auto &g=instance.gps;if(!g.time.isValid())return "";char b[12];snprintf(b,sizeof(b),"%02u:%02u:%02u",g.time.hour(),g.time.minute(),g.time.second());return String(b);}
String gpsUtcDate(){auto &g=instance.gps;if(!g.date.isValid())return "";char b[16];snprintf(b,sizeof(b),"%04u-%02u-%02u",g.date.year(),g.date.month(),g.date.day());return String(b);}
int64_t gpsEpoch(){auto &g=instance.gps;if(!g.time.isValid()||!g.date.isValid())return 0;presentation::Civil c={int(g.date.year()),int(g.date.month()),int(g.date.day()),int(g.time.hour()),int(g.time.minute()),int(g.time.second())};return presentation::valid(c)?presentation::epoch(c):0;}
String gpsDisplayStamp(){return displayStamp(gpsEpoch(),true,true);}
String gpsCsvHeader(){String speed=displayPrefs.speed==0?"kmh":presentation::speedUnit(displayPrefs);return String("uptime_ms,local_time,local_date,zone,latitude,longitude,altitude_")+presentation::altitudeUnit(displayPrefs)+",speed_"+speed+",hdop,satellites";}
String gpsCsvRow(){auto &g=instance.gps;int64_t t=gpsEpoch();return String(millis())+","+(t?displayTime(t,true):String(""))+","+(t?displayDate(t):String(""))+","+(t?displayZone(t):String(""))+","+String(g.location.lat(),6)+","+String(g.location.lng(),6)+","+(g.altitude.isValid()?String(presentation::altitude(g.altitude.meters(),displayPrefs),1):String(""))+","+(g.speed.isValid()?String(presentation::speed((g.speed.kmph()/3.6),displayPrefs),1):String(""))+","+(g.hdop.isValid()?String(g.hdop.hdop(),2):String(""))+","+String(g.satellites.value());}
void gpsTrackTick(){if(!gpsTracking||!gpsFresh()||instance.gps.location.age()>2000||millis()-gpsTrackLast<5000)return;gpsTrackLast=millis();File f=SD.open(gpsTrackPath,FILE_APPEND);bool ok=f&&f.println(gpsCsvRow())>0;if(f){f.flush();f.close();}if(ok)++gpsTrackPoints;else{gpsTracking=false;deviceMessage="GPS SD write failed / track stopped";}}
bool exportSurveys(){
 String path=unusedAppFile("survey-",".csv");if(!path.length()){deviceMessage="microSD required for export";return false;}
 if(recon.scanActive||NimBLEDevice::getScan()->isScanning()){deviceMessage="Wait for survey completion";return false;}
 File f=SD.open(path,FILE_WRITE);if(!f){deviceMessage="Survey export open failed";return false;}
 size_t wrote=f.println("kind,name,address,rssi_dbm,channel,security_or_detail,uptime_ms,friendly_name");
 for(int i=0;i<recon.apCount;i++){auto &a=recon.aps[i];wrote+=f.println("wifi,"+csvQuote(a.ssid)+","+csvQuote(a.bssid)+","+String(a.rssi)+","+String(a.channel)+","+csvQuote(recon.securityName(a.security))+","+String(millis())+","+csvQuote(deviceAlias(dreadassets::Kind::WiFiAP,a.bssid,a.ssid)));}
 for(int i=0;i<max(0,bleCount);i++)wrote+=f.println("ble,"+csvQuote(bleNames[i])+","+csvQuote(bleAddresses[i])+","+String(bleRSSI[i])+",,"+csvQuote(bleMetrics[i])+","+String(millis())+","+csvQuote(deviceBLEAlias(i)));
 f.flush();uint64_t size=f.size();f.close();if(!wrote||size<20){deviceMessage="Survey export write failed";return false;}
 lastExport=path;deviceMessage="Saved "+path.substring(17)+" / AP"+String(recon.apCount)+" BLE"+String(max(0,bleCount));Serial.printf("SURVEY_EXPORT aps=%d ble=%d path=%s bytes=%llu\n",recon.apCount,max(0,bleCount),path.c_str(),(unsigned long long)size);return true;
}
bool exportSurveyHistory(){if(!surveyHistoryCount){deviceMessage="Complete a survey before saving history";return false;}String path=unusedAppFile("survey-history-",".csv");File f=path.length()?SD.open(path,FILE_WRITE):File();if(!f){deviceMessage="History SD file error";return false;}f.println("uptime_ms,kind,devices,strongest_dbm");for(int i=0;i<surveyHistoryCount;i++){auto &r=surveyHistory[(surveyHistoryHead-1-i+16)%16];f.println(String(r.at)+","+(r.kind?"ble":"wifi")+","+String(r.count)+","+(r.count?String(r.peak):String("")));}f.flush();uint64_t bytes=f.size();f.close();lastExport=path;deviceMessage="Survey history saved";Serial.printf("HISTORY_EXPORT rows=%d path=%s bytes=%llu\n",surveyHistoryCount,path.c_str(),(unsigned long long)bytes);return bytes>30;}
String nfcDetails(){const auto &t=nfc.lastResult();String text="State: "+String(nfc.isRunning()?"Polling":"Stopped")+" / "+t.errorText+"\nUID: "+(lastUID.length()?lastUID:String("None"))+"\n"+t.technology+" / "+t.cardType+"\nNDEF records: "+String(t.recordCount);for(int i=0;i<t.recordCount;i++){const auto &r=t.records[i];text+="\n"+String(r.title)+": "+(r.kind==LILYGO_NFC_RECORD_WIFI?String(r.wifiSsid)+" / credentials omitted":String(r.value));}return text;}
void exportNfc(){if(!nfc.lastResult().uidLen){deviceMessage="Read a tag before saving";return;}String path=unusedAppFile("nfc-",".txt");if(!path.length()){deviceMessage="microSD required";return;}File f=SD.open(path,FILE_WRITE);bool ok=f&&f.println(nfcDetails())>0;if(f){f.flush();f.close();}if(ok){lastExport=path;deviceMessage="Tag summary saved";}else deviceMessage="Tag summary SD write failed";}
void scanAppDirectory(const String &directory,int depth){
 if(deviceFileCount>=DEVICE_FILE_LIMIT){deviceFilesCapped=true;return;}
 File dir=SD.open(directory);if(!dir||!dir.isDirectory())return;
 while(true){File entry=dir.openNextFile();if(!entry)break;String name=entry.name();int slash=name.lastIndexOf('/');if(slash>=0)name=name.substring(slash+1);String path=directory+"/"+name;bool isDir=entry.isDirectory();uint64_t size=entry.size();entry.close();
  if(isDir){if(depth<2)scanAppDirectory(path,depth+1);}
  else if(deviceFileCount<DEVICE_FILE_LIMIT){deviceFiles[deviceFileCount]=path.substring(17);deviceSizes[deviceFileCount++]=size;}
  else {deviceFilesCapped=true;break;}
 }
 dir.close();
}
void refreshAppFiles(){for(int i=0;i<deviceFileCount;i++)deviceFiles[i]="";deviceFileCount=0;deviceFilesCapped=false;if(sdReady)scanAppDirectory("/DreadPagerAlpha",0);deviceCursor=constrain(deviceCursor,0,deviceFileCount);}
void shareCloseClient(){if(shareFile)shareFile.close();shareClient.stop();shareRequest=(const char*)nullptr;shareTx=(const char*)nullptr;shareReply=false;shareRemaining=0;shareBuffered=shareBufferOffset=shareOffset=0;}
void stopFileShare(){shareCloseClient();shareProbe.stop();probeActive=false;shareServer.end();if(fileShareActive){WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);}fileShareActive=false;sharePassword="";}
bool startFileShare(){
 if(fileShareActive)return true;
 if(!sdReady){deviceMessage="microSD required for file sharing";return false;}
 if(discoveryBusy()||spaceNetworkBusy()||bleLabActive||autoSurveySeconds||recon.running||recon.scanActive||spectrumRunning||NimBLEDevice::getScan()->isScanning()){deviceMessage="Stop Wi-Fi/BLE/Spectrum/auto survey first";return false;}
 const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";sharePassword="";for(int i=0;i<12;i++)sharePassword+=alphabet[esp_random()&31];
 char suffix[5];snprintf(suffix,sizeof(suffix),"%04X",(unsigned)((ESP.getEfuseMac()>>32)&65535));shareSSID="DreadPager-"+String(suffix);
 WiFi.mode(WIFI_AP);esp_wifi_set_country_code("US",true);if(!WiFi.softAP(shareSSID.c_str(),sharePassword.c_str(),6,false,2)){WiFi.mode(WIFI_OFF);sharePassword="";deviceMessage="File-sharing AP could not start";return false;}
 shareServer.begin();shareLast=millis();fileShareActive=true;deviceMessage="Read-only app files / WPA2 / idle auto-off10m";return true;
}
void shareRespond(const String &status,const String &type,const String &body){shareTx="HTTP/1.1 "+status+"\r\nContent-Type: "+type+"\r\nContent-Length: "+String(body.length())+"\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n\r\n"+body;shareOffset=0;shareReply=true;}
void shareRoute(const String &line){
 ++shareRequests;int space=line.indexOf(' '),end=line.indexOf(' ',space+1);
 if(space<0||end<0){shareRespond("400 Bad Request","text/plain","Bad request");return;}
 if(line.substring(0,space)!="GET"){shareRespond("405 Method Not Allowed","text/plain","Read-only service");return;}
 String path=line.substring(space+1,end);
 if(path=="/"||path.startsWith("/?page=")){
  refreshAppFiles();String html="<!doctype html><meta name='viewport' content='width=device-width'><title>DreadPager files</title><style>body{background:#0b0e12;color:#edf1f5;font:16px system-ui;max-width:760px;margin:32px auto;padding:12px}a{color:#ffb52e}li{padding:9px}</style><h1>DreadPager files</h1><p>Read-only / DreadPagerAlpha / "+String(deviceFileCount)+" files</p><ul>";
  int pageIndex=path.startsWith("/?page=")?constrain(path.substring(7).toInt(),0,max(0,(deviceFileCount-1)/32)):0;
  for(int i=pageIndex*32;i<min(deviceFileCount,(pageIndex+1)*32);i++)html+="<li><a href='/download?name="+encodedPath(deviceFiles[i])+"'>"+htmlText(deviceFiles[i])+"</a> ("+String((unsigned long long)deviceSizes[i])+" bytes)</li>";
  html+="</ul><p>Pages: ";for(int n=0;n<max(1,(deviceFileCount+31)/32);n++)html+="<a href='/?page="+String(n)+"'>"+String(n+1)+"</a> ";html+="</p><p>"+String(deviceFilesCapped?"List capped at128 files.":"No upload, delete or external network access.")+"</p>";shareRespond("200 OK","text/html; charset=utf-8",html);
 }else if(path.startsWith("/download?name=")){
  String name=decodedPath(path.substring(15));if(!safeAppPath(name)){shareRespond("403 Forbidden","text/plain","App files only");return;}
  shareFile=SD.open("/DreadPagerAlpha/"+name,FILE_READ);if(!shareFile||shareFile.isDirectory()){if(shareFile)shareFile.close();shareRespond("404 Not Found","text/plain","File not found");return;}
  shareRemaining=shareFile.size();shareTx="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Disposition: attachment\r\nContent-Length: "+String((unsigned long long)shareFile.size())+"\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n";shareOffset=0;shareReply=true;
 }else shareRespond("404 Not Found","text/plain","Not found");
}
void shareTick(){
 if(!fileShareActive)return;
 if(millis()-shareLast>600000){stopFileShare();deviceMessage="File sharing stopped after10m idle";return;}
 if(!shareClient){shareCloseClient();shareClient=shareServer.accept();if(shareClient){shareLast=millis();shareRequest="";}return;}
 if(millis()-shareLast>5000){shareCloseClient();return;}
 if(!shareReply){
  for(int budget=0;budget<256&&shareClient.available();budget++){char c=shareClient.read();shareRequest+=c;shareLast=millis();if(shareRequest.length()>1536){shareRespond("431 Request Header Fields Too Large","text/plain","Request too large");break;}if(shareRequest.endsWith("\r\n\r\n")){shareRoute(shareRequest.substring(0,shareRequest.indexOf("\r\n")));break;}}
  return;
 }
 // Non-blocking socket writes keep the wheel, Back and power menu responsive.
 if(shareOffset<shareTx.length()){int sent=send(shareClient.fd(),shareTx.c_str()+shareOffset,min((size_t)1024,(size_t)(shareTx.length()-shareOffset)),MSG_DONTWAIT);if(sent>0){shareOffset+=sent;shareLast=millis();shareSent+=sent;}return;}
 if(shareFile){
  if(shareBufferOffset==shareBuffered){if(!shareRemaining){shareCloseClient();return;}shareBuffered=shareFile.read(shareBuffer,min((uint64_t)sizeof(shareBuffer),shareRemaining));shareRemaining-=shareBuffered;shareBufferOffset=0;if(!shareBuffered){shareCloseClient();return;}}
  int sent=send(shareClient.fd(),shareBuffer+shareBufferOffset,shareBuffered-shareBufferOffset,MSG_DONTWAIT);if(sent>0){shareBufferOffset+=sent;shareLast=millis();shareSent+=sent;}
 }else shareCloseClient();
}
void shareProbeStart(const String &path,bool post=false){if(!fileShareActive||probeActive){Serial.println("SHARE_PROBE rejected");return;}shareProbe=WiFiClient();if(!shareProbe.connect(IPAddress(127,0,0,1),80,200)){Serial.println("SHARE_PROBE connect_failed");return;}shareProbe.print(String(post?"POST ":"GET ")+path+" HTTP/1.1\r\nHost: dreadpager\r\n\r\n");probeActive=true;probeHeaders="";probeBody=false;probeBytes=0;probeHash=2166136261UL;probeSince=millis();}
void shareProbeTick(){if(!probeActive)return;for(int n=0;n<2048&&shareProbe.available();n++){char c=shareProbe.read();if(!probeBody){probeHeaders+=c;if(probeHeaders.endsWith("\r\n\r\n"))probeBody=true;}else{probeHash^=(uint8_t)c;probeHash*=16777619UL;++probeBytes;}}if((!shareProbe.connected()&&!shareProbe.available())||millis()-probeSince>15000){int status=probeHeaders.length()>12?probeHeaders.substring(9,12).toInt():0;Serial.printf("SHARE_PROBE status=%d bytes=%lu fnv=%08lx\n",status,(unsigned long)probeBytes,(unsigned long)probeHash);shareProbe.stop();probeActive=false;}}
void stopAllJobs(){discoveryStop();usbWakeLease.stop();spaceStopJobs();if(bleLabActive)bleLabStop("Stop all jobs");autoSurveySeconds=0;stopFileShare();spectrumStop();recon.stop();if(recon.scanActive){WiFi.scanDelete();WiFi.mode(WIFI_OFF);recon.scanActive=false;}auto scan=NimBLEDevice::getScan();if(scan->isScanning()){scan->stop();bleCount=-1;bleText="Survey stopped";}if(receiving){radio.standby();receiving=false;radioText="Receiver stopped";}if(nfc.isRunning())nfc.stop();stopGpsTrack();if(logging){logEvent("logging stopped");logging=false;}deviceMessage="All jobs stopped / files flushed";}
void openDeviceHub(){deviceMessage="";deviceScreen=DEVICE_HUB;deviceCursor=deviceOffset=deviceHubCursor=0;deviceReturn=DEVICE_HUB;lastPaint=0;}
void resetDeviceFocus(){if(peripheralEditing)saveLora();deviceScreen=-1;peripheralFocus=peripheralEditing=peripheralLive=false;peripheralRow=peripheralOffset=deviceOffset=0;}
void saveLora(){settings.putInt("lora_khz",loraFrequency);settings.putInt("lora_sf",loraSF);settings.putInt("lora_bw",loraBW);settings.putInt("lora_cr",loraCR);}
bool setLoraReceive(bool on){if(!on){if(receiving)radio.standby();receiving=false;radioText="Receiver stopped";return true;}if(!(hardware&HW_RADIO_ONLINE)||spectrumRunning){deviceMessage="Radio unavailable / stop Spectrum first";return false;}radioAsleep=false;int error=radio.standby();if(!error)error=radio.setFrequency(loraFrequency/1000.0f);if(!error)error=radio.setBandwidth(loraBW);if(!error)error=radio.setSpreadingFactor(loraSF);if(!error)error=radio.setCodingRate(loraCR);if(!error)error=radio.startReceive();receiving=error==0;radioText=receiving?"RX active / waiting for packets":"RX error "+String(error);deviceMessage=radioText;return receiving;}
void peripheralOpen(){deviceMessage="";peripheralFocus=true;peripheralLive=false;peripheralRow=peripheralOffset=0;}
int peripheralCount(){return page==3?7:page==4?6:page==5?4:6;}
void openFiles(int parent){refreshAppFiles();deviceScreen=DEVICE_FILES;deviceReturn=parent;deviceCursor=0;}
void openShare(int parent){deviceScreen=DEVICE_SHARE;deviceReturn=parent;deviceOffset=0;}
void activatePeripheral(){
 if(!peripheralFocus){peripheralOpen();return;}
 if(peripheralLive){if(page==3&&(gpsSatelliteMode==1||gpsSatelliteMode==2)){gpsSatelliteMode=gpsSatelliteMode==1?2:1;lastPaint=0;}else if(page==4)setLoraReceive(!receiving);else if(page==5){if(nfc.isRunning())nfc.stop();else if(!nfc.beginReader(nullptr))deviceMessage="NFC start failed";}return;}
 if(peripheralEditing){peripheralEditing=false;saveLora();return;}
 if(page==3){if(peripheralRow==0){gpsSatelliteMode=0;peripheralLive=true;peripheralOffset=0;}else if(peripheralRow==1){gpsSatelliteMode=1;updateGpsSky(true);peripheralLive=true;}else if(peripheralRow==2)toggleGpsTrack();else if(peripheralRow==3){if(!gpsFresh())deviceMessage="Fresh GPS fix required";else{String path=unusedAppFile("gps-fix-",".csv");File f=path.length()?SD.open(path,FILE_WRITE):File();bool ok=f&&f.println(gpsCsvHeader())&&f.println(gpsCsvRow());if(f){f.flush();f.close();}deviceMessage=ok?"GPS fix saved":"GPS snapshot SD error";if(ok)lastExport=path;}}else if(peripheralRow==4){gpsSatelliteMode=3;peripheralLive=true;peripheralOffset=0;}else if(peripheralRow==5)openSpace(1);else peripheralFocus=false;}
 else if(page==4){if(peripheralRow==0){if(setLoraReceive(!receiving)){peripheralLive=true;peripheralOffset=0;}}else if(peripheralRow>=1&&peripheralRow<=4){setLoraReceive(false);peripheralEditing=true;}else peripheralFocus=false;}
 else if(page==5){if(peripheralRow==0){if(!(hardware&HW_NFC_ONLINE)){deviceMessage="NFC module unavailable";return;}if(nfc.isRunning())nfc.stop();else if(!nfc.beginReader(nullptr))deviceMessage="NFC start failed";peripheralLive=true;peripheralOffset=0;}else if(peripheralRow==1){peripheralLive=true;peripheralOffset=0;}else if(peripheralRow==2)exportNfc();else peripheralFocus=false;}
 else if(page==6){if(peripheralRow==0)toggleCsvLog();else if(peripheralRow==1)openFiles(-1);else if(peripheralRow==2)exportSurveys();else if(peripheralRow==3)openShare(-1);else if(peripheralRow==4){deviceScreen=DEVICE_SD;deviceReturn=-1,deviceHubCursor=0;}else peripheralFocus=false;}
}
bool deviceToolsNavigate(int delta){
 if(deviceScreen>=0){if(deviceScreen==DEVICE_HUB)deviceCursor=(deviceCursor+delta+13)%13;else if(deviceScreen==DEVICE_FILES)deviceCursor=constrain(deviceCursor+delta,0,deviceFileCount);else deviceOffset=constrain(deviceOffset+delta,0,128);lastPaint=0;return true;}
 if(peripheralFocus&&page>=3&&page<=6){if(peripheralLive){if(page==3&&(gpsSatelliteMode==1||gpsSatelliteMode==2))gpsSkyNavigate(delta);else peripheralOffset=constrain(peripheralOffset+delta,0,128);}else if(peripheralEditing){if(peripheralRow==1)loraFrequency=constrain(loraFrequency+delta*125,902000,928000);else if(peripheralRow==2)loraSF=constrain(loraSF+delta,5,12);else if(peripheralRow==3)loraBW=delta>0?(loraBW==125?250:500):(loraBW==500?250:125);else if(peripheralRow==4)loraCR=constrain(loraCR+delta,5,8);}else peripheralRow=(peripheralRow+delta+peripheralCount())%peripheralCount();lastPaint=0;return true;}return false;
}
bool deviceToolsActivate(){
 if(deviceScreen>=0){if(deviceScreen==DEVICE_HUB){deviceHubCursor=deviceCursor;deviceOffset=0;deviceReturn=DEVICE_HUB;if(deviceCursor==0)deviceScreen=DEVICE_BATTERY;else if(deviceCursor==1)deviceScreen=DEVICE_SYSTEM;else if(deviceCursor==2)deviceScreen=DEVICE_JOBS;else if(deviceCursor==3)exportSurveys();else if(deviceCursor==4)openFiles(DEVICE_HUB);else if(deviceCursor==5)openShare(DEVICE_HUB);else if(deviceCursor==6)deviceScreen=DEVICE_HISTORY;else if(deviceCursor==7)deviceScreen=DEVICE_CLOCK;else if(deviceCursor==8)deviceScreen=DEVICE_HELP;else if(deviceCursor==9)deviceScreen=DEVICE_ENERGY;else if(deviceCursor==10)openSpace(0);else if(deviceCursor==11)openDiscovery();else deviceScreen=-1;}
 else if(deviceScreen==DEVICE_ENERGY)startEnergyBench();
 else if(deviceScreen==DEVICE_HISTORY)exportSurveyHistory();
 else if(deviceScreen==DEVICE_CLOCK)openDisplaySettings(9);
 else if(deviceScreen==DEVICE_JOBS)stopAllJobs();else if(deviceScreen==DEVICE_SYSTEM){deviceMessage=recon.selfTest()?"Frame/MAC/iBeacon/PCAP self-test passed":"Self-test FAILED";}else if(deviceScreen==DEVICE_FILES){if(deviceCursor==deviceFileCount){deviceScreen=deviceReturn;if(deviceScreen==DEVICE_HUB)deviceCursor=deviceHubCursor;}else{deviceScreen=DEVICE_FILE;deviceOffset=0;}}else if(deviceScreen==DEVICE_SHARE){if(fileShareActive)stopFileShare();else startFileShare();}else if(deviceScreen==DEVICE_FILE)deviceScreen=DEVICE_FILES;lastPaint=0;return true;}
 if(page==0){openDeviceHub();return true;}if(page>=3&&page<=6){activatePeripheral();lastPaint=0;return true;}return false;
}
bool deviceToolsBack(){if(deviceScreen>=0){if(deviceScreen==DEVICE_FILE)deviceScreen=DEVICE_FILES;else if(deviceScreen==DEVICE_HUB)deviceScreen=-1;else{deviceScreen=deviceReturn;if(deviceScreen==DEVICE_HUB)deviceCursor=deviceHubCursor;}deviceOffset=0;lastPaint=0;return true;}if(peripheralFocus){if(peripheralEditing){peripheralEditing=false;saveLora();}else if(peripheralLive){if(page==4)setLoraReceive(false);if(page==5&&nfc.isRunning())nfc.stop();peripheralLive=false;peripheralOffset=0;}else peripheralFocus=false;lastPaint=0;return true;}return false;}
String textWindow(const String &text,int &offset,int lines=5){String wrapped;int col=0;for(size_t i=0;i<text.length();i++){char c=text[i];if(c=='\r')continue;if(c=='\n'){wrapped+=c;col=0;}else{if(col>=40){wrapped+='\n';col=0;}wrapped+=c;++col;}}int total=1;for(size_t i=0;i<wrapped.length();i++)if(wrapped[i]=='\n')++total;offset=constrain(offset,0,max(0,total-lines));int line=0,start=0,end=wrapped.length();for(size_t i=0;i<wrapped.length();i++)if(wrapped[i]=='\n'){++line;if(line==offset)start=i+1;if(line==offset+lines){end=i;break;}}return wrapped.substring(start,end);}

void deviceToolsBegin(){loraFrequency=constrain(settings.getInt("lora_khz",915000),902000,928000);loraFrequency=loraFrequency/125*125;loraSF=constrain(settings.getInt("lora_sf",9),5,12);loraCR=constrain(settings.getInt("lora_cr",7),5,8);loraBW=settings.getInt("lora_bw",125);if(loraBW!=125&&loraBW!=250&&loraBW!=500)loraBW=125;}
bool activeLiveView(){if(discoveryBusy())return true;if(spaceIsOpen())return spaceNetworkBusy();if(deviceScreen>=0)return deviceScreen==DEVICE_BATTERY||deviceScreen==DEVICE_SYSTEM||deviceScreen==DEVICE_CLOCK||deviceScreen==DEVICE_HISTORY||deviceScreen==DEVICE_JOBS||deviceScreen==DEVICE_SHARE||deviceScreen==DEVICE_ENERGY;return (spectrumLive&&spectrumRunning&&page==8)||(page==2&&bleLabActive)||(page==1&&recon.running)||page==3||(page==4&&receiving)||(page==5&&nfc.isRunning());}
String rtcUtc(){return displayStamp(displayEpoch(),true,true);}
void syncRtcGps(){auto &g=instance.gps;if(!(hardware&HW_RTC_ONLINE)||!g.date.isValid()||!g.time.isValid()||g.time.age()>2000||g.date.year()<2020||g.date.year()>2099){deviceMessage="Fresh GPS date/time required";return;}setDisplayClock(gpsEpoch());deviceMessage="Clock synchronized from GPS";}
// Temporary battery-current characterization with NVS-backed input-source recovery.
uint8_t energySavedInput=0;uint32_t energyStarted=0,energyPhaseAt=0,energySampleAt=0;
int energyPhase=0,energyReturnScreen=-1;float energySum[3]={},energyMean[3]={};int energyCount[3]={};bool energyRestored=true;
bool writePowerInput(uint8_t value){Wire.beginTransmission(0x6b);Wire.write((uint8_t)0);Wire.write(value);return Wire.endTransmission()==0;}
void restorePendingEnergyTest(){if(!settings.getBool("bench_pending",false))return;uint8_t saved=settings.getUChar("bench_reg0",0x7f);bool ok=false;for(int i=0;i<3&&!ok;i++){ok=writePowerInput(saved)&&batteryRegister(0x6b,0)==saved;delay(10);}if(ok)settings.putBool("bench_pending",false);Serial.printf("ENERGY_RECOVERY restored=%d reg0=%02x\n",ok,batteryRegister(0x6b,0));}
void printEnergyResults(){Serial.printf("ENERGY_RESULT on_ma=%.1f idle_ma=%.1f rx_ma=%.1f on_n=%d idle_n=%d rx_n=%d restored=%d\n",energyMean[0],energyMean[1],energyMean[2],energyCount[0],energyCount[1],energyCount[2],energyRestored);}
void cancelEnergyBench(){
 if(!energyBenchmark)return;energyBenchmark=false;setLoraReceive(false);bool ok=false;
 for(int i=0;i<3&&!ok;i++){ok=writePowerInput(energySavedInput)&&batteryRegister(0x6b,0)==energySavedInput;delay(10);}
 energyRestored=ok;if(ok)settings.putBool("bench_pending",false);setCpuFrequencyMhz(240);idleCpuReduced=false;screenOff=false;instance.setBrightness(screenBrightness);applyKeyboardLighting();deviceScreen=energyReturnScreen;deviceOffset=0;uiForcePaint=true;lastPaint=0;
 for(int i=0;i<3;i++)energyMean[i]=energyCount[i]?energySum[i]/energyCount[i]:0;
 deviceMessage=ok?"Battery test ended / USB input restored":"USB restore failed / restart for recovery";printEnergyResults();
}
void energyConfigurePhase(){energyPhaseAt=millis();energySampleAt=0;if(energyPhase==0){screenOff=false;setCpuFrequencyMhz(240);idleCpuReduced=false;instance.setBrightness(screenBrightness);}else{screenOff=true;screenOffSince=millis();instance.setBrightness(0);if(energyPhase==1){setCpuFrequencyMhz(240);idleCpuReduced=false;}else{setCpuFrequencyMhz(240);idleCpuReduced=false;setLoraReceive(true);}}applyKeyboardLighting();lastPaint=0;}
void startEnergyBench(bool resetTest){
 if(energyBenchmark)return;
 if((idleBusyMask()&~128UL)||settings.getBool("bench_pending",false)){deviceMessage="Stop all jobs before battery test";Serial.println("ENERGY_TEST busy");return;}
 auto charge=instance.getChargeStatus();if(!charge.vbusPresent||!(hardware&HW_PMU_ONLINE)||instance.getBattVoltage()<3800||instance.getBatteryPercent()<30){deviceMessage="USB and charged battery required";Serial.println("ENERGY_TEST power_required");return;}
 int input=batteryRegister(0x6b,0);if(input<0||(input&0x80)){Serial.println("ENERGY_TEST input_unavailable");return;}
 if(settings.putUChar("bench_reg0",input)!=1||settings.putBool("bench_pending",true)!=1){Serial.println("ENERGY_TEST recovery_save_failed");return;}
 energySavedInput=input;energyRestored=false;energyReturnScreen=deviceScreen;energyBenchmark=true;
 if(!writePowerInput(input|0x80)||!(batteryRegister(0x6b,0)&0x80)){cancelEnergyBench();return;}
 Serial.printf("ENERGY_BEGIN battery_mv=%.0f saved_input=%02x reset_test=%d\n",instance.getBattVoltage(),energySavedInput,resetTest);
 if(resetTest){Serial.flush();ESP.restart();return;}
 for(int i=0;i<3;i++){energySum[i]=energyMean[i]=0;energyCount[i]=0;}
 energyStarted=millis();energyPhase=0;deviceScreen=DEVICE_ENERGY;energyConfigurePhase();
}
void energyTick(){
 if(!energyBenchmark)return;
 uint32_t elapsed=millis()-energyPhaseAt;
 if(millis()-energyStarted>38000){cancelEnergyBench();return;}
 if(elapsed>=10000){++energyPhase;if(energyPhase>=3){cancelEnergyBench();return;}energyConfigurePhase();return;}
 if(elapsed>=3000&&energyCount[energyPhase]<5&&millis()-energySampleAt>=1000){energySampleAt=millis();bool ok=instance.gauge.refresh();float ma=instance.gauge.getCurrent();if(ok){energySum[energyPhase]+=fabsf(ma);++energyCount[energyPhase];}Serial.printf("ENERGY_SAMPLE phase=%d valid=%d ma=%.0f cpu=%u screen_off=%d radio_rx=%d\n",energyPhase,ok,ma,getCpuFrequencyMhz(),screenOff,receiving);}
}

void deviceToolsLoop(){energyTick();if((hardware&HW_RADIO_ONLINE)&&!receiving&&!spectrumRunning&&!radioAsleep){radioAsleep=radio.sleep()==0;}gpsTrackTick();shareTick();shareProbeTick();if(autoSurveySeconds&&int32_t(millis()-autoSurveyNext)>=0&&!fileShareActive&&!recon.running&&!recon.scanActive&&!spectrumRunning&&!spaceNetworkBusy()&&!bleLabActive&&!NimBLEDevice::getScan()->isScanning()){if(recon.scan())autoSurveyNext=millis()+autoSurveySeconds*1000;else autoSurveyNext=millis()+5000;}}
bool handleDeviceCommand(const String &line){
 if(handleUSBWakeCommand(line))return true;if(displayConsole(line))return true;
 if(line=="gps-satellites")printGpsSky();else if(line=="device-tools")openDeviceHub();else if(line=="jobs-stop")stopAllJobs();else if(line=="survey-export")exportSurveys();else if(line=="files"){refreshAppFiles();for(int i=0;i<deviceFileCount;i++)Serial.printf("APP_FILE index=%d bytes=%llu name=%s\n",i,(unsigned long long)deviceSizes[i],deviceFiles[i].c_str());}
 else if(line=="share-start")startFileShare();else if(line=="share-stop")stopFileShare();else if(line=="share-status")Serial.printf("SHARE active=%d clients=%d requests=%lu sent=%lu ssid=%s ip=%s\n",fileShareActive,fileShareActive?WiFi.softAPgetStationNum():0,(unsigned long)shareRequests,(unsigned long)shareSent,shareSSID.c_str(),fileShareActive?WiFi.softAPIP().toString().c_str():"-");
 else if(line=="share-idle-test"){if(fileShareActive)shareLast=millis()-600001;}
 else if(line.startsWith("share-probe-post "))shareProbeStart(line.substring(17),true);
 else if(line.startsWith("share-probe "))shareProbeStart(line.substring(12));else if(line=="gps-track")toggleGpsTrack();else if(line=="lora-rx on")setLoraReceive(true);else if(line=="lora-rx off")setLoraReceive(false);
 else if(line.startsWith("survey-auto ")){const char *begin=line.c_str()+12;char *end=nullptr;long seconds=strtol(begin,&end,10);if(begin==end||*end)Serial.println("SURVEY_AUTO rejected");else setAutoSurvey(seconds);}
 else if(line=="survey-auto-test"){if(autoSurveySeconds)autoSurveyNext=millis();}
 else if(line=="history-export")exportSurveyHistory();
 else if(line=="history"){for(int i=0;i<surveyHistoryCount;i++){auto &r=surveyHistory[(surveyHistoryHead-1-i+16)%16];Serial.printf("HISTORY kind=%s count=%d peak=%d ms=%lu\n",r.kind?"ble":"wifi",r.count,r.peak,(unsigned long)r.at);}}
 else if(line=="share-config"){wifi_config_t config={};int err=esp_wifi_get_config(WIFI_IF_AP,&config);Serial.printf("SHARE_CONFIG active=%d error=%d auth=%d key_length=%u max_clients=%u\n",fileShareActive,err,(int)config.ap.authmode,(unsigned)strlen((char*)config.ap.password),config.ap.max_connection);}
 else if(line.startsWith("file-read ")){String name=line.substring(10);if(!safeAppPath(name)){Serial.println("APP_TEXT rejected");}else{File f=SD.open("/DreadPagerAlpha/"+name,FILE_READ);if(!f||f.isDirectory()||f.size()>4096){Serial.println("APP_TEXT unavailable");if(f)f.close();}else{Serial.printf("\nAPP_TEXT_BEGIN bytes=%u\n",(unsigned)f.size());uint8_t b[256];while(f.available()){size_t n=f.read(b,sizeof(b));if(!dreadSerialWriteAll(b,n))break;}f.close();dreadSerialText("\nAPP_TEXT_END\n");}}}
 else if(line=="energy-results")printEnergyResults();
 else if(line=="energy-test")startEnergyBench();
 else if(line=="energy-reset-test")startEnergyBench(true);
 else if(line=="auto-screen-test"){lastUserInput=millis()-uint32_t(max(1,autoScreenOffSeconds))*1000-1;}
 else if(line=="clock"){String text=rtcUtc();text.replace("\n"," ");Serial.printf("CLOCK %s\n",text.c_str());}
 else if(line.startsWith("clock-set ")){const char *begin=line.c_str()+10;char *end=nullptr;unsigned long value=strtoul(begin,&end,10);if(begin==end||*end||value<1577836800UL||value>4102444799UL||!(hardware&HW_RTC_ONLINE)){Serial.println("CLOCK rejected");}else{setDisplayClock(value);Serial.println("CLOCK set_utc=1");}}
 else if(line=="device-status")Serial.printf("DEVICE screen=%d cursor=%d peripheral=%d row=%d edit=%d live=%d share=%d track=%d points=%lu brightness=%d survey_alerts=%d lora_khz=%d sf=%d bw=%d cr=%d radio_packets=%lu auto_seconds=%d history=%d filter=%d visible=%d ble_count=%d ap_count=%d export=%s\n",deviceScreen,deviceCursor,peripheralFocus,peripheralRow,peripheralEditing,peripheralLive,fileShareActive,gpsTracking,(unsigned long)gpsTrackPoints,screenBrightness,surveyAlerts,loraFrequency,loraSF,loraBW,loraCR,(unsigned long)radioPackets,autoSurveySeconds,surveyHistoryCount,wifiSSIDFilter,visibleApCount(),max(0,bleCount),recon.apCount,lastExport.c_str());
 else return false;lastPaint=0;return true;
}
