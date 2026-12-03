#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include "../src/AssetCatalog.h"
using namespace dreadassets;
int main(){
 Catalog c,loaded;CsvFields scratch;char key[81];assert(normalize(Kind::WiFiAP,"02-00-00-00-00-01",key,sizeof(key)));assert(!strcmp(key,"02:00:00:00:00:01"));assert(!normalize(Kind::WiFiAP,"01:00:00:00:00:01",key,sizeof(key)));assert(!normalize(Kind::BLEAddress,"not a MAC",key,sizeof(key)));
 assert(normalize(Kind::IBeacon,"00112233-4455-6677-8899-aabbccddeeff/001/2",key,sizeof(key)));assert(!strcmp(key,"00112233445566778899AABBCCDDEEFF/1/2"));assert(!normalize(Kind::IBeacon,"00112233445566778899AABBCCDDEEFF/1/65536",key,sizeof(key))); // gitleaks:allow synthetic iBeacon fixture
 assert(normalize(Kind::NFCUID,"04 AA 00 11 22 33 44",key,sizeof(key)));assert(!strcmp(key,"04AA0011223344"));assert(!normalize(Kind::External,"=unsafe",key,sizeof(key)));
 assert(addressHint(Kind::BLEAddress,"41:00:00:00:00:01",1)==Hint::RotatingAddress);assert(addressHint(Kind::BLEAddress,"C1:00:00:00:00:01",1)==Hint::LocalAddress);
 int a=c.create("Lab, \"sensor\"","Owned","Physical label checked");assert(a==0);assert(c.addIdentifier(a,Kind::WiFiAP,"02:00:00:00:00:01",Hint::LocalAddress));assert(c.addIdentifier(a,Kind::BLEAddress,"C0:00:00:00:00:01",Hint::LocalAddress));assert(c.find(Kind::WiFiAP,"020000000001")==a);assert(c.find(Kind::WiFiClient,"020000000001")==-1);
 int b=c.create("Second asset");assert(b==1);assert(!c.addIdentifier(b,Kind::WiFiAP,"02:00:00:00:00:01",Hint::Observed));assert(c.addIdentifier(b,Kind::External,"test/weather/protocol-1/sensor-7",Hint::ProtocolID));assert(c.create("=HYPERLINK(unsafe)")==-1);assert(!c.rename(a,"+formula","",""));assert(!c.rename(a,"Good","","line\nbreak"));
 c.assets[a].lastSeen=1796310000;c.assets[a].rssi=-65;c.assets[a].positionValid=true;c.assets[a].latitude=51.5;c.assets[a].longitude=-.1;c.assets[a].positionTime=1796310000;c.assets[a].hdop=1.2;
 std::vector<char> bytes(MaxFileBytes);size_t n=writeCSV(c,bytes.data(),bytes.size());assert(n);assert(parseCSV(bytes.data(),n,loaded,scratch));assert(loaded.count==2&&loaded.nextID==3&&loaded.assets[0].identifierCount==2);assert(!strcmp(loaded.assets[0].name,c.assets[0].name));assert(loaded.assets[0].positionValid&&loaded.assets[0].longitude==-.1);
 for(size_t length=0;length<n;length++)assert(!parseCSV(bytes.data(),length,loaded,scratch));
 std::string corrupt(bytes.data(),n);corrupt[corrupt.find("Lab")]='X';assert(!parseCSV(corrupt.data(),corrupt.size(),loaded,scratch));
 assert(c.remove(1)&&c.nextID==3);n=writeCSV(c,bytes.data(),bytes.size());assert(parseCSV(bytes.data(),n,loaded,scratch)&&loaded.nextID==3);assert(loaded.create("Third asset")==1&&loaded.assets[1].id==3);
 Catalog empty;empty.nextID=99;n=writeCSV(empty,bytes.data(),bytes.size());assert(parseCSV(bytes.data(),n,loaded,scratch)&&loaded.count==0&&loaded.nextID==99);
 std::string row="1,1,Sensor,,,0,02:00:00:00:00:01,0,Pager,0,-60,,,0,";assert(splitRow(row.data(),row.size(),scratch));Catalog imported;assert(mergeRow(imported,scratch));assert(!mergeRow(imported,scratch));std::string unsealed=std::string(CSVHeader)+row+"\n";assert(!parseCSV(unsealed.data(),unsealed.size(),loaded,scratch));assert(parseCSV(unsealed.data(),unsealed.size(),loaded,scratch,false));
 row="1,1,\"broken quote,,,0,02:00:00:00:00:01,0,Pager,0,-60,,,0,";assert(!splitRow(row.data(),row.size(),scratch));
 SignalTrend trend;assert(!trend.fresh(0)&&trend.bars(0)==0);trend.observe(-90,100);trend.observe(-80,200);trend.observe(-70,300);assert(!strcmp(trend.direction(300),"Stronger"));assert(!trend.fresh(15400)&&trend.bars(15400)==0);unsigned count=trend.samples;trend.observe(0,15500);assert(trend.samples==count);
 SignalTrend wrapped;wrapped.observe(-60,UINT32_MAX-50);assert(wrapped.fresh(49));assert(!wrapped.fresh(16000));
 Catalog full;for(unsigned i=0;i<MaxAssets;i++){int index=full.create("\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"","Owned","Notes, with quotes: \"safe\"");assert(index>=0);for(unsigned j=0;j<MaxIdentifiers;j++){char id[81];snprintf(id,sizeof(id),"test:weather:channel:long-identifier-%u-%u",i,j);assert(full.addIdentifier(index,Kind::External,id,Hint::ProtocolID));}}n=writeCSV(full,bytes.data(),bytes.size());assert(n&&parseCSV(bytes.data(),n,loaded,scratch)&&loaded.count==MaxAssets);assert(full.create("Overflow")==-1);size_t jsonLength=writeJSON(full,bytes.data(),bytes.size());assert(jsonLength);std::string encoded(bytes.data(),jsonLength);assert(encoded.find("dreadpager.assets.v1")!=std::string::npos&&encoded.find("\\\"")!=std::string::npos);
}
