// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
namespace dreadnet {
enum class Failure {None,Transient,RateLimited,Authentication,Trust,Permanent,Resource,Cancelled,Budget};
inline uint32_t remaining(uint32_t now,uint32_t start,uint32_t budget){uint32_t elapsed=now-start;return elapsed>=budget?0:budget-elapsed;}
inline uint32_t retryDelay(unsigned attempt,uint32_t serverSeconds=0){uint32_t base=attempt==1?3000:9000;uint32_t server=serverSeconds>86400?86400000:serverSeconds*1000;return base>server?base:server;}
inline bool shouldRetry(Failure failure,unsigned completed,unsigned maximum,uint32_t left,uint32_t delay){return completed<maximum&&(failure==Failure::Transient||failure==Failure::RateLimited)&&left>delay&&left-delay>=10000;}
// A numeric Retry-After is a minimum wait. Unknown/date forms are handled
// conservatively by the caller rather than interpreted as an immediate retry.
inline bool retryAfter(const char *text,uint32_t &seconds){if(!text||!*text)return false;uint32_t n=0;for(const char *p=text;*p;p++){if(*p<'0'||*p>'9')return false;if(n>8640)return false;n=n*10+unsigned(*p-'0');if(n>86400)return false;}seconds=n;return true;}
enum class BodyFailure {None,Cancelled,Deadline,Stalled,Capacity};
class BodyGuard {
 uint32_t began,lastProgress,totalLimit,idleLimit;size_t limit,count=0;BodyFailure error=BodyFailure::None;
public:
 BodyGuard(uint32_t now,size_t capacity,uint32_t totalMs,uint32_t idleMs):began(now),lastProgress(now),totalLimit(totalMs),idleLimit(idleMs),limit(capacity){}
 bool accept(uint32_t now,size_t bytes,bool cancelled){
  if(error!=BodyFailure::None)return false;
  if(cancelled)error=BodyFailure::Cancelled;
  else if(uint32_t(now-began)>=totalLimit)error=BodyFailure::Deadline;
  else if(uint32_t(now-lastProgress)>=idleLimit)error=BodyFailure::Stalled;
  else if(bytes>limit-count)error=BodyFailure::Capacity;
  if(error!=BodyFailure::None)return false;
  count+=bytes;if(bytes)lastProgress=now;return true;
 }
 BodyFailure failure()const{return error;}
 size_t size()const{return count;}
};
}
