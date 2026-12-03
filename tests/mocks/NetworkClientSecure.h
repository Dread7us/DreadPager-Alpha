#pragma once
#include "Arduino.h"
class NetworkClientSecure {public:virtual~NetworkClientSecure()=default;virtual int read(uint8_t *p,size_t n){if(!n)return 0;*p=42;++fakeTicks;return 1;}virtual int read(){return 42;}virtual int available(){return 1;}virtual uint8_t connected(){return 1;}};
