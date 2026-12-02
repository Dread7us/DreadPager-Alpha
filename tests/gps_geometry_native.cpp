#include <cassert>
#include <cstdio>
#include "../src/GpsGeometry.h"
int main(){
 int x,y;
 assert(gpsProjectSatellite(0,0,x,y)&&x==57&&y==10);
 assert(gpsProjectSatellite(90,0,x,y)&&x==97&&y==50);
 assert(gpsProjectSatellite(180,0,x,y)&&x==57&&y==90);
 assert(gpsProjectSatellite(270,0,x,y)&&x==17&&y==50);
 for(int az=0;az<360;az++){
  assert(gpsProjectSatellite(az,90,x,y)&&x==57&&y==50);
  for(int el=0;el<=90;el++){assert(gpsProjectSatellite(az,el,x,y));assert(x>=17&&x<=97&&y>=10&&y<=90);assert((x-57)*(x-57)+(y-50)*(y-50)<=1660);}
 }
 assert(!gpsProjectSatellite(-1,10,x,y)&&!gpsProjectSatellite(360,10,x,y)&&!gpsProjectSatellite(10,-1,x,y)&&!gpsProjectSatellite(10,91,x,y));
 std::puts("PASS: north/east/south/west orientation, zenith,32760 sky coordinates and invalid-angle rejection.");
}
