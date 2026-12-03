// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "PresentationCore.h"
#include <sys/time.h>
presentation::Preferences displayPrefs;
bool displaySettingsOpen=false,displayTimeEntry=false,displayOffsetEdit=false;
int displayRow=0,displayAction=0;
String displayEntry,displayMessage;
void openDisplaySettings(int row=0);void closeDisplaySettings();bool displayConsole(const String &line);void presentationChanged();
uint32_t displayClockSampled=0;int64_t displayClockCached=0;
int64_t displayEpoch(){auto &sampled=displayClockSampled;auto &cached=displayClockCached;uint32_t ms=millis();if(sampled&&ms-sampled<1000)return cached+(cached?(ms-sampled)/1000:0);sampled=ms;cached=0;if(!(hardware&HW_RTC_ONLINE))return 0;struct tm t={};instance.rtc.getDateTime(&t);presentation::Civil c={t.tm_year+1900,t.tm_mon+1,t.tm_mday,t.tm_hour,t.tm_min,t.tm_sec};if(presentation::valid(c))cached=presentation::epoch(c);return cached;}
String displayZone(int64_t utc){char b[24];presentation::zoneName(b,sizeof(b),utc,displayPrefs);return b;}
String displayDate(int64_t utc){if(!utc)return "Clock not set";char b[24];presentation::dateText(b,sizeof(b),presentation::civil(utc+presentation::offsetAt(utc,displayPrefs)*60),displayPrefs.date);return b;}
String displayTime(int64_t utc,bool seconds=false){if(!utc)return "Set clock";char b[24];presentation::timeText(b,sizeof(b),presentation::civil(utc+presentation::offsetAt(utc,displayPrefs)*60),displayPrefs.clock==1,seconds);return b;}
String displayStamp(int64_t utc,bool date=true,bool seconds=false){if(!utc)return "Time unavailable";return (date?displayDate(utc)+" ":String(""))+displayTime(utc,seconds)+" "+displayZone(utc);}
String displayAltitude(double metres,int digits=1){return String(presentation::altitude(metres,displayPrefs),digits)+" "+presentation::altitudeUnit(displayPrefs);}
String displayDistance(double metres,int digits=0){return String(presentation::distance(metres,displayPrefs),digits)+" "+presentation::distanceUnit(displayPrefs);}
String displaySpeed(double mps){return String(presentation::speed(mps,displayPrefs),1)+" "+presentation::speedUnit(displayPrefs);}
String displayTemperature(double c){return String(presentation::temperature(c,displayPrefs),1)+" "+presentation::tempUnit(displayPrefs);}
void loadDisplayPreferences(){auto &p=displayPrefs;p.distance=constrain(settings.getInt("ui_dist",1),0,1);p.altitude=constrain(settings.getInt("ui_alt",1),0,1);p.speed=constrain(settings.getInt("ui_speed",1),0,2);p.temperature=constrain(settings.getInt("ui_temp",1),0,1);p.date=constrain(settings.getInt("ui_date",0),0,2);p.clock=constrain(settings.getInt("ui_clock",0),0,1);p.zone=constrain(settings.getInt("ui_zone",1),0,5);p.offset=constrain(settings.getInt("ui_offset",-480),-720,840);}
void saveDisplayPreferences(){auto &p=displayPrefs;settings.putInt("ui_dist",p.distance);settings.putInt("ui_alt",p.altitude);settings.putInt("ui_speed",p.speed);settings.putInt("ui_temp",p.temperature);settings.putInt("ui_date",p.date);settings.putInt("ui_clock",p.clock);settings.putInt("ui_zone",p.zone);settings.putInt("ui_offset",p.offset);presentationChanged();uiForcePaint=true;lastPaint=0;}
bool setDisplayClock(int64_t utc){if(!(hardware&HW_RTC_ONLINE)||utc<1577836800LL||utc>4102444799LL)return false;auto c=presentation::civil(utc);instance.rtc.setDateTime(c.year,c.month,c.day,c.hour,c.minute,c.second);timeval tv={time_t(utc),0};settimeofday(&tv,nullptr);displayClockSampled=0;displayClockCached=0;uiForcePaint=true;lastPaint=0;return true;}
const char *displayDatePattern(){return displayPrefs.date==0?"MM/DD/YYYY":displayPrefs.date==1?"DD/MM/YYYY":"YYYY-MM-DD";}
const char *displayZoneChoice(){static const char *n[]={"UTC","Pacific / auto DST","Mountain / auto DST","Central / auto DST","Eastern / auto DST","Fixed UTC offset"};return n[displayPrefs.zone];}
