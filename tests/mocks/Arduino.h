#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <vector>
#include <cassert>
using std::min;
inline uint32_t fakeTicks=0;
struct MockHardwareSerial {
 size_t capacity=32,pending=0;bool drain=false;std::vector<uint8_t> accepted;
 int availableForWrite(){return int(capacity-pending);}
 size_t write(const uint8_t *p,size_t n){assert(n<=capacity-pending);accepted.insert(accepted.end(),p,p+n);pending+=n;return n;}
 int available(){return 0;}int read(){return -1;}int peek(){return -1;}
 explicit operator bool()const{return true;}
 void begin(unsigned long){}size_t setTxBufferSize(size_t n){capacity=n;return n;}void setTxTimeoutMs(uint32_t){}
 void reset(size_t n,bool host){capacity=n;pending=0;drain=host;accepted.clear();fakeTicks=0;}
};
inline MockHardwareSerial mockHardware;
inline uint32_t millis(){return fakeTicks;}
inline void delay(uint32_t n){fakeTicks+=n;if(mockHardware.drain)mockHardware.pending=0;}
class Print {int writeError=0;protected:void setWriteError(int error=1){writeError=error;}public:int getWriteError()const{return writeError;}void clearWriteError(){writeError=0;}virtual~Print()=default;virtual size_t write(uint8_t)=0;virtual size_t write(const uint8_t*,size_t)=0;
 size_t write(const char *s){return write((const uint8_t*)s,strlen(s));}
 size_t printf(const char *format,...){char b[2048];va_list args;va_start(args,format);int n=vsnprintf(b,sizeof(b),format,args);va_end(args);assert(n>=0&&n<int(sizeof(b)));return write((const uint8_t*)b,size_t(n));}
};
#define Serial mockHardware
