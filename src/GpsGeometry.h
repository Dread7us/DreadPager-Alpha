#pragma once
#include <math.h>
inline bool gpsProjectSatellite(int azimuth,int elevation,int &x,int &y){
 if(azimuth<0||azimuth>=360||elevation<0||elevation>90)return false;
 float radius=40.0f*(90-elevation)/90.0f,angle=azimuth*0.01745329252f;
 x=57+lroundf(radius*sinf(angle));y=50-lroundf(radius*cosf(angle));return true;
}
