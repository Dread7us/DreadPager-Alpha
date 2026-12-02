#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace dread {
struct FrameInfo {
    uint8_t type=0,subtype=0,station[6]={};
    bool hasStation=false,eapol=false,protectedFrame=false;
};
inline bool sameMac(const uint8_t *a,const uint8_t *b) { return memcmp(a,b,6)==0; }
// Strict BSSID attribution. Control and four-address WDS frames lack a usable
// selected-AP BSSID here and are excluded, rather than broadening the scope.
inline bool inspectScopedFrame(const uint8_t *frame,size_t length,const uint8_t *scope,FrameInfo &info) {
    info=FrameInfo{};
    if(!frame||!scope||length<24) return false;
    uint16_t fc=frame[0]|(uint16_t(frame[1])<<8);
    if((fc&3)!=0) return false;
    info.type=(fc>>2)&3; info.subtype=(fc>>4)&15;
    bool toDS=fc&0x100,fromDS=fc&0x200;
    const uint8_t *bssid=nullptr;
    if(info.type==0) bssid=frame+16;
    else if(info.type==2) {
        if(toDS&&fromDS) return false;
        bssid=toDS?frame+4:(fromDS?frame+10:frame+16);
    } else return false;
    if(!sameMac(bssid,scope)) return false;
    size_t header=24;
    if(info.type==2&&(info.subtype&8)) { header+=2; if(fc&0x8000) header+=4; }
    if(length<header) return false;
    const uint8_t *source=frame+10,*dest=frame+4;
    const uint8_t *station=sameMac(source,scope)?dest:source;
    if(!(station[0]&1)&&!sameMac(station,scope)) {
        memcpy(info.station,station,6); info.hasStation=true;
    }
    info.protectedFrame=fc&0x4000;
    if(info.type==2&&!info.protectedFrame) {
        const uint8_t llc[]={0xaa,0xaa,3,0,0,0,0x88,0x8e};
        if(length>=header+sizeof(llc)) info.eapol=memcmp(frame+header,llc,sizeof(llc))==0;
    }
    return true;
}
} // namespace dread
