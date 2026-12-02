#pragma once
#include <math.h>
// Uses the existing driver's GSV/GSA cache; never changes receiver configuration.
int gpsSatelliteMode=0; // 0=fix details, 1=sky, 2=signal bars, 3=legend
GNSSSatelliteInfo gpsSkySatellites[GNSS_MAX_SATELLITES];
int gpsSkyCount=0,gpsSkySelected=0;
uint32_t gpsSkyLast=0;
const char *gpsSystemCode(GNSSSatelliteSystem system){switch(system){case GNSS_SYSTEM_GPS:return "G";case GNSS_SYSTEM_GLONASS:return "R";case GNSS_SYSTEM_BEIDOU:return "C";case GNSS_SYSTEM_GALILEO:return "E";case GNSS_SYSTEM_QZSS:return "J";default:return "?";}}
String gpsSatelliteName(const GNSSSatelliteInfo &sat){return String(gpsSystemCode(sat.system))+(sat.prn<10?"0":"")+String(sat.prn);}
bool gpsSatelliteAngles(const GNSSSatelliteInfo &sat){return sat.azimuth>=0&&sat.azimuth<360&&sat.elevation>=0&&sat.elevation<=90&&((sat.azimuth!=0||sat.elevation!=0)||(instance.gps.location.isValid()&&instance.gps.location.age()<10000));}
bool gpsSatelliteUsed(const GNSSSatelliteInfo &sat){return sat.used&&instance.gps.location.isValid()&&instance.gps.location.age()<10000;}
void updateGpsSky(bool force=false){
 if(!force&&millis()-gpsSkyLast<500)return;gpsSkyLast=millis();
 uint16_t selectedPrn=gpsSkyCount?gpsSkySatellites[gpsSkySelected].prn:0;
 GNSSSatelliteSystem selectedSystem=gpsSkyCount?gpsSkySatellites[gpsSkySelected].system:GNSS_SYSTEM_UNKNOWN;
 GNSSSatelliteInfo copied[GNSS_MAX_SATELLITES];size_t count=instance.gps.copySatellites(copied,GNSS_MAX_SATELLITES);gpsSkyCount=0;
 for(size_t i=0;i<count;i++)if(millis()-copied[i].updated_ms<=5000&&copied[i].prn)gpsSkySatellites[gpsSkyCount++]=copied[i];

 gpsSkySelected=0;for(int i=0;i<gpsSkyCount;i++)if(gpsSkySatellites[i].prn==selectedPrn&&gpsSkySatellites[i].system==selectedSystem)gpsSkySelected=i;
}
void gpsSkyNavigate(int delta){updateGpsSky();if(gpsSkyCount)gpsSkySelected=(gpsSkySelected+delta%gpsSkyCount+gpsSkyCount)%gpsSkyCount;lastPaint=0;}
void printGpsSky(){updateGpsSky(true);Serial.printf("GPS_SKY mode=%d count=%d selected=%d chars=%lu fix=%d\n",gpsSatelliteMode,gpsSkyCount,gpsSkySelected,(unsigned long)instance.gps.charsProcessed(),instance.gps.location.isValid()&&instance.gps.location.age()<10000);for(int i=0;i<gpsSkyCount;i++){auto &sat=gpsSkySatellites[i];Serial.printf("GPS_SAT id=%s system=%s prn=%u az=%d el=%d cn0=%d has_cn0=%d used=%d angles=%d age=%lu\n",gpsSatelliteName(sat).c_str(),GPS::systemName(sat.system),sat.prn,sat.azimuth,sat.elevation,sat.cn0,sat.has_cn0,gpsSatelliteUsed(sat),gpsSatelliteAngles(sat),(unsigned long)(millis()-sat.updated_ms));}}
