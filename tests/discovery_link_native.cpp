// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstring>
#include <vector>
#include <string>
#include "../src/DiscoveryMerge.h"
#define DL_END 0 /* Simulate the display driver macro that must not collide. */
#include "../src/DiscoveryWire.h"
#include "../src/DiscoveryHttp.h"
using namespace dreadassets;
static Asset sample(const char *name,const char *mac){Catalog c;int i=c.create(name,"Owned","Label verified");assert(i==0);assert(c.addIdentifier(i,Kind::WiFiAP,mac,Hint::LocalAddress));return c.assets[0];}
int main(){
 const char *token="00000000000000000000000000000000";std::string header="GET /v1/hello HTTP/1.1\r\nHost: 192.168.4.1\r\nAuthorization: Bearer "+std::string(token)+"\r\nContent-Length: 0\r\n\r\n";dreadlink::HttpRequest request;
 assert(dreadlink::parseHttp(header.data(),header.size(),token,request)&&request.authenticated);for(size_t n=0;n<header.size();n++)assert(!dreadlink::parseHttp(header.data(),n,token,request));
 std::string duplicate=header;duplicate.insert(duplicate.size()-2,"Content-Length: 0\r\n");assert(!dreadlink::parseHttp(duplicate.data(),duplicate.size(),token,request));std::string chunked=header;chunked.insert(chunked.size()-2,"Transfer-Encoding: chunked\r\n");assert(!dreadlink::parseHttp(chunked.data(),chunked.size(),token,request));assert(dreadlink::parseHttp(header.data(),header.size(),"10000000000000000000000000000000",request)&&!request.authenticated);
 Catalog c;Asset a=sample("Printer","02:00:00:00:00:01");assert(dreadlink::merge(c,a)==dreadlink::MergeResult::Added);assert(dreadlink::merge(c,a)==dreadlink::MergeResult::Unchanged);
 Asset remote=a;strcpy(remote.name,"Office printer");assert(dreadlink::merge(c,remote)==dreadlink::MergeResult::Conflict);assert(dreadlink::merge(c,remote,&a)==dreadlink::MergeResult::Updated);
 Asset local=c.assets[0];strcpy(c.assets[0].notes,"Edited on Pager");assert(dreadlink::merge(c,a,&local)==dreadlink::MergeResult::Conflict);assert(!strcmp(c.assets[0].notes,"Edited on Pager"));
 Asset unrelated=sample("Office printer","02:00:00:00:00:02");assert(dreadlink::merge(c,unrelated)==dreadlink::MergeResult::Added);assert(c.count==2);Asset conflict=c.assets[0];conflict.identifiers[1]=c.assets[1].identifiers[0];conflict.identifierCount=2;assert(dreadlink::merge(c,conflict)==dreadlink::MergeResult::Conflict);
 Catalog deleted;assert(dreadlink::merge(deleted,a,&a)==dreadlink::MergeResult::MissingBase);Asset unterminated=a;memset(unterminated.name,'x',sizeof(unterminated.name));assert(dreadlink::merge(c,unterminated)==dreadlink::MergeResult::Invalid);
 dl_record record={};strcpy(record.name,"Desk sensor");strcpy(record.tag,"Owned");record.count=1;record.ids[0].kind=6;record.ids[0].hint=4;strcpy(record.ids[0].value,"rf:433920000:oregon_v2:ch1:00001234");
 uint8_t buffer[DL_MAX_FRAME]={},body[DL_MAX_PAYLOAD]={};dl_writer writer={body,sizeof(body),0,1};dl_write_record(&writer,&record);assert(writer.ok);size_t frame=dl_frame(buffer,sizeof(buffer),DL_UPSERT,body,writer.at);assert(frame);dl_reader reader={};assert(dl_unframe(buffer,frame,DL_UPSERT,&reader));dl_record decoded={};assert(dl_read_record(&reader,&decoded)&&reader.at==reader.size);assert(!strcmp(decoded.name,record.name));
 for(size_t n=0;n<frame;n++)assert(!dl_unframe(buffer,n,DL_UPSERT,&reader));assert(!dl_unframe(buffer,frame,DL_CATALOG,&reader));buffer[5]=1;assert(!dl_unframe(buffer,frame,DL_UPSERT,&reader));buffer[5]=0;
 for(size_t n=0;n<writer.at;n++){dl_reader cut={body,n,0,1};assert(!dl_read_record(&cut,&decoded));}
 // An embedded NUL must not hide a second value behind an apparently valid label.
 uint8_t hidden[]={3,'A',0,'B'};dl_reader bad={hidden,sizeof(hidden),0,1};char text[33];dl_read_string(&bad,text,32);assert(!bad.ok);
 dl_observation o={};o.kind=6;o.metrics=DL_TEMP|DL_HUMIDITY|DL_BATTERY;o.channel=1;o.checksum_valid=1;o.rssi_dbm=-70;o.frequency_hz=433920000;o.sensor_id=0x1234;o.age_ms=1500;o.boot_id=1;o.sequence=1;o.temperature_millic=-1250;o.humidity_permille=555;o.battery_low=1;strcpy(o.protocol,"oregon_v2");assert(dl_sensor_key(o.identifier,sizeof(o.identifier),o.frequency_hz,o.protocol,o.channel,o.sensor_id));
 size_t n=dl_write_observation(body,sizeof(body),&o);assert(n);reader={body,n,0,1};dl_observation parsed={};assert(dl_read_observation(&reader,&parsed));assert(parsed.temperature_millic==-1250&&parsed.humidity_permille==555&&parsed.age_ms==1500);
 for(size_t length=0;length<n;length++){reader={body,length,0,1};assert(!dl_read_observation(&reader,&parsed));}
 o.checksum_valid=0;assert(!dl_observation_valid(&o));o.checksum_valid=1;o.humidity_permille=1001;assert(!dl_observation_valid(&o));o.humidity_permille=555;o.sensor_id++;assert(!dl_observation_valid(&o));o.sensor_id--;o.age_ms=DL_UNKNOWN_AGE;assert(dl_observation_valid(&o));
 for(unsigned seed=0;seed<20000;seed++){uint32_t x=seed+1;size_t length=seed%sizeof(body);for(size_t i=0;i<length;i++){x=x*1664525U+1013904223U;body[i]=(uint8_t)(x>>24);}reader={body,length,0,1};dl_read_record(&reader,&decoded);reader={body,length,0,1};dl_read_observation(&reader,&parsed);}
}
