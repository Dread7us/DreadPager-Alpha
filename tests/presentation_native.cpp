#include <cassert>
#include <cmath>
#include <cstring>
#include "../src/PresentationCore.h"
using namespace presentation;
int main(){
 Preferences p;assert(!strcmp(presetName(p),"Imperial"));assert(fabs(altitude(1,p)-3.280839895)<1e-8);assert(fabs(distance(1609.344,p)-1)<1e-10);assert(fabs(speed(1,p)-2.236936292)<1e-8);assert(temperature(0,p)==32);assert(fabs(altitudeMetres(altitude(123.4,p),p)-123.4)<1e-8);
 for(int y=2020;y<=2099;y++)for(int m=1;m<=12;m++)for(int d=1;d<=monthDays(y,m);d++){Civil c={y,m,d,23,59,59};auto r=civil(epoch(c));assert(r.year==y&&r.month==m&&r.day==d&&r.hour==23&&r.minute==59&&r.second==59);}
 int64_t t=0;assert(parseLocal("12/03/2026 7:30 PM",p,t));assert(t==epoch({2026,12,4,3,30,0}));char b[32];dateText(b,sizeof(b),civil(t-480*60),p.date);assert(!strcmp(b,"12/03/2026"));
 assert(!parseLocal("02/29/2026 1:00 PM",p,t));assert(parseLocal("02/29/2028 1:00 PM",p,t));assert(!parseLocal("03/08/2026 2:30 AM",p,t));assert(parseLocal("11/01/2026 1:30 AM",p,t));assert(t==epoch({2026,11,1,9,30,0}));
 assert(offsetAt(epoch({2026,3,8,9,59,59}),p)==-480);assert(offsetAt(epoch({2026,3,8,10,0,0}),p)==-420);assert(offsetAt(epoch({2026,11,1,8,59,59}),p)==-420);assert(offsetAt(epoch({2026,11,1,9,0,0}),p)==-480);
 assert(!parseLocal("12/03/2026 0:30 AM",p,t));assert(!parseLocal("12/03/2026 1:60 PM",p,t));assert(!parseLocal("12/03/2026 1:00 PM junk",p,t));assert(!parseLocal("12/03/2026 1:00",p,t));
 p.date=1;p.clock=1;p.zone=5;p.offset=345;assert(parseLocal("03/12/2026 00:15:30",p,t));assert(t==epoch({2026,12,2,18,30,30}));assert(!parseLocal("03/12/2026 24:15",p,t));zoneName(b,sizeof(b),t,p);assert(!strcmp(b,"UTC+05:45"));
 p.date=2;p.zone=0;assert(parseLocal("2026-12-03 13:15",p,t));assert(t==epoch({2026,12,3,13,15,0}));
 preset(p,false);assert(!strcmp(presetName(p),"Metric"));assert(altitude(12,p)==12);assert(distance(1000,p)==1);assert(speed(10,p)==36);assert(temperature(0,p)==0);p.speed=2;assert(!strcmp(presetName(p),"Custom"));
}
