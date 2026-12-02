// SPDX-License-Identifier: GPL-3.0-or-later
#include "DreadOrbit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory>
#include <new>
namespace dreadspace {
double parseUTC(const char *iso){int y,m,d,h,n,used=0;double s;if(sscanf(iso,"%d-%d-%dT%d:%d:%lf%n",&y,&m,&d,&h,&n,&s,&used)!=6||y<1957||y>2099||m<1||m>12||d<1||d>31||h<0||h>23||n<0||n>59||!isfinite(s)||s<0||s>=60)return 0;if(iso[used]=='Z')++used;if(iso[used])return 0;int days[]={31,28,31,30,31,30,31,31,30,31,30,31};if(y%4==0&&(y%100!=0||y%400==0))days[1]=29;if(d>days[m-1])return 0;double jd,jf;jday(y,m,d,h,n,s,&jd,&jf);return (jd-2440587.5+jf)*86400.0;}
bool validObserver(const Observer &o){return o.valid&&isfinite(o.lat)&&isfinite(o.lon)&&isfinite(o.altMeters)&&o.lat>=-90&&o.lat<=90&&o.lon>=-180&&o.lon<=180&&o.altMeters>=-500&&o.altMeters<=10000;}
static int csvRow(const char *&p,char fields[20][96]){int field=0,pos=0;bool quoted=false;memset(fields,0,20*96);if(!*p)return 0;while(*p){char c=*p++;if(c=='"'){if(quoted&&*p=='"'){++p;c='"';}else{quoted=!quoted;continue;}}else if(!quoted&&(c==','||c=='\n'||c=='\r')){if(c==','){if(++field>=20)return -1;pos=0;continue;}while(*p=='\r'||*p=='\n')++p;return field+1;}if(pos>=95)return -1;fields[field][pos++]=c;}return quoted?-1:field+1;}
static bool number(const char *s,double &v){char *end=nullptr;v=strtod(s,&end);return end!=s&&!*end&&isfinite(v);}
bool Orbit::loadCSV(const char *csv){
 struct Fields {char headers[20][96],values[20][96];};
 std::unique_ptr<Orbit> storage(new(std::nothrow) Orbit);std::unique_ptr<Fields> fields(new(std::nothrow) Fields);
 if(!storage||!fields){strcpy(error,"Orbit parser memory unavailable");return false;}
 Orbit &candidate=*storage;auto &headers=fields->headers;auto &values=fields->values;const char *p=csv;int n=csvRow(p,headers);if(n<10||csvRow(p,values)!=n){strcpy(error,"Invalid orbit CSV");return false;}
 auto field=[&](const char *key)->const char*{for(int i=0;i<n;i++)if(!strcmp(headers[i],key))return values[i];return "";};
 double id,mean,ecc,inc,node,arg,anomaly,bstar,ndot,nddot;
 if(!number(field("NORAD_CAT_ID"),id)||id<1||id>999999999||floor(id)!=id||!number(field("MEAN_MOTION"),mean)||mean<=0||mean>18||!number(field("ECCENTRICITY"),ecc)||ecc<0||ecc>=1||!number(field("INCLINATION"),inc)||inc<0||inc>180||!number(field("RA_OF_ASC_NODE"),node)||node<0||node>=360||!number(field("ARG_OF_PERICENTER"),arg)||arg<0||arg>=360||!number(field("MEAN_ANOMALY"),anomaly)||anomaly<0||anomaly>=360||!number(field("BSTAR"),bstar)||!number(field("MEAN_MOTION_DOT"),ndot)||!number(field("MEAN_MOTION_DDOT"),nddot)||(candidate.epoch=parseUTC(field("EPOCH")))==0){strcpy(error,"Invalid orbit elements");return false;}
 candidate.catalogId=uint32_t(id);snprintf(candidate.name,sizeof(candidate.name),"%s",field("OBJECT_NAME"));auto &b=candidate.base;b.whichconst=2;b.classification='U';snprintf(b.satid,sizeof(b.satid),"%05u",unsigned(candidate.catalogId%100000));double jd=candidate.epoch/86400.0+2440587.5;b.jdsatepoch=floor(jd);b.jdsatepochF=jd-floor(jd);b.inclo=inc*Rad;b.nodeo=node*Rad;b.argpo=arg*Rad;b.mo=anomaly*Rad;b.ecco=ecc;b.bstar=bstar;b.no_kozai=mean*2*Pi/1440.0;b.ndot=ndot*2*Pi/(1440.0*1440);b.nddot=nddot*2*Pi/(1440.0*1440*1440);
 if(!sgp4init('i',&b)||b.error){strcpy(error,"SGP4 initialization failed");return false;}candidate.valid=true;*this=candidate;return true;
}
bool Orbit::teme(double utc,double r[3],double v[3])const{if(!valid||!isfinite(utc))return false;ElsetRec copy=base;return sgp4(&copy,(utc-epoch)/60.0,r,v)&&copy.error==0&&isfinite(r[0])&&isfinite(r[1])&&isfinite(r[2]);}
bool Orbit::position(double utc,const Observer &o,Position &out)const{
 if(!validObserver(o))return false;double r[3],v[3];if(!teme(utc,r,v))return false;double theta=gstime(utc/86400.0+2440587.5),c=cos(theta),s=sin(theta),x=c*r[0]+s*r[1],y=-s*r[0]+c*r[1],z=r[2];
 constexpr double a=6378.137,e2=0.00669437999014;double lat=o.lat*Rad,lon=o.lon*Rad,sl=sin(lat),cl=cos(lat),n=a/sqrt(1-e2*sl*sl),h=o.altMeters/1000.0;double dx=x-(n+h)*cl*cos(lon),dy=y-(n+h)*cl*sin(lon),dz=z-(n*(1-e2)+h)*sl;double east=-sin(lon)*dx+cos(lon)*dy,north=-sl*cos(lon)*dx-sl*sin(lon)*dy+cl*dz,up=cl*cos(lon)*dx+cl*sin(lon)*dy+sl*dz;
 out.rangeKm=sqrt(dx*dx+dy*dy+dz*dz);out.az=atan2(east,north)/Rad;if(out.az<0)out.az+=360;out.el=atan2(up,sqrt(east*east+north*north))/Rad;out.lon=atan2(y,x)/Rad;double p=sqrt(x*x+y*y),phi=atan2(z,p*(1-e2));for(int i=0;i<6;i++){double sn=sin(phi);double nn=a/sqrt(1-e2*sn*sn);phi=atan2(z+e2*nn*sn,p);}out.lat=phi/Rad;out.altKm=p/cos(phi)-a/sqrt(1-e2*sin(phi)*sin(phi));return isfinite(out.el)&&out.rangeKm>0;
}
void PassSearch::begin(const Orbit *model,const Observer &o,double now,double minEl,int hours){orbit=model;observer=o;threshold=minEl;started=cursor=previousTime=backTime=now;end=now+hours*3600;count=0;inside=backward=false;current=Pass();Position p;running=model&&model->position(now,o,p);startEl=previousEl=running?p.el:-90;if(running&&p.el>=threshold){inside=backward=true;current.rise=now;current.riseAz=p.az;current.peak=now;current.maxEl=p.el;}}
double PassSearch::crossing(double low,double high,bool rising)const{Position p;for(int i=0;i<12;i++){double mid=(low+high)/2;if(!orbit->position(mid,observer,p))break;if((p.el>=threshold)==rising)high=mid;else low=mid;}return (low+high)/2;}
bool PassSearch::step(unsigned samples){
 if(!running)return true;Position p;
 while(samples--&&running){
  if(backward){backTime-=30;if(!orbit->position(backTime,observer,p)){running=false;break;}if(p.el>current.maxEl){current.maxEl=p.el;current.peak=backTime;}if(p.el<threshold||started-backTime>=3600){current.rise=p.el<threshold?crossing(backTime,backTime+30,true):backTime;Position rise;orbit->position(current.rise,observer,rise);current.riseAz=rise.az;backward=false;previousTime=cursor=started;previousEl=startEl;}continue;}
  cursor+=30;if(cursor>end||count>=8){running=false;break;}if(!orbit->position(cursor,observer,p)){running=false;break;}
  if(!inside&&previousEl<threshold&&p.el>=threshold){inside=true;current=Pass();current.rise=crossing(previousTime,cursor,true);Position rise;orbit->position(current.rise,observer,rise);current.riseAz=rise.az;current.maxEl=p.el;current.peak=cursor;}
  if(inside&&p.el>current.maxEl){current.maxEl=p.el;current.peak=cursor;}
  if(inside&&previousEl>=threshold&&p.el<threshold){current.set=crossing(previousTime,cursor,false);Position setting;orbit->position(current.set,observer,setting);current.setAz=setting.az;
   // Refine the sampled peak using a bounded ternary search over a minute.
   double lo=fmax(current.rise,current.peak-30),hi=fmin(current.set,current.peak+30);for(int i=0;i<12;i++){double t1=lo+(hi-lo)/3,t2=hi-(hi-lo)/3;Position a,b;orbit->position(t1,observer,a);orbit->position(t2,observer,b);if(a.el<b.el)lo=t1;else hi=t2;}current.peak=(lo+hi)/2;Position peak;orbit->position(current.peak,observer,peak);current.maxEl=peak.el;passes[count++]=current;inside=false;
  }previousTime=cursor;previousEl=p.el;
 }return !running;
}
}
