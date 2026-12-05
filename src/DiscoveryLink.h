// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DiscoveryMerge.h"
#include "DiscoveryHttp.h"
#include "DiscoveryTelemetry.h"
#include <esp_heap_caps.h>
namespace companion {
constexpr uint16_t Port=8752;
constexpr uint32_t SessionMs=900000,IdleMs=300000;
struct Workspace {char header[769];uint8_t body[DL_MAX_FRAME],tx[DL_MAX_FRAME*2+192],payload[DL_MAX_PAYLOAD];dreadlink::HttpRequest request;dl_record incoming,base;dreadassets::Asset incomingAsset,baseAsset;dl_observation observation;};
Workspace *work=nullptr;uint8_t *socketBuffer=nullptr;WiFiServer server(Port);WiFiClient client;
bool active=false,paired=false,bleSuspended=false,headerDone=false,sending=false;
String ssid,psk,token,message="Pairing is configured over trusted USB";
uint32_t startedAt=0,lastActivity=0,clientStarted=0,clientProgress=0,requests=0,updates=0,readings=0,conflicts=0,denied=0;
uint32_t completedAt=0,transmitted=0,sendErrors=0;int lastSendError=0;
size_t headerUsed=0,bodyUsed=0,rawBodyUsed=0,txSize=0,txSent=0;uint8_t hexHigh=0;
bool hexKey(const String &s){if(s.length()!=32)return false;for(size_t i=0;i<s.length();i++)if(!isxdigit((unsigned char)s[i]))return false;return true;}
bool profileValid(const String &name,const String &key,const String &auth){if(name.length()<10||name.length()>32||!name.startsWith("DreadLink-")||!hexKey(key)||!hexKey(auth))return false;for(size_t i=0;i<name.length();i++)if(!isalnum((unsigned char)name[i])&&name[i]!='-')return false;return key!=auth;}
void load(){String saved=settings.getString("dl_pair","");int a=saved.indexOf('\n'),b=saved.indexOf('\n',a+1);if(a<0||b<0||saved.indexOf('\n',b+1)>=0){paired=false;return;}String name=saved.substring(0,a),key=saved.substring(a+1,b),auth=saved.substring(b+1);paired=profileValid(name,key,auth);if(paired){ssid=name;psk=key;token=auth;message="Paired / start the private link on both devices";}}
bool provision(const String &args){if(active){message="Disconnect before changing pairing";return false;}int a=args.indexOf(' '),b=args.indexOf(' ',a+1);if(a<0||b<0||args.indexOf(' ',b+1)>=0)return false;String name=args.substring(0,a),key=args.substring(a+1,b),auth=args.substring(b+1);if(!profileValid(name,key,auth))return false;String packed=name+"\n"+key+"\n"+auth;if(settings.putString("dl_pair",packed)!=packed.length()||settings.getString("dl_pair","")!=packed){message="Pairing could not be saved";return false;}load();return paired;}
void closeClient(){client.stop();headerUsed=bodyUsed=rawBodyUsed=txSize=txSent=0;headerDone=sending=false;completedAt=0;if(work){memset(work->header,0,sizeof(work->header));work->request=dreadlink::HttpRequest();}}
void stop(){closeClient();server.end();if(active){WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);}active=false;if(bleSuspended){bool ok=NimBLEDevice::init("DreadPager");bleSuspended=false;if(!ok)message="Link stopped / Bluetooth restart needs attention";}if(work){memset(work,0,sizeof(*work));free(work);work=nullptr;}if(socketBuffer){memset(socketBuffer,0,1024);free(socketBuffer);socketBuffer=nullptr;}}
bool start(){
 if(active)return true;if(!paired||!discovery::ready||!sdReady){message=!paired?"Pair the two devices over trusted USB first":"microSD / Discovery unavailable";return false;}
 if(discovery::finding||spaceWorking()||energyBenchmark||fileShareActive||bleLabActive||autoSurveySeconds||recon.running||recon.scanActive||spectrumRunning||NimBLEDevice::getScan()->isScanning()){message="Stop other Wi-Fi / BLE / Spectrum jobs first";return false;}
 void *memory=ps_malloc(sizeof(Workspace));if(!memory){message="Not enough link workspace memory";return false;}work=new(memory)Workspace();socketBuffer=(uint8_t*)heap_caps_malloc(1024,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);if(!socketBuffer){stop();message="Not enough internal socket memory";return false;}
 bleSuspended=NimBLEDevice::isInitialized();if(bleSuspended&&!NimBLEDevice::deinit(false)){bleSuspended=false;stop();message="Could not pause Bluetooth";return false;}
 WiFi.persistent(false);WiFi.mode(WIFI_AP);esp_wifi_set_country_code("US",true);IPAddress ip(192,168,4,1),mask(255,255,255,0);
 if(!WiFi.softAPConfig(ip,ip,mask)||!WiFi.softAP(ssid.c_str(),psk.c_str(),6,false,1)){active=true;stop();message="Private link could not start";return false;}
 server.begin();startedAt=lastActivity=millis();active=true;message="Waiting for M1 / private direct Wi-Fi";return true;
}
bool forget(){if(active){message="Disconnect before forgetting pairing";return false;}bool ok=!settings.isKey("dl_pair")||settings.remove("dl_pair");if(!ok){message="Could not remove pairing";return false;}paired=false;ssid=psk=token="";message="Pairing forgotten / saved devices retained";return true;}
void toWire(const dreadassets::Asset &a,dl_record &out){memset(&out,0,sizeof(out));strcpy(out.name,a.name);strcpy(out.tag,a.tag);strcpy(out.notes,a.notes);out.count=a.identifierCount;for(unsigned i=0;i<out.count;i++){out.ids[i].kind=uint8_t(a.identifiers[i].kind);out.ids[i].hint=uint8_t(a.identifiers[i].hint);strcpy(out.ids[i].value,a.identifiers[i].value);}}
bool fromWire(const dl_record &record,dreadassets::Asset &out){out=dreadassets::Asset();strcpy(out.name,record.name);strcpy(out.tag,record.tag);strcpy(out.notes,record.notes);out.identifierCount=record.count;for(unsigned i=0;i<record.count;i++){out.identifiers[i].kind=dreadassets::Kind(record.ids[i].kind);out.identifiers[i].hint=dreadassets::Hint(record.ids[i].hint);strcpy(out.identifiers[i].value,record.ids[i].value);out.identifiers[i].hash=dreadassets::identityHash(out.identifiers[i].kind,out.identifiers[i].value);}return dreadlink::validRecord(out);}
uint32_t revision(){uint32_t sum=2166136261U;for(unsigned i=0;i<discovery::catalog->count;i++){toWire(discovery::catalog->assets[i],work->base);dl_writer w={work->payload,sizeof(work->payload),0,1};dl_write_record(&w,&work->base);if(!w.ok)return 0;sum=dreadassets::fnv((const char*)work->payload,w.at,sum);}return sum?sum:1;}
void respond(unsigned http,uint8_t op,const uint8_t *data,size_t bytes){
 size_t framed=dl_frame(work->body,sizeof(work->body),op|0x80,data,bytes);if(!framed){closeClient();return;}
 const char *reason=http==200?"OK":http==401?"Unauthorized":http==409?"Conflict":http==404?"Not Found":"Bad Request";
 bool hex=work->request.hexResponse;int n=snprintf((char*)work->tx,192,"HTTP/1.1 %u %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n",http,reason,hex?"application/vnd.dreadlink.hex":"application/octet-stream",unsigned(framed*(hex?2:1)));
 if(n<0||n>=192){closeClient();return;}if(hex){const char digits[]="0123456789ABCDEF";for(size_t i=0;i<framed;i++){work->tx[n+i*2]=digits[work->body[i]>>4];work->tx[n+i*2+1]=digits[work->body[i]&15];}}else memcpy(work->tx+n,work->body,framed);txSize=n+framed*(hex?2:1);txSent=0;sending=true;clientProgress=millis();
}
void statusReply(unsigned http,uint8_t op,uint8_t status){work->payload[0]=status;respond(http,op,work->payload,1);}
void hello(){
 uint32_t rev=revision();dl_writer w={work->payload,sizeof(work->payload),0,1};dl_u8(&w,DL_OK);dl_u8(&w,1);dl_u16(&w,(uint16_t)discovery::catalog->count);dl_u16(&w,dreadassets::MaxAssets);dl_u8(&w,DL_NAME_MAX);dl_u8(&w,DL_TAG_MAX);dl_u8(&w,DL_NOTES_MAX);dl_u8(&w,DL_IDENTIFIERS_MAX);dl_u16(&w,0x7f);dl_u32(&w,rev);dl_u32(&w,(uint32_t)displayEpoch());dl_string(&w,"DreadPager",16);respond(200,DL_HELLO,work->payload,w.at);
}
void catalogPage(const char *query){
 const char *divider=strchr(query,'&');size_t length=divider?size_t(divider-query):strlen(query);uint32_t cursor=0,expected=0;
 if(!dreadlink::unsignedText(query,length,cursor,65535)){statusReply(400,DL_CATALOG,DL_INVALID);return;}
 if(divider){const char *value=divider+1;if(strncmp(value,"revision=",9)||!dreadlink::unsignedText(value+9,strlen(value+9),expected,UINT32_MAX)){statusReply(400,DL_CATALOG,DL_INVALID);return;}}
 uint32_t rev=revision();if(expected&&expected!=rev){statusReply(409,DL_CATALOG,DL_CONFLICT);return;}
 dl_writer w={work->payload,sizeof(work->payload),0,1};dl_u8(&w,cursor>=discovery::catalog->count?DL_STATUS_END:DL_OK);dl_u32(&w,rev);dl_u16(&w,(uint16_t)cursor);
 if(cursor<discovery::catalog->count){toWire(discovery::catalog->assets[cursor],work->incoming);dl_write_record(&w,&work->incoming);}if(!w.ok){statusReply(400,DL_CATALOG,DL_INVALID);return;}respond(200,DL_CATALOG,work->payload,w.at);
}
void upsert(){
 dl_reader r={};if(!dl_unframe(work->body,bodyUsed,DL_UPSERT,&r)){statusReply(400,DL_UPSERT,DL_INVALID);return;}uint8_t flags=dl_r8(&r);
 if(flags>1||!dl_read_record(&r,&work->incoming)||(flags&&!dl_read_record(&r,&work->base))||!r.ok||r.at!=r.size||!fromWire(work->incoming,work->incomingAsset)||(flags&&!fromWire(work->base,work->baseAsset))){statusReply(400,DL_UPSERT,DL_INVALID);return;}
 if(discovery::view==discovery::Edit||discovery::view==discovery::Draft||discovery::view==discovery::LinkSaved||discovery::view==discovery::ImportConfirm||discovery::view==discovery::DeleteConfirm){statusReply(409,DL_UPSERT,DL_BUSY);return;}
 *discovery::staging=*discovery::catalog;auto result=dreadlink::merge(*discovery::staging,work->incomingAsset,flags?&work->baseAsset:nullptr);
 uint8_t status=result==dreadlink::MergeResult::Conflict?DL_CONFLICT:result==dreadlink::MergeResult::MissingBase?DL_MISSING_BASE:result==dreadlink::MergeResult::Invalid?DL_INVALID:result==dreadlink::MergeResult::Full?DL_FULL:DL_OK;
 if(status==DL_CONFLICT||status==DL_MISSING_BASE){++conflicts;message="Name conflict / choose on M1; saved names retained";}
 if(status==DL_OK&&result!=dreadlink::MergeResult::Unchanged){if(discovery::storageBlocked||!discovery::commit(*discovery::staging))status=DL_STORAGE;else{++updates;message="Named device saved and verified";}}
 // Echo the current record after durable commit / on conflict. Local IDs are never exported.
 int index=discovery::assetFor(work->incomingAsset.identifiers[0].kind,work->incomingAsset.identifiers[0].value);uint32_t rev=revision();dl_writer w={work->payload,sizeof(work->payload),0,1};dl_u8(&w,status);dl_u32(&w,rev);
 if(index>=0){toWire(discovery::catalog->assets[index],work->incoming);dl_u8(&w,1);dl_write_record(&w,&work->incoming);}else dl_u8(&w,0);
 respond(status==DL_OK?200:409,DL_UPSERT,work->payload,w.at);uiForcePaint=true;lastPaint=0;
}
void observation(){
 dl_reader r={};if(!dl_unframe(work->body,bodyUsed,DL_OBSERVATION,&r)||!dl_read_observation(&r,&work->observation)){statusReply(400,DL_OBSERVATION,DL_INVALID);return;}
 uint8_t status=discovery::receiveTelemetry(work->observation,"ROOMScope M1");if(status==DL_OK&&discovery::lastTelemetryNew){++readings;message="M1 observations received / sample age retained";uiForcePaint=true;lastPaint=0;}statusReply(status==DL_OK?200:409,DL_OBSERVATION,status);
}
void route(){
 ++requests;lastActivity=millis();auto &r=work->request;
 if(!strcmp(r.method,"GET")&&!strcmp(r.target,"/v1/hello"))hello();
 else if(!strcmp(r.method,"GET")&&!strncmp(r.target,"/v1/catalog?cursor=",19))catalogPage(r.target+19);
 else if(!strcmp(r.method,"POST")&&!strcmp(r.target,"/v1/upsert"))upsert();
 else if(!strcmp(r.method,"POST")&&!strcmp(r.target,"/v1/observation"))observation();
 else statusReply(404,DL_HELLO,DL_INVALID);
}
void tick(){
 if(!active)return;if(millis()-startedAt>=SessionMs||millis()-lastActivity>=IdleMs){stop();message="Private link ended / radios released";return;}
 if(!client){closeClient();client=server.accept();if(client){client.setTimeout(0);client.setNoDelay(true);clientStarted=clientProgress=millis();}return;}
 if(millis()-clientStarted>15000||millis()-clientProgress>(sending?12000U:4000U)){closeClient();return;}
 if(sending){if(txSent==txSize)return;size_t chunk=min(size_t(1024),txSize-txSent);memcpy(socketBuffer,work->tx+txSent,chunk);int n=send(client.fd(),socketBuffer,chunk,MSG_DONTWAIT);if(n>0){txSent+=n;transmitted+=n;clientProgress=millis();}else if(n<0){++sendErrors;lastSendError=errno;}if(txSent==txSize)completedAt=millis();return;}
 for(unsigned budget=0;budget<512&&client.available();budget++){
  int value=client.read();if(value<0)break;clientProgress=millis();
  if(!headerDone){if(headerUsed>=768){statusReply(400,DL_HELLO,DL_INVALID);break;}work->header[headerUsed++]=char(value);work->header[headerUsed]=0;
   if(headerUsed>=4&&!memcmp(work->header+headerUsed-4,"\r\n\r\n",4)){
    if(!dreadlink::parseHttp(work->header,headerUsed,token.c_str(),work->request)){statusReply(400,DL_HELLO,DL_INVALID);break;}
    if(!work->request.authenticated){++denied;message="Peer authentication failed / check pairing";statusReply(401,DL_HELLO,DL_INVALID);break;}
    headerDone=true;if(!work->request.contentLength){route();break;}
   }
  }else{
   if(work->request.hexBody){int digit=value>='0'&&value<='9'?value-'0':value>='a'&&value<='f'?value-'a'+10:value>='A'&&value<='F'?value-'A'+10:-1;if(digit<0){statusReply(400,DL_HELLO,DL_INVALID);break;}if(!(rawBodyUsed&1))hexHigh=uint8_t(digit<<4);else{if(bodyUsed>=sizeof(work->body)){statusReply(400,DL_HELLO,DL_INVALID);break;}work->body[bodyUsed++]=hexHigh|uint8_t(digit);}}
   else{if(bodyUsed>=sizeof(work->body)){statusReply(400,DL_HELLO,DL_INVALID);break;}work->body[bodyUsed++]=uint8_t(value);}
   if(++rawBodyUsed==work->request.contentLength){route();break;}
  }
 }
}
void probeLocal(){
 if(!active||WiFi.softAPgetStationNum()){Serial.println("LINK_PROBE accepted=0");return;}
 WiFiClient probe;probe.setTimeout(300);char request[256],reply[512]={};size_t used=0;bool valid=false;
 int length=snprintf(request,sizeof(request),"GET /v1/hello HTTP/1.1\r\nHost: 192.168.4.1\r\nAuthorization: Bearer %s\r\nAccept: application/vnd.dreadlink.hex\r\nContent-Length: 0\r\n\r\n",token.c_str());
 bool connected=length>0&&length<(int)sizeof(request)&&probe.connect(IPAddress(127,0,0,1),Port,500);
 if(connected){probe.write((const uint8_t*)request,length);uint32_t start=millis();
  while(millis()-start<1500){tick();while(probe.available()&&used+1<sizeof(reply)){int value=probe.read();if(value<0)break;reply[used++]=char(value);reply[used]=0;}
   char *body=strstr(reply,"\r\n\r\n");if(body){body+=4;size_t count=used-size_t(body-reply);if(count>=16&&!(count&1)&&count/2<=128){uint8_t frame[128];bool hex=true;for(size_t i=0;i<count;i++){int value=body[i]>='0'&&body[i]<='9'?body[i]-'0':body[i]>='A'&&body[i]<='F'?body[i]-'A'+10:body[i]>='a'&&body[i]<='f'?body[i]-'a'+10:-1;if(value<0){hex=false;break;}if(!(i&1))frame[i/2]=uint8_t(value<<4);else frame[i/2]|=uint8_t(value);}dl_reader r={};valid=hex&&!strncmp(reply,"HTTP/1.1 200 ",13)&&dl_unframe(frame,count/2,DL_HELLO|0x80,&r)&&r.size>=2&&r.data[0]==DL_OK&&r.data[1]==1;}}
   if(valid)break;delay(2);
  }
 }
 probe.stop();closeClient();memset(request,0,sizeof(request));Serial.printf("LINK_PROBE accepted=1 connected=%d valid=%d bytes=%u\n",connected,valid,unsigned(used));
}
String info(bool secrets){if(!paired)return "Not paired\nInitial pairing uses trusted USB\nSaved devices are retained";if(secrets)return "Network "+ssid+"\nWi-Fi key\n"+psk+"\nLink key\n"+token;return String(active?"Direct Wi-Fi link ON":"Direct Wi-Fi link OFF")+"\n"+(active?"Stations "+String(WiFi.softAPgetStationNum())+" / "+String((SessionMs-(millis()-startedAt))/1000)+"s remaining":"Start here, then open link on M1")+"\nNames saved "+String(updates)+" / readings "+String(readings)+"\nConflicts "+String(conflicts)+" / private pairing\nNo PC needed while connected";}
}
bool companionBusy(){return companion::active;}
bool companionPaired(){return companion::paired;}
bool companionStart(){return companion::start();}
void companionStop(){companion::stop();}
bool companionForget(){return companion::forget();}
String companionInfo(bool secrets){return companion::info(secrets);}
String companionMessage(){return companion::message;}
bool companionConsole(const String &line){
 if(line.startsWith("link-pair ")){bool ok=companion::provision(line.substring(10));Serial.printf("LINK_PAIR accepted=%d\n",ok);}
 else if(line=="link-start")Serial.printf("LINK_START accepted=%d\n",companion::start());
 else if(line=="link-probe")companion::probeLocal();
 else if(line=="link-stop"){companion::stop();Serial.println("LINK_STOP active=0");}
 else if(line=="link-status")Serial.printf("LINK active=%d paired=%d stations=%d requests=%lu updates=%lu readings=%lu conflicts=%lu denied=%lu tx=%lu tx_errors=%lu tx_errno=%d ap_ip=%s\n",companion::active,companion::paired,companion::active?WiFi.softAPgetStationNum():0,(unsigned long)companion::requests,(unsigned long)companion::updates,(unsigned long)companion::readings,(unsigned long)companion::conflicts,(unsigned long)companion::denied,(unsigned long)companion::transmitted,(unsigned long)companion::sendErrors,companion::lastSendError,WiFi.softAPIP().toString().c_str());
 else return false;lastPaint=0;return true;
}
