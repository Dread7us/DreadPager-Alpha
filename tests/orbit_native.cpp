#include <cassert>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <sstream>
#include "../lib/DreadOrbit/src/DreadOrbit.h"
using namespace dreadspace;
int main(int argc,char **argv){
 const char *vanguard="OBJECT_NAME,EPOCH,MEAN_MOTION,ECCENTRICITY,INCLINATION,RA_OF_ASC_NODE,ARG_OF_PERICENTER,MEAN_ANOMALY,NORAD_CAT_ID,BSTAR,MEAN_MOTION_DOT,MEAN_MOTION_DDOT\nVANGUARD,2000-06-27T18:50:19.733568,10.82419157,.1859667,34.2682,348.7242,331.7664,19.3264,5,.000028098,.00000023,0\n";
 Orbit orbit;assert(orbit.loadCSV(vanguard));double r[3],v[3];assert(orbit.teme(orbit.epoch,r,v));double expected[]={7022.46529266,-1400.08296755,.03995155};for(int i=0;i<3;i++)assert(fabs(r[i]-expected[i])<.0001);
 assert(orbit.teme(orbit.epoch+360*60,r,v));double later[]={-7154.03120202,-3783.17682504,-3536.19412294};for(int i=0;i<3;i++)assert(fabs(r[i]-later[i])<.0001);
 assert(parseUTC("2024-02-29T00:00:00Z")>0&&parseUTC("2023-02-29T00:00:00Z")==0&&parseUTC("2026-12-02T24:00:00Z")==0);
 assert(parseUTC("2026-12-02T00:00:nan")==0&&parseUTC("2026-12-02T00:00:00Zjunk")==0);
 bool old=orbit.valid;assert(!orbit.loadCSV("bad\nrow\n")&&orbit.valid==old);Observer invalid;Position pos;assert(!orbit.position(orbit.epoch,invalid,pos));
 if(argc>1){std::ifstream file(argv[1]);std::stringstream data;data<<file.rdbuf();assert(orbit.loadCSV(data.str().c_str())&&orbit.catalogId==25544);Observer observer;observer.valid=true;observer.lat=51.4779;observer.lon=0;observer.altMeters=46;
  PassSearch search;search.begin(&orbit,observer,orbit.epoch,10);int steps=0;while(!search.step(2)){assert(++steps<3000);}assert(search.count>=1);
  for(int i=0;i<search.count;i++){auto &p=search.passes[i];assert(p.rise<p.peak&&p.peak<p.set&&p.maxEl>=10&&p.maxEl<=90);assert(orbit.position(p.rise,observer,pos)&&fabs(pos.el-10)<.01);assert(orbit.position(p.set,observer,pos)&&fabs(pos.el-10)<.01);std::printf("PASS rise=%.3f peak=%.3f set=%.3f max=%.5f\n",p.rise,p.peak,p.set,p.maxEl);}
  Pass first=search.passes[0];PassSearch underway;underway.begin(&orbit,observer,first.peak+20,10);steps=0;while(!underway.step(2)){assert(++steps<3000);}assert(underway.count>0&&fabs(underway.passes[0].rise-first.rise)<.02&&fabs(underway.passes[0].set-first.set)<.02);
  assert(orbit.position(orbit.epoch,observer,pos));std::printf("ISS_STATE epoch=%.6f az=%.9f el=%.9f lat=%.9f lon=%.9f range=%.9f\n",orbit.epoch,pos.az,pos.el,pos.lat,pos.lon,pos.rangeKm);
 }
 std::puts("PASS: Vallado reference vectors, epoch validation, observer guard and bounded pass search.");
}
