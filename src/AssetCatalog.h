// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
namespace dreadassets {
constexpr unsigned MaxAssets=128,MaxIdentifiers=4,Columns=15;
constexpr size_t MaxFileBytes=262144;
enum class Kind:uint8_t {WiFiAP,WiFiClient,BLEAddress,IBeacon,NFCUID,LoRaID,External};
enum class Hint:uint8_t {Observed,PublicAddress,LocalAddress,RotatingAddress,ProtocolID};
struct Identifier {Kind kind=Kind::WiFiAP;Hint hint=Hint::Observed;uint32_t hash=0;char value[81]={};};
struct Asset {
 uint32_t id=0;char name[33]={},tag[25]={},notes[49]={},lastReceiver[17]={};Identifier identifiers[MaxIdentifiers];uint8_t identifierCount=0;
 uint32_t lastSeen=0,positionTime=0;int rssi=-127;double latitude=0,longitude=0,hdop=0;bool positionValid=false;
};
inline const char *kindName(Kind k){static const char *n[]={"Wi-Fi AP","Wi-Fi client","BLE address","iBeacon ID","NFC UID","LoRa ID","Companion ID"};return unsigned(k)<7?n[unsigned(k)]:"Unknown";}
inline const char *hintName(Hint h){static const char *n[]={"Observed / unverified","Public / spoofable","Local / may rotate","Private / may rotate","Protocol / unverified"};return unsigned(h)<5?n[unsigned(h)]:"Unverified";}
inline bool labelValid(const char *text,size_t maximum,bool required=false){if(!text||strlen(text)>maximum||(required&&!*text))return false;const char *p=text;while(*p==' ')++p;if(required&&!*p)return false;if(*p=='='||*p=='+'||*p=='-'||*p=='@')return false;for(p=text;*p;p++)if((unsigned char)*p<32||(unsigned char)*p>126)return false;return !required||*text;}
inline bool unsignedNumber(const char *s,uint32_t &value,uint32_t maximum=0xffffffffU){if(!s||!*s)return false;uint32_t n=0;for(;*s;s++){if(*s<'0'||*s>'9'||n>maximum/10)return false;unsigned d=unsigned(*s-'0');if(n==maximum/10&&d>maximum%10)return false;n=n*10+d;}value=n;return true;}
inline bool realNumber(const char *s,double &value){if(!s||!*s)return false;char *end=nullptr;value=strtod(s,&end);return *end==0&&isfinite(value);}
inline bool utcValid(uint32_t t){return !t||(t>=1577836800U&&t<=4102444799U);}
inline bool normalize(Kind kind,const char *input,char *out,size_t capacity){
 if(!input||capacity<2||unsigned(kind)>6)return false;size_t n=0;
 if(kind==Kind::WiFiAP||kind==Kind::WiFiClient||kind==Kind::BLEAddress||kind==Kind::NFCUID){
  char hex[21];for(const char *p=input;*p;p++){if(*p==':'||*p=='-'||(kind==Kind::NFCUID&&*p==' '))continue;if(!isxdigit((unsigned char)*p)||n>=20)return false;hex[n++]=char(toupper((unsigned char)*p));}
  if(kind==Kind::NFCUID){if(n!=8&&n!=14&&n!=20)return false;if(capacity<=n)return false;memcpy(out,hex,n);out[n]=0;return true;}
  if(n!=12||capacity<18)return false;
  if(kind!=Kind::BLEAddress){char first[3]={hex[0],hex[1],0};if(strtoul(first,nullptr,16)&1)return false;}
  for(unsigned i=0;i<6;i++){out[i*3]=hex[i*2];out[i*3+1]=hex[i*2+1];if(i<5)out[i*3+2]=':';}out[17]=0;return true;
 }
 if(kind==Kind::IBeacon){
  const char *slash=strchr(input,'/');if(!slash)return false;char uuid[33];for(const char *p=input;p<slash;p++){if(*p=='-')continue;if(!isxdigit((unsigned char)*p)||n>=32)return false;uuid[n++]=char(toupper((unsigned char)*p));}if(n!=32)return false;uuid[32]=0;
  const char *second=strchr(slash+1,'/');if(!second||second-slash>6)return false;char majorText[7];size_t digits=size_t(second-slash-1);if(!digits||digits>=sizeof(majorText))return false;memcpy(majorText,slash+1,digits);majorText[digits]=0;uint32_t major,minor;if(!unsignedNumber(majorText,major,65535)||!unsignedNumber(second+1,minor,65535))return false;
  int used=snprintf(out,capacity,"%s/%lu/%lu",uuid,(unsigned long)major,(unsigned long)minor);return used>0&&size_t(used)<capacity;
 }
 if(!isalnum((unsigned char)*input))return false;
 for(const char *p=input;*p;p++){unsigned char c=*p;if(!(isalnum(c)||c=='_'||c=='-'||c=='.'||c==':'||c=='/'))return false;if(n+1>=capacity||n>=80)return false;out[n++]=c;}out[n]=0;return n>0;
}
inline Hint addressHint(Kind kind,const char *canonical,uint8_t bleType=0){char first[3]={canonical[0],canonical[1],0};unsigned byte=strtoul(first,nullptr,16);if(kind==Kind::BLEAddress){if(bleType==0||bleType==2)return Hint::PublicAddress;return (byte&0xc0)==0xc0?Hint::LocalAddress:Hint::RotatingAddress;}if(kind==Kind::WiFiAP||kind==Kind::WiFiClient)return byte&2?Hint::LocalAddress:Hint::PublicAddress;return Hint::ProtocolID;}
inline uint32_t identityHash(Kind kind,const char *text){uint32_t hash=(2166136261U^uint8_t(kind))*16777619U;for(;*text;text++){hash^=uint8_t(*text);hash*=16777619U;}return hash;}
struct Catalog {
 Asset assets[MaxAssets];unsigned count=0;uint32_t nextID=1;
 int byID(uint32_t id)const{for(unsigned i=0;i<count;i++)if(assets[i].id==id)return int(i);return -1;}
 int find(Kind kind,const char *value,int *identifierIndex=nullptr)const{char key[81];if(!normalize(kind,value,key,sizeof(key)))return -1;uint32_t hash=identityHash(kind,key);for(unsigned i=0;i<count;i++)for(unsigned j=0;j<assets[i].identifierCount;j++)if(assets[i].identifiers[j].kind==kind&&assets[i].identifiers[j].hash==hash&&!strcmp(assets[i].identifiers[j].value,key)){if(identifierIndex)*identifierIndex=int(j);return int(i);}return -1;}
 int create(const char *name,const char *tag="",const char *notes=""){if(count>=MaxAssets||nextID>0x7fffffffU||!labelValid(name,32,true)||!labelValid(tag,24)||!labelValid(notes,48))return -1;Asset &a=assets[count];a=Asset();a.id=nextID++;strcpy(a.name,name);strcpy(a.tag,tag);strcpy(a.notes,notes);return int(count++);}
 bool addIdentifier(unsigned index,Kind kind,const char *value,Hint hint){if(index>=count||unsigned(hint)>4)return false;char key[81];if(!normalize(kind,value,key,sizeof(key)))return false;int existing=find(kind,key);if(existing>=0)return unsigned(existing)==index;Asset &a=assets[index];if(a.identifierCount>=MaxIdentifiers)return false;auto &id=a.identifiers[a.identifierCount++];id.kind=kind;id.hint=hint;id.hash=identityHash(kind,key);strcpy(id.value,key);return true;}
 bool rename(unsigned index,const char *name,const char *tag,const char *notes){if(index>=count||!labelValid(name,32,true)||!labelValid(tag,24)||!labelValid(notes,48))return false;strcpy(assets[index].name,name);strcpy(assets[index].tag,tag);strcpy(assets[index].notes,notes);return true;}
 bool remove(unsigned index){if(index>=count)return false;for(unsigned i=index+1;i<count;i++)assets[i-1]=assets[i];assets[--count]=Asset();return true;}
};
inline uint32_t fnv(const char *p,size_t n,uint32_t hash=2166136261U){for(size_t i=0;i<n;i++){hash^=uint8_t(p[i]);hash*=16777619U;}return hash;}
inline constexpr const char *CSVHeader="schema,asset_id,name,tag,notes,kind,identifier,hint,receiver,last_seen_utc,rssi,latitude,longitude,position_utc,hdop\n";
struct CsvFields {char value[Columns][129];};
inline bool splitRow(const char *line,size_t length,CsvFields &out){
 unsigned field=0;size_t used=0;bool quoted=false,closed=false,started=false;
 for(size_t i=0;i<=length;i++){
  char c=i==length?',':line[i];if(c=='\r'&&i+1==length)continue;
  if(quoted){if(c=='"'){if(i+1<length&&line[i+1]=='"'){if(used>=128)return false;out.value[field][used++]='"';++i;}else{quoted=false;closed=true;}}else{if(i==length||(unsigned char)c<32||(unsigned char)c>126||used>=128)return false;out.value[field][used++]=c;}continue;}
  if(c==','){if(field>=Columns)return false;out.value[field][used]=0;++field;used=0;closed=started=false;if(field==Columns)return i==length;continue;}
  if(closed)return false;if(!started&&c=='"'){quoted=started=true;continue;}if(c=='"'||(unsigned char)c<32||(unsigned char)c>126||used>=128)return false;started=true;out.value[field][used++]=c;
 }
 return !quoted&&field==Columns;
}
inline bool sameMetadata(const Asset &a,const Asset &b){return !strcmp(a.name,b.name)&&!strcmp(a.tag,b.tag)&&!strcmp(a.notes,b.notes)&&!strcmp(a.lastReceiver,b.lastReceiver)&&a.lastSeen==b.lastSeen&&a.rssi==b.rssi&&a.positionValid==b.positionValid&&a.latitude==b.latitude&&a.longitude==b.longitude&&a.positionTime==b.positionTime&&a.hdop==b.hdop;}
inline bool mergeRow(Catalog &catalog,const CsvFields &f){
 uint32_t schema,id,kind,hint,seen,positionTime;double rssi;if(!unsignedNumber(f.value[0],schema,1)||schema!=1||!unsignedNumber(f.value[1],id,0x7fffffffU)||!id||!unsignedNumber(f.value[5],kind,6)||!unsignedNumber(f.value[7],hint,4)||!unsignedNumber(f.value[9],seen)||!utcValid(seen)||!realNumber(f.value[10],rssi)||rssi<-127||rssi>0||rssi!=int(rssi)||!unsignedNumber(f.value[13],positionTime)||!utcValid(positionTime))return false;
 if(!labelValid(f.value[2],32,true)||!labelValid(f.value[3],24)||!labelValid(f.value[4],48)||!labelValid(f.value[8],16))return false;
 Asset row;row.id=id;strcpy(row.name,f.value[2]);strcpy(row.tag,f.value[3]);strcpy(row.notes,f.value[4]);strcpy(row.lastReceiver,f.value[8]);row.lastSeen=seen;row.rssi=int(rssi);row.positionTime=positionTime;
 if(*f.value[11]||*f.value[12]){if(!realNumber(f.value[11],row.latitude)||!realNumber(f.value[12],row.longitude)||fabs(row.latitude)>90||fabs(row.longitude)>180||!positionTime||!realNumber(f.value[14],row.hdop)||row.hdop<0||row.hdop>100)return false;row.positionValid=true;}else if(positionTime||*f.value[14])return false;
 int index=catalog.byID(id);if(index<0){if(catalog.count>=MaxAssets)return false;index=int(catalog.count++);catalog.assets[index]=row;if(id>=catalog.nextID)catalog.nextID=id+1;}else if(!sameMetadata(catalog.assets[index],row))return false;
 auto count=catalog.assets[index].identifierCount;if(!catalog.addIdentifier(unsigned(index),Kind(kind),f.value[6],Hint(hint)))return false;
 // Duplicate rows are rejected rather than quietly hiding a damaged import.
 return catalog.assets[index].identifierCount==count+1;
}
inline bool parseCSV(const char *data,size_t bytes,Catalog &candidate,CsvFields &scratch,bool requireSeal=true){
 if(!data||bytes>MaxFileBytes||bytes<strlen(CSVHeader)||memcmp(data,CSVHeader,strlen(CSVHeader)))return false;candidate.count=0;candidate.nextID=1;
 size_t at=strlen(CSVHeader);unsigned rows=0;bool sealed=false;
 while(at<bytes){size_t end=at;while(end<bytes&&data[end]!='\n')++end;if(end==bytes)return false;size_t length=end-at;
  if(length>=5&&!memcmp(data+at,"#END,",5)){char tail[64];if(length>=sizeof(tail))return false;memcpy(tail,data+at,length);tail[length]=0;unsigned declared=0;unsigned long next=0,hash=0;int prefix=0,consumed=0;if(sscanf(tail,"#END,%u,%lu,%n%lx%n",&declared,&next,&prefix,&hash,&consumed)!=3||size_t(consumed)!=length||declared!=rows||next<candidate.nextID||next>0x80000000UL||!next||hash!=fnv(tail,size_t(prefix),fnv(data,at))||end+1!=bytes)return false;candidate.nextID=uint32_t(next);sealed=true;at=end+1;break;}
  if(length>1024||!splitRow(data+at,length,scratch)||!mergeRow(candidate,scratch)||++rows>MaxAssets*MaxIdentifiers)return false;at=end+1;
 }
 return (!requireSeal||sealed)&&at==bytes;
}
struct Output {char *data;size_t capacity,used=0;bool ok=true;void add(const char *p,size_t n){if(!ok||n>capacity-used){ok=false;return;}memcpy(data+used,p,n);used+=n;}void text(const char *p){add(p,strlen(p));}void quoted(const char *p){text("\"");for(;*p;p++){if(*p=='"')text("\"");add(p,1);}text("\"");}};
inline size_t writeCSV(const Catalog &catalog,char *buffer,size_t capacity){
 Output out{buffer,capacity};out.text(CSVHeader);unsigned rows=0;
 for(unsigned i=0;i<catalog.count;i++){const Asset &a=catalog.assets[i];if(!a.identifierCount)return 0;for(unsigned j=0;j<a.identifierCount;j++){
  const auto &id=a.identifiers[j];char n[64];snprintf(n,sizeof(n),"1,%lu,",(unsigned long)a.id);out.text(n);out.quoted(a.name);out.text(",");out.quoted(a.tag);out.text(",");out.quoted(a.notes);snprintf(n,sizeof(n),",%u,",unsigned(id.kind));out.text(n);out.quoted(id.value);snprintf(n,sizeof(n),",%u,",unsigned(id.hint));out.text(n);out.quoted(a.lastReceiver);snprintf(n,sizeof(n),",%lu,%d,",(unsigned long)a.lastSeen,a.rssi);out.text(n);
  if(a.positionValid){snprintf(n,sizeof(n),"%.7f,%.7f,%lu,%.3f\n",a.latitude,a.longitude,(unsigned long)a.positionTime,a.hdop);out.text(n);}else out.text(",,0,\n");++rows;
 }}
 if(!out.ok)return 0;char seal[64];snprintf(seal,sizeof(seal),"#END,%u,%lu,",rows,(unsigned long)catalog.nextID);uint32_t sum=fnv(seal,strlen(seal),fnv(buffer,out.used));out.text(seal);snprintf(seal,sizeof(seal),"%08lx\n",(unsigned long)sum);out.text(seal);return out.ok?out.used:0;
}
inline void jsonQuoted(Output &out,const char *text){out.text("\"");for(;*text;text++){if(*text=='"'||*text=='\\')out.text("\\");out.add(text,1);}out.text("\"");}
inline size_t writeJSON(const Catalog &catalog,char *buffer,size_t capacity){
 Output out{buffer,capacity};char n[160];snprintf(n,sizeof(n),"{\"schema\":\"dreadpager.assets.v1\",\"next_id\":%lu,\"assets\":[",(unsigned long)catalog.nextID);out.text(n);
 for(unsigned i=0;i<catalog.count;i++){const Asset &a=catalog.assets[i];if(i)out.text(",");snprintf(n,sizeof(n),"{\"id\":%lu,\"name\":",(unsigned long)a.id);out.text(n);jsonQuoted(out,a.name);out.text(",\"tag\":");jsonQuoted(out,a.tag);out.text(",\"notes\":");jsonQuoted(out,a.notes);out.text(",\"identifiers\":[");
  for(unsigned j=0;j<a.identifierCount;j++){const auto &id=a.identifiers[j];if(j)out.text(",");snprintf(n,sizeof(n),"{\"kind\":%u,\"hint\":%u,\"value\":",unsigned(id.kind),unsigned(id.hint));out.text(n);jsonQuoted(out,id.value);out.text("}");}
  out.text("],\"last_receiver\":");jsonQuoted(out,a.lastReceiver);snprintf(n,sizeof(n),",\"last_seen_utc\":%lu,\"rssi_dbm\":%d,\"position\":",(unsigned long)a.lastSeen,a.rssi);out.text(n);
  if(a.positionValid){snprintf(n,sizeof(n),"{\"latitude\":%.7f,\"longitude\":%.7f,\"observed_utc\":%lu,\"hdop\":%.3f}",a.latitude,a.longitude,(unsigned long)a.positionTime,a.hdop);out.text(n);}else out.text("null");out.text("}");
 }out.text("]}\n");return out.ok?out.used:0;
}
struct SignalTrend {
 float smoothed=-127,baseline=-127,history[4]={};unsigned samples=0;uint32_t seenAt=0;
 void observe(int rssi,uint32_t now){if(rssi<-127||rssi>=0)return;if(!samples){smoothed=baseline=float(rssi);}else{baseline=history[samples>=4?samples%4:0];smoothed=.35f*rssi+.65f*smoothed;}history[samples%4]=smoothed;if(samples<100000)++samples;seenAt=now;}
 bool fresh(uint32_t now)const{return samples&&uint32_t(now-seenAt)<=15000;}
 const char *direction(uint32_t now)const{if(!fresh(now))return "Not seen recently";if(samples<3)return "Collecting signal";float change=smoothed-baseline;return change>=2?"Stronger":change<=-2?"Weaker":"Steady";}
 unsigned bars(uint32_t now)const{if(!fresh(now))return 0;int n=int((smoothed+100)/13)+1;return unsigned(n<1?1:n>5?5:n);}
};
}
