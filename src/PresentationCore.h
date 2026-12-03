// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
namespace presentation {
struct Preferences { int distance=1,altitude=1,speed=1,temperature=1,date=0,clock=0,zone=1,offset=-480; };
struct Civil {int year,month,day,hour,minute,second;};
inline bool leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
inline int monthDays(int y,int m){static const int n[]={31,28,31,30,31,30,31,31,30,31,30,31};return m>=1&&m<=12?n[m-1]+(m==2&&leap(y)):0;}
inline bool valid(Civil c){return c.year>=2020&&c.year<=2099&&c.month>=1&&c.month<=12&&c.day>=1&&c.day<=monthDays(c.year,c.month)&&c.hour>=0&&c.hour<24&&c.minute>=0&&c.minute<60&&c.second>=0&&c.second<60;}
inline int64_t epoch(Civil c){int64_t d=0;for(int y=1970;y<c.year;y++)d+=leap(y)?366:365;for(int m=1;m<c.month;m++)d+=monthDays(c.year,m);return (d+c.day-1)*86400+c.hour*3600+c.minute*60+c.second;}
inline Civil civil(int64_t t){int64_t d=t/86400;int s=int(t%86400);if(s<0){s+=86400;--d;}int y=1970;while(d>=(leap(y)?366:365)){d-=leap(y)?366:365;++y;}int m=1;while(d>=monthDays(y,m)){d-=monthDays(y,m);++m;}return {y,m,int(d)+1,s/3600,s/60%60,s%60};}
inline int baseOffset(const Preferences &p){static const int z[]={0,-480,-420,-360,-300};return p.zone==5?p.offset:z[p.zone>=0&&p.zone<5?p.zone:0];}
inline int sunday(int y,int m,int nth){int weekday=int((epoch({y,m,1,0,0,0})/86400+4)%7);return 1+(7-weekday)%7+(nth-1)*7;}
inline int offsetAt(int64_t utc,const Preferences &p){int base=baseOffset(p);if(p.zone<1||p.zone>4)return base;int y=civil(utc).year;int64_t start=epoch({y,3,sunday(y,3,2),2,0,0})-base*60;int64_t end=epoch({y,11,sunday(y,11,1),2,0,0})-(base+60)*60;return base+(utc>=start&&utc<end?60:0);}
inline void zoneName(char *out,size_t size,int64_t utc,const Preferences &p){if(p.zone==0){snprintf(out,size,"UTC");return;}if(p.zone>=1&&p.zone<=4){static const char *s[]={"","PST","MST","CST","EST"},*d[]={"","PDT","MDT","CDT","EDT"};snprintf(out,size,"%s",offsetAt(utc,p)==baseOffset(p)?s[p.zone]:d[p.zone]);return;}int n=p.offset;snprintf(out,size,"UTC%c%02d:%02d",n<0?'-':'+',(n<0?-n:n)/60,(n<0?-n:n)%60);}
inline void dateText(char *out,size_t size,Civil c,int order){if(order==0)snprintf(out,size,"%02d/%02d/%04d",c.month,c.day,c.year);else if(order==1)snprintf(out,size,"%02d/%02d/%04d",c.day,c.month,c.year);else snprintf(out,size,"%04d-%02d-%02d",c.year,c.month,c.day);}
inline void timeText(char *out,size_t size,Civil c,bool h24,bool seconds){if(h24){if(seconds)snprintf(out,size,"%02d:%02d:%02d",c.hour,c.minute,c.second);else snprintf(out,size,"%02d:%02d",c.hour,c.minute);}else{int h=c.hour%12;if(!h)h=12;if(seconds)snprintf(out,size,"%d:%02d:%02d %s",h,c.minute,c.second,c.hour<12?"AM":"PM");else snprintf(out,size,"%d:%02d %s",h,c.minute,c.hour<12?"AM":"PM");}}
// Parse only the displayed format. Reject rollover dates, trailing input and DST gaps.
// During the repeated fall-back hour, standard time is selected deterministically.
inline bool parseLocal(const char *text,const Preferences &p,int64_t &utc){int a=0,b=0,c=0,h=0,m=0,s=0,n=0;char sep=p.date==2?'-':'/';char fmt[40];snprintf(fmt,sizeof(fmt),"%%d%c%%d%c%%d %%d:%%d%%n",sep,sep);if(sscanf(text,fmt,&a,&b,&c,&h,&m,&n)!=5||!n)return false;const char *tail=text+n;if(*tail==':'){int used=0;if(sscanf(tail,":%d%n",&s,&used)!=1||!used)return false;tail+=used;}while(*tail==' ')++tail;if(p.clock==0){if(h<1||h>12||strlen(tail)!=2)return false;char x=char(toupper((unsigned char)tail[0])),y=char(toupper((unsigned char)tail[1]));if((x!='A'&&x!='P')||y!='M')return false;h=h%12+(x=='P'?12:0);}else if(*tail)return false;Civil v={p.date==2?a:c,p.date==0?a:b,p.date==0?b:p.date==1?a:c,h,m,s};if(!valid(v))return false;int64_t local=epoch(v);int base=baseOffset(p);for(int i=0;i<2;i++){int off=base+i*60;if(i&&!(p.zone>=1&&p.zone<=4))break;int64_t candidate=local-off*60;if(offsetAt(candidate,p)==off){utc=candidate;return true;}}return false;}
inline double distance(double metres,const Preferences &p){return metres/(p.distance?1609.344:1000.0);}
inline double altitude(double metres,const Preferences &p){return metres*(p.altitude?3.280839895013123:1.0);}
inline double altitudeMetres(double shown,const Preferences &p){return shown/(p.altitude?3.280839895013123:1.0);}
inline double speed(double mps,const Preferences &p){return mps*(p.speed==1?2.2369362920544:p.speed==2?1.9438444924406:3.6);}
inline double temperature(double c,const Preferences &p){return p.temperature?c*1.8+32:c;}
inline const char *distanceUnit(const Preferences &p){return p.distance?"mi":"km";}
inline const char *altitudeUnit(const Preferences &p){return p.altitude?"ft":"m";}
inline const char *speedUnit(const Preferences &p){return p.speed==1?"mph":p.speed==2?"kn":"km/h";}
inline const char *tempUnit(const Preferences &p){return p.temperature?"F":"C";}
inline void preset(Preferences &p,bool imperial){p.distance=p.altitude=p.temperature=imperial;p.speed=imperial?1:0;}
inline const char *presetName(const Preferences &p){return p.distance==1&&p.altitude==1&&p.speed==1&&p.temperature==1?"Imperial":p.distance==0&&p.altitude==0&&p.speed==0&&p.temperature==0?"Metric":"Custom";}
}
