// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <NetworkClientSecure.h>
#include <atomic>
#include "NetworkRetry.h"
// Keep the SDK's CA verification/SNI. Only the read-side budget is extended:
// readBytes resets its idle clock after progress, so a slow trickle also needs
// an absolute deadline checked between reads.
class BudgetSecureClient:public NetworkClientSecure {
 std::atomic<bool> &cancelled;uint32_t jobStart,jobLimit,bodyStart=0,bodyLimit=0;bool bodyActive=false;
 bool expired()const{return cancelled.load()||!dreadnet::remaining(millis(),jobStart,jobLimit)||(bodyActive&&!dreadnet::remaining(millis(),bodyStart,bodyLimit));}
public:
 BudgetSecureClient(std::atomic<bool> &cancel,uint32_t start,uint32_t limit):cancelled(cancel),jobStart(start),jobLimit(limit){}
 bool readBudgetExpired()const{return expired();}
 void beginBody(uint32_t limit){bodyStart=millis();bodyLimit=limit;bodyActive=true;}
 int read(uint8_t *buffer,size_t size)override{return expired()?-1:NetworkClientSecure::read(buffer,size);}
 int read()override{uint8_t c;return read(&c,1)>0?c:-1;}
 int available()override{return expired()?0:NetworkClientSecure::available();}
 uint8_t connected()override{return expired()?0:NetworkClientSecure::connected();}
};
