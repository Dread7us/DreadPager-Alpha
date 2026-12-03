#pragma once
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <atomic>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>
#include <mbedtls/ssl.h>
#include <mbedtls/net_sockets.h>
#include <esp_random.h>
#include "NetworkRetry.h"
#include "DownloadBuffer.h"
#include "BudgetSecureClient.h"
#include <DreadOrbit.h>
#include "SpaceRoots.h"
#include <sys/time.h>
#include <src/libs/tjpgd/tjpgd.h>
namespace space {
enum View{CLOSED=-1,HUB,LIVE,PASSES,GALLERY,IMAGE,ALERTS,OBSERVER,WIFI,WIFI_LIST,ENTRY,STATUS,HELP};
int view=CLOSED,row=0,offset=0,parent=0,imageIndex=0,leadMinutes=0,minElevation=DREAD_PASS_MIN_ELEVATION,inputStage=0,inputAction=0;
bool fullImage=false,useSystemWiFi=true,manualObserver=false,orbitLoaded=false,networkClosing=false;
String message="Cached ISS predictions / Wi-Fi on demand",ssid,password,entry,pendingSSID;
std::atomic<uint32_t> wifiOffEvents{0};
std::atomic<int> wifiReason{0},wifiStage{0};std::atomic<bool> collectWiFi{false};
portMUX_TYPE wifiPeerMux=portMUX_INITIALIZER_UNLOCKED;uint8_t wifiPeer[6]={},lastWiFiPeer[6]={};
String diagnosticAPSSID;uint8_t diagnosticAP[6]={};int diagnosticChannel=0;
int lastWiFiReason=0,lastWiFiStage=0,lastTLS=0;uint32_t netStarted=0;
std::atomic<bool> tlsPreferPSRAM{DREAD_TLS_USE_PSRAM};std::atomic<uint32_t> tlsExternalAllocs{0},tlsInternalAllocs{0};bool tlsAllocatorReady=false;
void *tlsCalloc(size_t count,size_t size){if(size&&count>SIZE_MAX/size)return nullptr;void *p=nullptr;if(tlsPreferPSRAM)p=heap_caps_calloc(count,size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(p){++tlsExternalAllocs;return p;}++tlsInternalAllocs;return heap_caps_calloc(count,size,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
void tlsFree(void *p){heap_caps_free(p);}

uint32_t providerFailed[5]={};
int wifiTestResult=0;String wifiTestDetail="Not tested";
// Trusted-USB bench profile, held in RAM only; never replaces saved credentials.
bool bleSuspendedForNetwork=false;
bool labWiFi=false;String labSSID,labPassword;
dreadspace::Orbit orbit;dreadspace::Observer observer;dreadspace::Position position;
dreadspace::PassSearch search;uint32_t lastPredict=0,lastPosition=0,lastObserverSave=0,lastNetwork=0,orbitChecked=0,imageChecked[4]={};
uint64_t lastAlerted=0;int selectedPass=0;double planFrom=0;bool positionValid=false,planSaved=false;
uint16_t *imagePixels=nullptr;int imageWidth=0,imageHeight=0,decodedImage=-1;uint32_t imageGeneration=0;
const char *imageNames[]={"GOES-West GeoColor","GOES-East GeoColor","NASA daily world","NASA near observer"};
String imageObserved[4],imageDownloaded[4],imageUpdateNotice[4];
String imageStamp(int index){String raw=imageObserved[index];int y=0,m=0,d=0;if(raw.startsWith("Daily composite / ")&&sscanf(raw.c_str()+18,"%d-%d-%d",&y,&m,&d)==3){presentation::Civil c={y,m,d,0,0,0};if(presentation::valid(c)){char b[24];presentation::dateText(b,sizeof(b),c,displayPrefs.date);return String("Daily composite / ")+b+" (UTC day)";}}char week[4]={},month[4]={};int h=0,min=0,sec=0;if(sscanf(raw.c_str(),"%3s, %d %3s %d %d:%d:%d",week,&d,month,&y,&h,&min,&sec)==7){const char *months="JanFebMarAprMayJunJulAugSepOctNovDec";const char *pos=strstr(months,month);if(pos&&strlen(month)==3){m=int(pos-months)/3+1;presentation::Civil c={y,m,d,h,min,sec};if(presentation::valid(c))return String("Observed / ")+displayStamp(presentation::epoch(c));}}if(!raw.isEmpty())return raw;return String("Downloaded / ")+displayStamp(imageChecked[index]);}
struct Result{int job=0,provider=0,status=0,wifiReason=0,wifiStage=0,beginStatus=0,tls=0;uint32_t heap=0,largest=0,wifiMs=0,httpMs=0,bodyMs=0,bytes=0,totalMs=0,retryAfter=0;unsigned attempts=0;int expected=-1,bodyCode=0;dreadnet::Failure failure=dreadnet::Failure::Transient;int rssi=-127,channel=0;bool wifiOff=false,stopAck=false,ok=false;uint8_t *data=nullptr;size_t size=0;char observed[64]={},error[96]={};};
struct Request{int job=0,provider=0;char ssid[33]={},password[65]={},url[768]={};uint8_t bssid[6]={};int channel=0;bool pinned=false,system=false;};
std::atomic<bool> netBusy{false},cancelNet{false};std::atomic<int> netPhase{0},netAttempt{0},netAttemptLimit{1};std::atomic<uint32_t> netRetryUntil{0};QueueHandle_t resultQueue=nullptr;
struct AttemptInfo {int job,provider,attempt,status,tls,reason,rssi,channel,expected,bodyCode;uint32_t wifiMs,httpMs,bodyMs,bytes;bool retryable,wifiOff,stopAck;};
AttemptInfo attemptInfo[3];std::atomic<unsigned> attemptsReady{0};unsigned attemptsPrinted=0;
String networkStepText(){int phase=netPhase.load();const char *step=cancelNet?"Cancelling update":phase==1?"Joining Wi-Fi":phase==2?"Securing request":phase==4?"Receiving data":phase==5?"Retrying after pause":"Finishing / radio off";String out=String(step)+" / "+String(netAttempt.load())+" of "+String(netAttemptLimit.load());if(phase==5){int32_t left=int32_t(netRetryUntil.load()-millis());out+=" / "+String(max(0,int(left+999)/1000))+"s";}else out+=" / "+String((millis()-netStarted)/1000)+"s";return out;}
// Share the UTC RTC cache with the header; manual clock edits invalidate it immediately.
double now(){return double(displayEpoch());}
String utc(double epoch,bool date=false){return displayStamp(int64_t(epoch),date,!date);}
String path(const String &name){return "/DreadPagerAlpha/space-v1/"+name;}
bool atomicSave(const String &name,const uint8_t *data,size_t size){if(!sdReady)return false;SD.mkdir("/DreadPagerAlpha");SD.mkdir("/DreadPagerAlpha/space-v1");String target=path(name),temp=target+".new",previous=target+".previous";File f=SD.open(temp,FILE_WRITE);if(!f)return false;bool ok=f.write(data,size)==size;f.flush();f.close();if(!ok){SD.remove(temp);return false;}SD.remove(previous);if(SD.exists(target)&&!SD.rename(target,previous)){SD.remove(temp);return false;}if(!SD.rename(temp,target)){if(SD.exists(previous))SD.rename(previous,target);return false;}return true;}
bool saveText(const String &name,const String &text){return atomicSave(name,(const uint8_t*)text.c_str(),text.length());}
String readText(const String &name,size_t maxBytes=8192){if(!sdReady)return "";File f=SD.open(path(name),FILE_READ);if(!f||f.size()>maxBytes){if(f)f.close();return "";}String s=f.readString();f.close();return s;}
bool usableOrbit(){double t=now();return orbit.valid&&t>0&&t-orbit.epoch>=-3600&&t-orbit.epoch<=DREAD_ORBIT_EXPIRE_SECONDS;}
void saveObserver(){settings.putDouble("sp_lat",observer.lat);settings.putDouble("sp_lon",observer.lon);settings.putDouble("sp_alt",observer.altMeters);settings.putBool("sp_loc",observer.valid);settings.putBool("sp_manual",manualObserver);lastObserverSave=millis();}
void clearObserver(){observer=dreadspace::Observer();manualObserver=true;settings.putBool("sp_loc",false);settings.putBool("sp_manual",true);settings.remove("sp_lat");settings.remove("sp_lon");settings.remove("sp_alt");search.running=false;search.count=0;positionValid=false;if(sdReady){SD.remove(path("passes.cache"));SD.remove(path("passes.cache.previous"));SD.remove(path("image-3.jpg"));SD.remove(path("image-3.jpg.previous"));SD.remove(path("image-3.meta"));SD.remove(path("image-3.meta.previous"));}imageChecked[3]=0;settings.remove("sp_img3");if(decodedImage==3){free(imagePixels);imagePixels=nullptr;decodedImage=-1;++imageGeneration;}}
void recalculate(){if(usableOrbit()&&dreadspace::validObserver(observer)){search.begin(&orbit,observer,now(),minElevation,DREAD_PASS_SEARCH_HOURS);planFrom=now();planSaved=false;selectedPass=0;lastPredict=millis();lastPaint=0;message="Calculating geometric passes...";}else{search.running=false;search.count=0;positionValid=false;}}
String passCache(){String s="DREADPASS1,"+String(orbit.epoch,6)+","+String(observer.lat,7)+","+String(observer.lon,7)+","+String(observer.altMeters,1)+","+String(minElevation)+","+String(planFrom,0)+"\n";for(int i=0;i<search.count;i++){auto &p=search.passes[i];s+=String(p.rise,3)+","+String(p.peak,3)+","+String(p.set,3)+","+String(p.maxEl,4)+","+String(p.riseAz,4)+","+String(p.setAz,4)+"\n";}return s;}
bool loadPasses(){String text=readText("passes.cache");double epoch,lat,lon,alt,from;int elev;if(sscanf(text.c_str(),"DREADPASS1,%lf,%lf,%lf,%lf,%d,%lf",&epoch,&lat,&lon,&alt,&elev,&from)!=6||fabs(epoch-orbit.epoch)>.01||fabs(lat-observer.lat)>.000001||fabs(lon-observer.lon)>.000001||fabs(alt-observer.altMeters)>.2||elev!=minElevation||now()<from||now()-from>21600)return false;int at=text.indexOf('\n')+1,count=0;while(at>0&&at<int(text.length())&&count<8){auto &p=search.passes[count];if(sscanf(text.c_str()+at,"%lf,%lf,%lf,%lf,%lf,%lf",&p.rise,&p.peak,&p.set,&p.maxEl,&p.riseAz,&p.setAz)!=6||p.rise<from-3600||p.rise>=p.peak||p.peak>=p.set||p.set>from+DREAD_PASS_SEARCH_HOURS*3600+60||p.maxEl<minElevation||p.maxEl>90)return false;++count;int next=text.indexOf('\n',at);if(next<0)break;at=next+1;}search.count=count;search.running=false;planFrom=from;planSaved=true;lastPredict=millis();return count>0;}
struct Decode{const uint8_t *data;size_t size,at;uint16_t *pixels;int width,height;};
size_t jpgRead(JDEC *jd,uint8_t *buffer,size_t n){auto *d=(Decode*)jd->device;n=min(n,d->size-d->at);if(buffer)memcpy(buffer,d->data+d->at,n);d->at+=n;return n;}
int jpgWrite(JDEC *jd,void *bitmap,JRECT *rect){auto *d=(Decode*)jd->device;uint8_t *rgb=(uint8_t*)bitmap;for(unsigned y=rect->top;y<=rect->bottom;y++)for(unsigned x=rect->left;x<=rect->right;x++){uint8_t r=*rgb++,g=*rgb++,b=*rgb++;if(x<unsigned(d->width)&&y<unsigned(d->height))d->pixels[y*d->width+x]=uint16_t((r>>3)<<11|(g>>2)<<5|(b>>3));}return 1;}
bool decodeImage(const uint8_t *bytes,size_t size,int provider){void *pool=ps_malloc(16384);if(!pool)return false;JDEC jd={};Decode d={bytes,size,0,nullptr,0,0};bool ok=jd_prepare(&jd,jpgRead,pool,16384,&d)==JDR_OK;int scale=0;if(ok){if(jd.width<16||jd.height<16||jd.width>1024||jd.height>1024)ok=false;while((jd.width>>scale)>512||(jd.height>>scale)>512)++scale;d.width=jd.width>>scale;d.height=jd.height>>scale;if(ok)d.pixels=(uint16_t*)ps_malloc(d.width*d.height*2);ok=ok&&d.pixels&&jd_decomp(&jd,jpgWrite,scale)==JDR_OK;}free(pool);if(!ok){free(d.pixels);return false;}free(imagePixels);imagePixels=d.pixels;imageWidth=d.width;imageHeight=d.height;decodedImage=provider;++imageGeneration;return true;}
bool loadImage(int provider){String file="image-"+String(provider)+".jpg";File f=sdReady?SD.open(path(file),FILE_READ):File();if(!f||f.size()>DREAD_IMAGE_MAX_BYTES){if(f)f.close();return false;}size_t n=f.size();uint8_t *data=(uint8_t*)ps_malloc(n);if(!data){f.close();return false;}bool ok=f.read(data,n)==n;f.close();ok=ok&&decodeImage(data,n,provider);free(data);return ok;}
String imageURL(int provider){if(provider==0)return DREAD_GOES_WEST_URL;if(provider==1)return DREAD_GOES_EAST_URL;time_t day=time_t(now())-86400*constrain(DREAD_GIBS_LAG_DAYS,1,14);struct tm t={};gmtime_r(&day,&t);char date[16];strftime(date,sizeof(date),"%Y-%m-%d",&t);double south=-90,north=90,west=-180,east=180;if(provider==3){if(!observer.valid)return "";south=max(-90.0,observer.lat-4);north=min(90.0,observer.lat+4);west=max(-180.0,observer.lon-7);east=min(180.0,observer.lon+7);}return String(DREAD_GIBS_WMS_URL)+"?SERVICE=WMS&VERSION=1.1.1&REQUEST=GetMap&LAYERS="+DREAD_GIBS_LAYER+"&STYLES=&SRS=EPSG:4326&BBOX="+String(west,4)+","+String(south,4)+","+String(east,4)+","+String(north,4)+"&WIDTH=512&HEIGHT=256&FORMAT=image/jpeg&TIME="+date;}
uint32_t jobRemaining(){return dreadnet::remaining(millis(),netStarted,uint32_t(constrain(DREAD_NETWORK_RETRY_BUDGET_SECONDS,60,300))*1000);}
void networkAttempt(const Request &request,Result &result){
 uint32_t start=millis();wifiReason=0;wifiStage=0;portENTER_CRITICAL(&wifiPeerMux);memset(wifiPeer,0,6);portEXIT_CRITICAL(&wifiPeerMux);collectWiFi=true;
 WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.setSleep(false);
 result.beginStatus=request.system?WiFi.begin():WiFi.begin(request.ssid,request.password,request.channel,request.pinned?request.bssid:nullptr);
 netPhase=1;uint32_t joinLimit=min(uint32_t(constrain(DREAD_WIFI_CONNECT_TIMEOUT_SECONDS,5,60))*1000,jobRemaining());
 while(WiFi.status()!=WL_CONNECTED&&!cancelNet&&millis()-start<joinLimit&&jobRemaining())vTaskDelay(pdMS_TO_TICKS(50));
 result.wifiMs=millis()-start;result.wifiReason=wifiReason;result.wifiStage=wifiStage;if(WiFi.status()==WL_CONNECTED){result.rssi=WiFi.RSSI();result.channel=WiFi.channel();}portENTER_CRITICAL(&wifiPeerMux);memcpy(lastWiFiPeer,wifiPeer,6);portEXIT_CRITICAL(&wifiPeerMux);
 if(cancelNet){result.failure=dreadnet::Failure::Cancelled;strcpy(result.error,"Update cancelled");}
 else if(!jobRemaining()){result.failure=dreadnet::Failure::Budget;strcpy(result.error,"Update time budget reached");}
 else if(WiFi.status()!=WL_CONNECTED){
  int reason=result.wifiReason;result.failure=reason==WIFI_REASON_AUTH_FAIL?dreadnet::Failure::Authentication:dreadnet::Failure::Transient;
  const char *why=reason==WIFI_REASON_AUTH_FAIL?"Authentication rejected / verify password":
   (reason==WIFI_REASON_HANDSHAKE_TIMEOUT||reason==WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT)?"Wi-Fi handshake timed out":
   (reason==WIFI_REASON_NO_AP_FOUND||reason==WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY||reason==WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD)?"Network unavailable / check 2.4GHz":
   result.wifiStage>=1?"Joined Wi-Fi / IP lease timed out":"Connection timed out";
  snprintf(result.error,sizeof(result.error),"%s",why);
 }else if(request.job==3){result.ok=true;result.failure=dreadnet::Failure::None;}
 else if(jobRemaining()<5000){result.failure=dreadnet::Failure::Budget;strcpy(result.error,"Update time budget reached");}
 else{
  // Divide the remaining window between TCP, secure handshake and headers.
  // DNS uses the SDK's own bounded resolver; the body also checks the job clock.
  uint32_t left=jobRemaining(),tcp=min(uint32_t(constrain(DREAD_HTTP_CONNECT_TIMEOUT_SECONDS,5,30))*1000,left/4),headers=min(uint32_t(20000),left/4),dns=min(uint32_t(10000),left/4);
  uint32_t handshake=min(uint32_t(constrain(DREAD_TLS_HANDSHAKE_TIMEOUT_SECONDS,5,60)),max(uint32_t(1),(left-tcp-headers-dns)/1000));
  BudgetSecureClient client(cancelNet,netStarted,uint32_t(constrain(DREAD_NETWORK_RETRY_BUDGET_SECONDS,60,300))*1000);client.setCACert(SPACE_PUBLIC_ROOTS);client.setHandshakeTimeout(handshake);client.setTimeout(headers);
  HTTPClient http;http.setConnectTimeout(tcp);http.setTimeout(headers);http.useHTTP10(true);http.setUserAgent(DREAD_SPACE_USER_AGENT);
  const char *wanted[]={"Last-Modified","Date","Retry-After","Transfer-Encoding"};http.collectHeaders(wanted,4);netPhase=2;
  tlsExternalAllocs=0;tlsInternalAllocs=0;result.heap=ESP.getFreeHeap();result.largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  if(!http.begin(client,request.url)){result.failure=dreadnet::Failure::Permanent;strcpy(result.error,"Invalid HTTPS endpoint");}
  else{
   uint32_t httpStarted=millis();result.status=http.GET();result.httpMs=millis()-httpStarted;
   if(result.status==200&&!cancelNet&&jobRemaining()){
    netPhase=4;size_t limit=request.job==1?8192:DREAD_IMAGE_MAX_BYTES;result.expected=http.getSize();
    uint32_t bodyLimit=min(uint32_t(constrain(DREAD_NETWORK_TIMEOUT_SECONDS,5,120))*1000,jobRemaining());
    BoundedDownloadBuffer sink(limit,cancelNet,bodyLimit,uint32_t(constrain(DREAD_NETWORK_IDLE_TIMEOUT_SECONDS,5,30))*1000);
    if(result.expected>int(limit)){result.failure=dreadnet::Failure::Permanent;strcpy(result.error,"Download exceeds size limit");}
    else if(!sink.data){result.failure=dreadnet::Failure::Resource;strcpy(result.error,"Not enough image memory");}
    else{
     // Poll stalled identity bodies at one second. Chunk-header parsing keeps a
     // five-second read window; cancellation/deadlines set a stream error even
     // on a zero-byte write, avoiding the SDK's otherwise endless empty reads.
     String encoding=http.header("Transfer-Encoding");encoding.toLowerCase();client.setTimeout(encoding.indexOf("chunked")>=0?5000:1000);
     client.beginBody(bodyLimit);uint32_t bodyStarted=millis();result.bodyCode=http.writeToStream(&sink);result.bodyMs=millis()-bodyStarted;result.bytes=sink.size;
     if(result.bodyCode>0&&sink.size&&!client.readBudgetExpired()&&sink.failure()==dreadnet::BodyFailure::None&&!cancelNet&&jobRemaining()&&(result.expected<0||sink.size==size_t(result.expected))){
      result.data=sink.release();result.size=result.bytes;result.ok=true;result.failure=dreadnet::Failure::None;snprintf(result.observed,sizeof(result.observed),"%s",http.header("Last-Modified").c_str());if(request.provider>=2&&request.job==2){const char *date=strstr(request.url,"&TIME=");if(date)snprintf(result.observed,sizeof(result.observed),"Daily composite / %.10s",date+6);}
     }else if(cancelNet){result.failure=dreadnet::Failure::Cancelled;strcpy(result.error,"Update cancelled");}
     else if(!jobRemaining()){result.failure=dreadnet::Failure::Budget;strcpy(result.error,"Update time budget reached");}
     else{result.failure=sink.failure()==dreadnet::BodyFailure::Capacity?dreadnet::Failure::Permanent:dreadnet::Failure::Transient;snprintf(result.error,sizeof(result.error),"Incomplete image / %lu of %d bytes",(unsigned long)result.bytes,result.expected);}
    }
   }else if(cancelNet){result.failure=dreadnet::Failure::Cancelled;strcpy(result.error,"Update cancelled");}
   else if(!jobRemaining()){result.failure=dreadnet::Failure::Budget;strcpy(result.error,"Update time budget reached");}
   else if(result.status<0){
    char detail[96]={};result.tls=client.lastError(detail,sizeof(detail));
    bool transient=result.tls>=0||result.tls==-1||result.tls==MBEDTLS_ERR_SSL_TIMEOUT||result.tls==MBEDTLS_ERR_NET_CONN_RESET||result.tls==MBEDTLS_ERR_NET_RECV_FAILED||result.tls==MBEDTLS_ERR_NET_SEND_FAILED;
    result.failure=transient?dreadnet::Failure::Transient:dreadnet::Failure::Trust;
    if(result.tls==-1)strcpy(result.error,tlsExternalAllocs.load()+tlsInternalAllocs.load()==0?"Server connection timed out":"Secure connection incomplete");
    else if(result.tls<0)snprintf(result.error,sizeof(result.error),"TLS %d: %.70s",result.tls,detail);
    else{result.tls=0;snprintf(result.error,sizeof(result.error),"HTTPS %d: %.65s",result.status,http.errorToString(result.status).c_str());}
   }else{
    result.failure=result.status==408||result.status==500||result.status==502||result.status==503||result.status==504?dreadnet::Failure::Transient:dreadnet::Failure::Permanent;
    String wait=http.header("Retry-After");wait.trim();uint32_t seconds=0;
    if(result.status==429||result.status==503){if(!wait.isEmpty()&&dreadnet::retryAfter(wait.c_str(),seconds)){result.retryAfter=seconds;result.failure=result.status==429?dreadnet::Failure::RateLimited:result.failure;}else if(result.status==429||!wait.isEmpty()){result.retryAfter=900;result.failure=dreadnet::Failure::Permanent;}}
    snprintf(result.error,sizeof(result.error),"HTTPS update failed (%d)",result.status);
   }
   http.end();
  }
  client.stop();
 }
 collectWiFi=false;WiFi.setAutoReconnect(false);netPhase=3;uint32_t offBefore=wifiOffEvents.load();result.wifiOff=WiFi.mode(WIFI_OFF);
 uint32_t stoppedAt=millis();while(result.wifiOff&&wifiOffEvents.load()==offBefore&&millis()-stoppedAt<1000)vTaskDelay(pdMS_TO_TICKS(10));result.stopAck=wifiOffEvents.load()!=offBefore;
}
void networkWorker(void *parameter){
 Request *owned=(Request*)parameter;Request request=*owned;memset(owned->password,0,sizeof(owned->password));delete owned;
 const unsigned maximum=request.job==3?1:constrain(DREAD_NETWORK_MAX_ATTEMPTS,1,3);netAttemptLimit=maximum;Result result;
 for(unsigned attempt=1;attempt<=maximum;attempt++){
  result=Result();result.job=request.job;result.provider=request.provider;result.attempts=attempt;netAttempt=attempt;networkAttempt(request,result);
  uint32_t pause=dreadnet::retryDelay(attempt,result.retryAfter)+(result.retryAfter?0:esp_random()%501);
  bool retry=!cancelNet&&!result.ok&&result.wifiOff&&result.stopAck&&dreadnet::shouldRetry(result.failure,attempt,maximum,jobRemaining(),pause);
  attemptInfo[attempt-1]={result.job,result.provider,int(attempt),result.status,result.tls,result.wifiReason,result.rssi,result.channel,result.expected,result.bodyCode,result.wifiMs,result.httpMs,result.bodyMs,result.bytes,retry,result.wifiOff,result.stopAck};attemptsReady.store(attempt,std::memory_order_release);
  if(!retry)break;
  netPhase=5;netRetryUntil=millis()+pause;uint32_t paused=millis();while(!cancelNet&&jobRemaining()&&millis()-paused<pause)vTaskDelay(pdMS_TO_TICKS(50));
  if(cancelNet||!jobRemaining()){result.failure=cancelNet?dreadnet::Failure::Cancelled:dreadnet::Failure::Budget;strcpy(result.error,cancelNet?"Update cancelled":"Update time budget reached");break;}
 }
 result.totalMs=millis()-netStarted;if(!result.ok&&result.failure!=dreadnet::Failure::Cancelled&&maximum>1){char reason[96];snprintf(reason,sizeof(reason),"%s",result.error);snprintf(result.error,sizeof(result.error),"After %u attempt%s / %.65s",result.attempts,result.attempts==1?"":"s",reason);}
 memset(request.password,0,sizeof(request.password));memset(request.ssid,0,sizeof(request.ssid));xQueueSend(resultQueue,&result,portMAX_DELAY);vTaskDelete(nullptr);
}
void printNetworkAttempts(){unsigned ready=attemptsReady.load(std::memory_order_acquire);while(attemptsPrinted<ready){const auto &a=attemptInfo[attemptsPrinted++];Serial.printf("SPACE_ATTEMPT job=%d provider=%d attempt=%d http=%d tls=%d reason=%d retry=%d bytes=%lu expected=%d body_code=%d wifi_ms=%lu http_ms=%lu body_ms=%lu rssi=%d channel=%d wifi_off=%d stop_ack=%d\n",a.job,a.provider,a.attempt,a.status,a.tls,a.reason,a.retryable,(unsigned long)a.bytes,a.expected,a.bodyCode,(unsigned long)a.wifiMs,(unsigned long)a.httpMs,(unsigned long)a.bodyMs,a.rssi,a.channel,a.wifiOff,a.stopAck);}}
bool startNetwork(int job,int provider=0,bool forceImage=false){
 if(job==3&&!netBusy)wifiTestResult=0;
 if(netBusy){message="An update is already running";return false;}if(job==2&&provider==3&&!dreadspace::validObserver(observer)){message="Regional image needs GPS fix or manual location";return false;}if(discoveryBusy()||energyBenchmark||fileShareActive||bleLabActive||recon.running||recon.scanActive||spectrumRunning||NimBLEDevice::getScan()->isScanning()){message="Stop Wi-Fi/BLE/Spectrum/sharing first";return false;}if(!sdReady&&job!=3){message="microSD needed to retain downloads";return false;}double t=now();if(t<=0){message="Set date / time or sync GPS first";return false;}
 int providerKey=job==1?0:job==2?provider+1:-1;uint32_t pause=job==1?900:60;if(providerKey>=0&&providerFailed[providerKey]&&t<providerFailed[providerKey]+pause){message="Provider cooldown / try later";return false;}if(job==1&&orbitChecked&&t<orbitChecked+max(7200,DREAD_ORBIT_REFRESH_SECONDS)){message="Orbit cache is recent / refresh later";return false;}if(job==2&&!forceImage&&imageChecked[provider]&&t<imageChecked[provider]+DREAD_IMAGE_REFRESH_SECONDS){message="Image cache is recent / no download needed";if(loadImage(provider))view=IMAGE;return false;}
 String url=job==1?String(DREAD_ORBIT_URL):job==2?imageURL(provider):String("https://example.invalid");if(job!=3&&(!url.startsWith("https://")||url.indexOf('@')>=0||url.indexOf('\r')>=0||url.indexOf('\n')>=0)){message="HTTPS endpoint or observer unavailable";return false;}
 Request *r=new Request();r->job=job;r->provider=provider;r->system=!labWiFi&&useSystemWiFi&&ssid.isEmpty();snprintf(r->ssid,sizeof(r->ssid),"%s",(labWiFi?labSSID:ssid).c_str());snprintf(r->password,sizeof(r->password),"%s",(labWiFi?labPassword:password).c_str());snprintf(r->url,sizeof(r->url),"%s",url.c_str());if(!labWiFi&&!r->system&&diagnosticChannel&&diagnosticAPSSID==ssid){r->pinned=true;r->channel=diagnosticChannel;memcpy(r->bssid,diagnosticAP,6);}if(!r->system&&!r->ssid[0]){delete r;message="Configure Wi-Fi first";return false;}
 struct timeval tv={time_t(t),0};settimeofday(&tv,nullptr);cancelNet=false;netBusy=true;netPhase=1;netAttempt=1;netAttemptLimit=job==3?1:constrain(DREAD_NETWORK_MAX_ATTEMPTS,1,3);attemptsPrinted=0;attemptsReady.store(0,std::memory_order_release);netRetryUntil=0;netStarted=millis();if(job==3){wifiTestResult=0;wifiTestDetail="Testing connection...";}message="Connecting for bounded HTTPS update...";
 // An active BLE task is rejected above. Release its idle controller memory while
 // the exclusive Wi-Fi job runs; keep scan/advertising objects and their settings.
 bleSuspendedForNetwork=NimBLEDevice::isInitialized();
 if(bleSuspendedForNetwork&&!NimBLEDevice::deinit(false)){delete r;netBusy=false;bleSuspendedForNetwork=false;message="Could not pause idle Bluetooth";return false;}
 if(xTaskCreate(networkWorker,"space-net",12288,r,1,nullptr)!=pdPASS){delete r;netBusy=false;if(bleSuspendedForNetwork){NimBLEDevice::init("DreadPager");bleSuspendedForNetwork=false;}message="Not enough network-task memory";return false;}return true;
}
bool requestImage(int provider,bool force=false){if(provider<0||provider>3){message="Invalid image source";return false;}bool started=startNetwork(2,provider,force);imageUpdateNotice[provider]=started?String(""):message;return started;}
void cancel(){if(netBusy){cancelNet=true;message="Cancelling network update...";}}
void stopJobs(){cancel();leadMinutes=0;settings.putInt("sp_lead",0);search.running=false;}
void receiveNetwork(){printNetworkAttempts();Result result;if(!resultQueue||xQueueReceive(resultQueue,&result,0)!=pdTRUE)return;printNetworkAttempts();if(bleSuspendedForNetwork){bool restored=NimBLEDevice::init("DreadPager");Serial.printf("SPACE_BLE restored=%d\n",restored);bleSuspendedForNetwork=false;}netBusy=false;netPhase=0;double t=now();lastWiFiReason=result.wifiReason;lastWiFiStage=result.wifiStage;lastTLS=result.tls;if(result.job==2)imageUpdateNotice[result.provider]=result.ok?String(""):String(result.error);Serial.printf("SPACE_NET job=%d provider=%d stage=%d reason=%d begin=%d http=%d tls=%d heap=%lu largest=%lu lab=%d wifi_off=%d stop_ack=%d wifi_ms=%lu http_ms=%lu rssi=%d channel=%d\n",result.job,result.provider,result.wifiStage,result.wifiReason,result.beginStatus,result.status,result.tls,(unsigned long)result.heap,(unsigned long)result.largest,labWiFi,result.wifiOff,result.stopAck,(unsigned long)result.wifiMs,(unsigned long)result.httpMs,result.rssi,result.channel);Serial.printf("SPACE_RETRY_RESULT attempts=%u total_ms=%lu failure=%d bytes=%lu expected=%d body_code=%d body_ms=%lu\n",result.attempts,(unsigned long)result.totalMs,int(result.failure),(unsigned long)result.bytes,result.expected,result.bodyCode,(unsigned long)result.bodyMs);if(!result.ok){if(result.job!=3&&!cancelNet){int key=result.job==1?0:result.provider+1;providerFailed[key]=uint32_t(t)+uint32_t(max(0,int(result.retryAfter)-(result.job==1?900:60)));settings.putUInt(("sp_fail"+String(key)).c_str(),providerFailed[key]);}message=result.error;if(result.job==3){wifiTestResult=-1;wifiTestDetail=message;}}else if(result.job==3){wifiTestResult=1;wifiTestDetail=result.wifiOff?"Connected successfully / radio now off":"Connected / Wi-Fi shutdown needs attention";message=wifiTestDetail;}else if(result.job==1){dreadspace::Orbit candidate;if(candidate.loadCSV((char*)result.data)&&candidate.catalogId==25544&&fabs(t-candidate.epoch)<DREAD_ORBIT_EXPIRE_SECONDS&&atomicSave("iss.csv",result.data,result.size)){orbit=candidate;orbitLoaded=true;orbitChecked=uint32_t(t);settings.putUInt("sp_orbitcheck",orbitChecked);message="ISS orbit cached / Wi-Fi off";recalculate();}else message="Invalid/stale ISS data or cache write error";}else if(result.job==2){if(decodeImage(result.data,result.size,result.provider)&&atomicSave("image-"+String(result.provider)+".jpg",result.data,result.size)){imageChecked[result.provider]=uint32_t(t);settings.putUInt(("sp_img"+String(result.provider)).c_str(),uint32_t(t));imageObserved[result.provider]=result.observed;imageDownloaded[result.provider]=String((unsigned long)t);saveText("image-"+String(result.provider)+".meta",imageObserved[result.provider]+"\n"+imageDownloaded[result.provider]);message=result.wifiOff?"Image cached / Wi-Fi off":"Image cached / Wi-Fi shutdown needs attention";imageIndex=result.provider;view=IMAGE;}else{message="Image decode or microSD write failed";imageUpdateNotice[result.provider]=message;}}free(result.data);lastPaint=0;uiForcePaint=true;}
void begin(){
#if defined(MBEDTLS_PLATFORM_MEMORY) && !defined(MBEDTLS_PLATFORM_CALLOC_MACRO)
 tlsAllocatorReady=mbedtls_platform_set_calloc_free(tlsCalloc,tlsFree)==0;
#endif
 WiFi.onEvent([](arduino_event_id_t event,arduino_event_info_t info){if(event==ARDUINO_EVENT_WIFI_OFF){++wifiOffEvents;return;}if(!collectWiFi)return;if(event==ARDUINO_EVENT_WIFI_STA_CONNECTED){wifiStage=1;portENTER_CRITICAL(&wifiPeerMux);memcpy(wifiPeer,info.wifi_sta_connected.bssid,6);portEXIT_CRITICAL(&wifiPeerMux);}else if(event==ARDUINO_EVENT_WIFI_STA_GOT_IP)wifiStage=2;else if(event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED){wifiReason=info.wifi_sta_disconnected.reason;portENTER_CRITICAL(&wifiPeerMux);memcpy(wifiPeer,info.wifi_sta_disconnected.bssid,6);portEXIT_CRITICAL(&wifiPeerMux);}});for(int i=0;i<5;i++)providerFailed[i]=settings.getUInt(("sp_fail"+String(i)).c_str(),0);resultQueue=xQueueCreate(1,sizeof(Result));ssid=settings.getString("sp_ssid","");password=settings.getString("sp_psk","");useSystemWiFi=settings.getBool("sp_system",true);leadMinutes=settings.getInt("sp_lead",0);if(leadMinutes!=0&&leadMinutes!=1&&leadMinutes!=5&&leadMinutes!=10)leadMinutes=0;minElevation=settings.getInt("sp_elev",DREAD_PASS_MIN_ELEVATION);if(minElevation!=0&&minElevation!=5&&minElevation!=10&&minElevation!=20&&minElevation!=30)minElevation=DREAD_PASS_MIN_ELEVATION;lastAlerted=settings.getULong64("sp_alerted",0);observer.lat=settings.getDouble("sp_lat",0);observer.lon=settings.getDouble("sp_lon",0);observer.altMeters=settings.getDouble("sp_alt",0);observer.valid=settings.getBool("sp_loc",false);manualObserver=settings.getBool("sp_manual",false);observer.valid=dreadspace::validObserver(observer);orbitChecked=settings.getUInt("sp_orbitcheck",0);lastNetwork=settings.getUInt("sp_netfail",0);String csv=readText("iss.csv");orbitLoaded=csv.length()&&orbit.loadCSV(csv.c_str())&&orbit.catalogId==25544;for(int i=0;i<4;i++){imageChecked[i]=settings.getUInt(("sp_img"+String(i)).c_str(),0);String meta=readText("image-"+String(i)+".meta",256);int nl=meta.indexOf('\n');if(nl>=0){imageObserved[i]=meta.substring(0,nl);imageDownloaded[i]=meta.substring(nl+1);}}if(!loadPasses()&&leadMinutes)recalculate();}
void tick(){receiveNetwork();if(view==CLOSED&&!leadMinutes){search.running=false;return;}double t=now();if(!manualObserver&&instance.gps.location.isValid()&&instance.gps.location.age()<2000){double lat=instance.gps.location.lat(),lon=instance.gps.location.lng();if(!observer.valid||fabs(observer.lat-lat)>.01||fabs(observer.lon-lon)>.01){observer.lat=lat;observer.lon=lon;observer.altMeters=instance.gps.altitude.isValid()?instance.gps.altitude.meters():0;observer.valid=true;if(!lastObserverSave||millis()-lastObserverSave>900000)saveObserver();recalculate();}}
 if(!usableOrbit()||!dreadspace::validObserver(observer)){positionValid=false;return;}if(search.running){if(search.step(constrain(DREAD_PASS_SAMPLES_PER_TICK,1,16))){planSaved=saveText("passes.cache",passCache());message="Pass predictions cached / radio not required";lastPaint=0;}}
 if(!search.running&&((search.count&&t>search.passes[search.count-1].set)||millis()-lastPredict>3600000))recalculate();
 if(view==LIVE&&millis()-lastPosition>=1000){lastPosition=millis();positionValid=orbit.position(t,observer,position);}
 if(leadMinutes&&t-orbit.epoch<=DREAD_ORBIT_ALERT_MAX_AGE_SECONDS){for(int i=0;i<search.count;i++){auto &p=search.passes[i];if(p.rise>double(lastAlerted)+.5&&t>=p.rise-leadMinutes*60&&t<p.rise+30){lastAlerted=uint64_t(p.rise+.5);settings.putULong64("sp_alerted",lastAlerted);wakeScreen();view=LIVE;message="ISS pass alert / geometric prediction";notify();lastPaint=0;break;}}}
}
uint32_t nextWake(){double t=now();if(!leadMinutes||!usableOrbit()||t-orbit.epoch>DREAD_ORBIT_ALERT_MAX_AGE_SECONDS)return 0;for(int i=0;i<search.count;i++){auto &p=search.passes[i];double event=p.rise-leadMinutes*60;if(p.rise>double(lastAlerted)+.5&&event>t)return uint32_t(max(5.0,event-t-10));}return 0;}
void shutdown(){cancel();if(!search.running&&observer.valid&&orbit.valid)saveText("passes.cache",passCache());}
}
bool spaceNetworkBusy(){return space::netBusy;}
bool spaceWorking(){return space::netBusy||space::search.running;}
void spaceCancel(){space::cancel();}
void spaceStopJobs(){space::stopJobs();}
uint32_t spaceNextWakeSeconds(){return space::nextWake();}
void spaceShutdown(){space::shutdown();}
