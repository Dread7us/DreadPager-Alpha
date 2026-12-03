// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <Stream.h>
#include <atomic>
#include "NetworkRetry.h"
class BoundedDownloadBuffer:public Stream {
 std::atomic<bool> &cancelled;dreadnet::BodyGuard guard;
public:
 uint8_t *data;size_t size=0;
 BoundedDownloadBuffer(size_t capacity,std::atomic<bool> &cancel,uint32_t totalMs,uint32_t idleMs):cancelled(cancel),guard(millis(),capacity,totalMs,idleMs){data=(uint8_t*)ps_malloc(capacity+1);if(!data)setWriteError();}
 ~BoundedDownloadBuffer(){free(data);}
 BoundedDownloadBuffer(const BoundedDownloadBuffer&)=delete;
 BoundedDownloadBuffer&operator=(const BoundedDownloadBuffer&)=delete;
 size_t write(uint8_t c)override{return write(&c,1);}
 size_t write(const uint8_t *p,size_t n)override{
  // HTTPClient can call write with zero bytes after a socket timeout. Mark
  // an error even then, so stalled reads cannot bypass cancellation/deadlines.
  if(!data||!guard.accept(millis(),n,cancelled.load())){setWriteError();return 0;}
  if(n)memcpy(data+size,p,n);else delay(1); // Let idle/watchdog tasks run while waiting for data.
  size+=n;data[size]=0;return n;
 }
 uint8_t *release(){uint8_t *p=data;data=nullptr;return p;}
 dreadnet::BodyFailure failure()const{return guard.failure();}
 int available()override{return 0;}int read()override{return -1;}int peek()override{return -1;}void flush()override{}
};
