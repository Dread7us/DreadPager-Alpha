#include <cassert>
#include <initializer_list>
#include <cstdlib>
#include "Arduino.h"
inline bool failAllocation=false;
inline void *ps_malloc(size_t n){return failAllocation?nullptr:malloc(n);}
#include "../src/DownloadBuffer.h"
#include "../src/BudgetSecureClient.h"
#include <cstdint>
#include "../src/NetworkRetry.h"
int main(){using namespace dreadnet;
 assert(shouldRetry(Failure::Transient,1,3,180000,3000));assert(shouldRetry(Failure::Transient,2,3,30000,9000));assert(!shouldRetry(Failure::Transient,3,3,180000,9000));assert(!shouldRetry(Failure::Transient,1,3,12999,3000));
 for(auto f:{Failure::None,Failure::Authentication,Failure::Trust,Failure::Permanent,Failure::Resource,Failure::Cancelled,Failure::Budget})assert(!shouldRetry(f,1,3,180000,3000));
 assert(retryDelay(1)==3000&&retryDelay(2)==9000&&retryDelay(1,30)==30000);uint32_t seconds=0;assert(retryAfter("120",seconds)&&seconds==120);assert(!retryAfter("Wed, 03 Dec 2026",seconds));assert(!retryAfter("-1",seconds));assert(!retryAfter("999999999999999",seconds));assert(!retryAfter("",seconds));assert(retryAfter("0",seconds)&&seconds==0);
 assert(remaining(499,UINT32_MAX-500,2000)==1000);assert(remaining(1499,UINT32_MAX-500,2000)==0);
 BodyGuard stalled(100,1024,60000,20000);assert(stalled.accept(101,100,false));assert(stalled.accept(20000,0,false));assert(!stalled.accept(20101,0,false));assert(stalled.failure()==BodyFailure::Stalled);assert(!stalled.accept(20102,1,false));
 BodyGuard slow(0,1000,60000,20000);assert(slow.accept(19000,10,false));assert(slow.accept(38000,10,false));assert(slow.accept(57000,10,false));assert(!slow.accept(60000,0,false));assert(slow.failure()==BodyFailure::Deadline);
 BodyGuard cancel(0,100,60000,20000);assert(!cancel.accept(1,0,true));assert(cancel.failure()==BodyFailure::Cancelled);
 BodyGuard capacity(0,10,60000,20000);assert(capacity.accept(1,10,false));assert(!capacity.accept(2,1,false));assert(capacity.size()==10&&capacity.failure()==BodyFailure::Capacity);
 BodyGuard wrap(UINT32_MAX-500,10,2000,1500);assert(wrap.accept(499,1,false));assert(!wrap.accept(1499,0,false));assert(wrap.failure()==BodyFailure::Deadline);
 std::atomic<bool> stopped{false};fakeTicks=0;BoundedDownloadBuffer sink(10,stopped,60000,20000);uint8_t bytes[]={1,2,3};assert(sink.write(bytes,3)==3);fakeTicks=20000;assert(sink.write(bytes,0)==0);assert(sink.getWriteError()!=0&&sink.size==3);assert(sink.write(bytes,1)==0);
 fakeTicks=0;BoundedDownloadBuffer aborted(10,stopped,60000,20000);stopped=true;assert(aborted.write(bytes,0)==0&&aborted.getWriteError());stopped=false;
 fakeTicks=0;BoundedDownloadBuffer complete(10,stopped,60000,20000);assert(complete.write(bytes,3)==3);auto owned=complete.release();assert(owned&&complete.data==nullptr&&owned[0]==1&&owned[2]==3);free(owned);
 failAllocation=true;BoundedDownloadBuffer unavailable(10,stopped,60000,20000);assert(!unavailable.data&&unavailable.getWriteError());assert(unavailable.write(bytes,0)==0);failAllocation=false;
 fakeTicks=0;BudgetSecureClient trickle(stopped,0,180000);trickle.beginBody(5000);for(int i=0;i<5000;i++)assert(trickle.read(bytes,1)==1);assert(trickle.read(bytes,1)==-1&&trickle.available()==0&&trickle.connected()==0&&trickle.readBudgetExpired());
 fakeTicks=0;BudgetSecureClient jobClock(stopped,0,10000);assert(jobClock.available()==1);fakeTicks=10000;assert(jobClock.read()==-1&&jobClock.connected()==0);
 fakeTicks=0;BudgetSecureClient cancelledRead(stopped,0,180000);stopped=true;assert(cancelledRead.read()==-1&&cancelledRead.available()==0);stopped=false;
 fakeTicks=0;BoundedDownloadBuffer waiting(10,stopped,60000,20000);assert(waiting.write(bytes,0)==0&&!waiting.getWriteError()&&fakeTicks==1);
}
