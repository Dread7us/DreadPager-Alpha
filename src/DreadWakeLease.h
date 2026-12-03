// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
class DreadWakeLease {
 uint32_t started=0,duration=0;
public:
 bool start(uint32_t now,unsigned seconds,bool usb){
  if(seconds>900||!usb)return false;
  started=now;duration=seconds*1000U;return true;
 }
 void stop(){duration=0;}
 void refresh(uint32_t now,bool usb){if(!usb||uint32_t(now-started)>=duration)stop();}
 uint32_t remaining(uint32_t now){uint32_t elapsed=now-started;if(duration&&elapsed>=duration)stop();return duration?duration-elapsed:0;}
};
