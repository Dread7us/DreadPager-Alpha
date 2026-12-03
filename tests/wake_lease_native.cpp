#include <cassert>
#include <cstdint>
#include "../src/DreadWakeLease.h"
int main(){
 DreadWakeLease lease;
 assert(!lease.start(10,120,false));assert(lease.remaining(10)==0);
 assert(!lease.start(10,901,true));assert(lease.start(10,120,true));
 assert(lease.remaining(10)==120000);assert(lease.remaining(120009)==1);
 assert(lease.remaining(120010)==0);assert(lease.remaining(10)==0);
 assert(lease.start(UINT32_MAX-500,2,true));assert(lease.remaining(499)==1000);
 lease.refresh(1499,true);assert(lease.remaining(1499)==0);
 assert(lease.start(2000,900,true));lease.refresh(2001,false);assert(!lease.remaining(2001));
 assert(lease.start(3000,120,true));lease.stop();assert(!lease.remaining(3001));
 assert(lease.start(4000,120,true));assert(lease.start(5000,10,true));assert(lease.remaining(5000)==10000);
}
