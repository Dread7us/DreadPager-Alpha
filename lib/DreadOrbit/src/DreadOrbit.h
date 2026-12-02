#pragma once
#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include "SGP4.h"
#undef pi
#undef twopi
#undef deg2rad
#undef wgs72
#undef wgs72old
#undef wgs84
namespace dreadspace {
constexpr double Pi=3.14159265358979323846,Rad=Pi/180.0;
struct Observer {double lat=0,lon=0,altMeters=0;bool valid=false;};
struct Position {double az=0,el=0,rangeKm=0,lat=0,lon=0,altKm=0;};
struct Pass {double rise=0,peak=0,set=0,maxEl=-90,riseAz=0,setAz=0;};
class Orbit {
 public:
 bool loadCSV(const char *csv);bool position(double unixUtc,const Observer &observer,Position &out)const;
 bool teme(double unixUtc,double r[3],double v[3])const;
 bool valid=false;uint32_t catalogId=0;double epoch=0;char name[48]={},error[64]={};
 private:ElsetRec base={};
};
class PassSearch {
 public:
 void begin(const Orbit *orbit,const Observer &observer,double now,double minEl,int hours=36);
 bool step(unsigned samples=2);
 bool running=false;Pass passes[8]={};int count=0;double cursor=0,end=0,started=0;
 private:const Orbit *orbit=nullptr;Observer observer;double threshold=10,previousTime=0,previousEl=-90,startEl=-90,backTime=0;bool inside=false,backward=false;Pass current;
 double crossing(double low,double high,bool rising)const;
};
double parseUTC(const char *iso);
bool validObserver(const Observer &o);
}
