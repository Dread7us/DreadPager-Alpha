#include <cassert>
#include <cstdio>
#include <vector>
#include "../src/DreadSerial.h"
int main(){
 const uint8_t text[]={1,2,3,4,5,6,7,8,9};
 mockHardware.reset(4,false);assert(Serial.write(text,sizeof(text))==4&&fakeTicks==0);assert(Serial.write(text,sizeof(text))==0&&fakeTicks==0);
 mockHardware.reset(4,false);{DreadSerialReplyScope reply;assert(Serial.write(text,sizeof(text))==4);assert(fakeTicks>=2000&&fakeTicks<=2001);}assert(dreadSerialReplyDepth==0);
 mockHardware.reset(16,true);{DreadSerialReplyScope reply;assert(Serial.printf("RPC %0200d\n",7)==205);}assert(mockHardware.accepted.size()==205);
 mockHardware.reset(512,true);std::vector<uint8_t> frame(213120);for(size_t i=0;i<frame.size();i++)frame[i]=uint8_t(i*37+11);assert(dreadSerialWriteAll(frame.data(),frame.size()));assert(mockHardware.accepted==frame);
 mockHardware.reset(8,false);fakeTicks=UINT32_MAX-10;assert(!dreadSerialWriteAll(text,sizeof(text),20));assert(uint32_t(fakeTicks-(UINT32_MAX-10))>=20);
 std::puts("PASS: full-host debug writes never wait; explicit replies are bounded; full framebuffer is preserved; timeout handles clock wrap.");
}
