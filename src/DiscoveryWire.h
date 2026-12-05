// SPDX-License-Identifier: GPL-3.0-or-later
// DreadLink v1. Portable C11 / C++ codec; no native padding or heap allocation.
#ifndef DREADLINK_WIRE_H
#define DREADLINK_WIRE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#define DL_MAX_PAYLOAD 1024U
#define DL_MAX_FRAME (DL_MAX_PAYLOAD+8U)
#define DL_UNKNOWN_AGE UINT32_C(0xffffffff)
#define DL_NAME_MAX 32U
#define DL_TAG_MAX 24U
#define DL_NOTES_MAX 48U
#define DL_ID_MAX 80U
#define DL_PROTOCOL_MAX 24U
#define DL_IDENTIFIERS_MAX 4U
enum {DL_HELLO=1,DL_CATALOG=2,DL_UPSERT=3,DL_OBSERVATION=4};
enum {DL_OK=0,DL_STATUS_END=1,DL_CONFLICT=2,DL_INVALID=3,DL_FULL=4,DL_BUSY=5,DL_STORAGE=6,DL_MISSING_BASE=7,DL_STALE=8};
enum {DL_TEMP=1,DL_HUMIDITY=2,DL_PRESSURE=4,DL_BATTERY=8};
typedef struct {uint8_t kind,hint;char value[DL_ID_MAX+1];} dl_identifier;
typedef struct {char name[DL_NAME_MAX+1],tag[DL_TAG_MAX+1],notes[DL_NOTES_MAX+1];uint8_t count;dl_identifier ids[DL_IDENTIFIERS_MAX];} dl_record;
typedef struct {
 uint8_t kind,metrics,channel,checksum_valid;
 int16_t rssi_dbm;uint32_t frequency_hz,sensor_id,sample_utc,age_ms,boot_id,sequence;
 int32_t temperature_millic;uint16_t humidity_permille;uint32_t pressure_pa;uint8_t battery_low;
 char identifier[DL_ID_MAX+1],protocol[DL_PROTOCOL_MAX+1];
} dl_observation;
typedef struct {uint8_t *data;size_t capacity,at;int ok;} dl_writer;
typedef struct {const uint8_t *data;size_t size,at;int ok;} dl_reader;
static inline void dl_put(dl_writer *w,const void *p,size_t n){if(!w->ok||w->at>w->capacity||n>w->capacity-w->at){w->ok=0;return;}memcpy(w->data+w->at,p,n);w->at+=n;}
static inline void dl_u8(dl_writer *w,uint8_t n){dl_put(w,&n,1);}
static inline void dl_u16(dl_writer *w,uint16_t n){uint8_t b[2]={(uint8_t)n,(uint8_t)(n>>8)};dl_put(w,b,2);}
static inline void dl_u32(dl_writer *w,uint32_t n){uint8_t b[4]={(uint8_t)n,(uint8_t)(n>>8),(uint8_t)(n>>16),(uint8_t)(n>>24)};dl_put(w,b,4);}
static inline uint8_t dl_r8(dl_reader *r){if(!r->ok||r->at>=r->size){r->ok=0;return 0;}return r->data[r->at++];}
static inline uint16_t dl_r16(dl_reader *r){uint16_t a=dl_r8(r),b=dl_r8(r);return (uint16_t)(a|(b<<8));}
static inline uint32_t dl_r32(dl_reader *r){uint32_t a=dl_r16(r),b=dl_r16(r);return a|(b<<16);}
static inline int dl_text_valid(const char *s,size_t max,int required){
 if(!s||!memchr(s,0,max+1))return 0;size_t n=strlen(s);if(required&&!n)return 0;
 const char *p=s;while(*p==' ')++p;if((required&&!*p)||*p=='='||*p=='+'||*p=='-'||*p=='@')return 0;
 for(p=s;*p;p++)if((unsigned char)*p<32||(unsigned char)*p>126)return 0;return n<=max;
}
static inline void dl_string(dl_writer *w,const char *s,size_t max){if(!dl_text_valid(s,max,0)){w->ok=0;return;}size_t n=strlen(s);dl_u8(w,(uint8_t)n);dl_put(w,s,n);}
static inline void dl_read_string(dl_reader *r,char *out,size_t max){uint8_t n=dl_r8(r);if(!r->ok||n>max||r->at>r->size||n>r->size-r->at){r->ok=0;out[0]=0;return;}memcpy(out,r->data+r->at,n);out[n]=0;r->at+=n;if(memchr(out,0,n)||!dl_text_valid(out,max,0))r->ok=0;}
static inline int dl_record_valid(const dl_record *a){
 if(!a||!dl_text_valid(a->name,DL_NAME_MAX,1)||!dl_text_valid(a->tag,DL_TAG_MAX,0)||!dl_text_valid(a->notes,DL_NOTES_MAX,0)||!a->count||a->count>DL_IDENTIFIERS_MAX)return 0;
 for(unsigned i=0;i<a->count;i++){const dl_identifier *id=a->ids+i;if(id->kind>6||id->hint>4||!dl_text_valid(id->value,DL_ID_MAX,1))return 0;
  for(unsigned j=0;j<i;j++)if(id->kind==a->ids[j].kind&&!strcmp(id->value,a->ids[j].value))return 0;}return 1;
}
static inline void dl_write_record(dl_writer *w,const dl_record *a){
 if(!dl_record_valid(a)){w->ok=0;return;}dl_string(w,a->name,DL_NAME_MAX);dl_string(w,a->tag,DL_TAG_MAX);dl_string(w,a->notes,DL_NOTES_MAX);dl_u8(w,a->count);
 for(unsigned i=0;i<a->count;i++){dl_u8(w,a->ids[i].kind);dl_u8(w,a->ids[i].hint);dl_string(w,a->ids[i].value,DL_ID_MAX);}
}
static inline int dl_read_record(dl_reader *r,dl_record *a){
 memset(a,0,sizeof(*a));dl_read_string(r,a->name,DL_NAME_MAX);dl_read_string(r,a->tag,DL_TAG_MAX);dl_read_string(r,a->notes,DL_NOTES_MAX);a->count=dl_r8(r);
 if(!r->ok||!a->count||a->count>DL_IDENTIFIERS_MAX){r->ok=0;return 0;}
 for(unsigned i=0;i<a->count;i++){a->ids[i].kind=dl_r8(r);a->ids[i].hint=dl_r8(r);dl_read_string(r,a->ids[i].value,DL_ID_MAX);}
 if(!dl_record_valid(a))r->ok=0;return r->ok;
}
static inline size_t dl_frame(uint8_t *out,size_t capacity,uint8_t opcode,const uint8_t *payload,size_t n){
 if(!out||n>DL_MAX_PAYLOAD||capacity<n+8||(!payload&&n))return 0;if(n)memmove(out+8,payload,n);memcpy(out,"DLP1",4);out[4]=opcode;out[5]=0;out[6]=(uint8_t)n;out[7]=(uint8_t)(n>>8);return n+8;
}
static inline int dl_unframe(const uint8_t *in,size_t size,uint8_t opcode,dl_reader *out){
 if(!in||size<8||memcmp(in,"DLP1",4)||in[4]!=opcode||in[5])return 0;size_t n=(size_t)in[6]|((size_t)in[7]<<8);if(n>DL_MAX_PAYLOAD||n+8!=size)return 0;out->data=in+8;out->size=n;out->at=0;out->ok=1;return 1;
}
static inline int dl_protocol_valid(const char *p){if(!p||!memchr(p,0,DL_PROTOCOL_MAX+1)||!*p)return 0;for(;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='0'&&*p<='9')||*p=='_'))return 0;return 1;}
static inline int dl_sensor_key(char *out,size_t capacity,uint32_t hz,const char *protocol,uint8_t channel,uint32_t sensor){
 if(!dl_protocol_valid(protocol)||hz<1000000U||channel>16)return 0;int n=snprintf(out,capacity,"rf:%lu:%s:ch%u:%08lX",(unsigned long)hz,protocol,(unsigned)channel,(unsigned long)sensor);return n>0&&(size_t)n<capacity;
}
static inline int dl_utc_valid(uint32_t t){return !t||(t>=1577836800U&&t<=4102444799U);}
static inline int dl_observation_valid(const dl_observation *o){
 if(!o||o->kind>6||!dl_text_valid(o->identifier,DL_ID_MAX,1)||!dl_utc_valid(o->sample_utc)||!o->boot_id||!o->sequence||(o->age_ms!=DL_UNKNOWN_AGE&&o->age_ms>86400000U)||o->metrics>15||o->battery_low>1||o->checksum_valid>1)return 0;
 if(o->rssi_dbm!=-32768&&(o->rssi_dbm<-127||o->rssi_dbm>=0))return 0;
 if((o->metrics&DL_TEMP)&&(o->temperature_millic<-150000||o->temperature_millic>250000))return 0;
 if((o->metrics&DL_HUMIDITY)&&o->humidity_permille>1000)return 0;
 if((o->metrics&DL_PRESSURE)&&o->pressure_pa>10000000U)return 0;
 if(o->metrics){char key[DL_ID_MAX+1];if(o->kind!=6||!o->checksum_valid||!dl_sensor_key(key,sizeof(key),o->frequency_hz,o->protocol,o->channel,o->sensor_id)||strcmp(key,o->identifier))return 0;}
 else if(o->protocol[0]||o->checksum_valid||o->sensor_id||o->channel||o->frequency_hz)return 0;
 return 1;
}
static inline size_t dl_write_observation(uint8_t *out,size_t capacity,const dl_observation *o){
 if(!dl_observation_valid(o))return 0;dl_writer w={out,capacity,0,1};dl_u8(&w,o->kind);dl_u8(&w,o->metrics);dl_u8(&w,o->channel);dl_u8(&w,o->checksum_valid);dl_u16(&w,(uint16_t)o->rssi_dbm);
 dl_u32(&w,o->frequency_hz);dl_u32(&w,o->sensor_id);dl_u32(&w,o->sample_utc);dl_u32(&w,o->age_ms);dl_u32(&w,o->boot_id);dl_u32(&w,o->sequence);dl_u32(&w,(uint32_t)o->temperature_millic);dl_u16(&w,o->humidity_permille);dl_u32(&w,o->pressure_pa);dl_u8(&w,o->battery_low);dl_string(&w,o->identifier,DL_ID_MAX);dl_string(&w,o->protocol,DL_PROTOCOL_MAX);return w.ok?w.at:0;
}
static inline int dl_read_observation(dl_reader *r,dl_observation *o){
 memset(o,0,sizeof(*o));o->kind=dl_r8(r);o->metrics=dl_r8(r);o->channel=dl_r8(r);o->checksum_valid=dl_r8(r);o->rssi_dbm=(int16_t)dl_r16(r);o->frequency_hz=dl_r32(r);o->sensor_id=dl_r32(r);o->sample_utc=dl_r32(r);o->age_ms=dl_r32(r);o->boot_id=dl_r32(r);o->sequence=dl_r32(r);o->temperature_millic=(int32_t)dl_r32(r);o->humidity_permille=dl_r16(r);o->pressure_pa=dl_r32(r);o->battery_low=dl_r8(r);dl_read_string(r,o->identifier,DL_ID_MAX);dl_read_string(r,o->protocol,DL_PROTOCOL_MAX);return r->ok&&r->at==r->size&&dl_observation_valid(o);
}
#endif
