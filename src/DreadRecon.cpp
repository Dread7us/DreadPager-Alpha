// DreadPager adapter around selected MIT-licensed ESP32 Marauder primitives.
// Packet categories/record layout adapted from WiFiScan.cpp and Buffer.cpp.
// See lib/MarauderCore/PROVENANCE.txt and LICENSE for upstream provenance.
#include "DreadRecon.h"
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <IBeacon.h>
#include "DreadSerial.h"

DreadRecon recon;
namespace {
constexpr uint16_t SNAP=1600;
struct RxRecord { uint64_t us; uint32_t generation; uint16_t length,original; int8_t rssi; bool save; dread::FrameInfo info; uint8_t frame[SNAP]; };
QueueHandle_t rxQueue=nullptr;
StaticQueue_t rxQueueControl;
uint8_t *rxQueueStorage=nullptr;
int queueDepth=0;
portMUX_TYPE rxMux=portMUX_INITIALIZER_UNLOCKED;
DreadRecon::Stats counters;
bool active=false,saving=false;
uint32_t generation=0;
RxRecord callbackRecord,mainRecord;
void le32(uint32_t value,uint8_t *out) { for(int i=0;i<4;i++) out[i]=value>>(i*8); }
uint32_t read32(const uint8_t *in) { return uint32_t(in[0])|(uint32_t(in[1])<<8)|(uint32_t(in[2])<<16)|(uint32_t(in[3])<<24); }
}
bool DreadRecon::begin(Preferences &prefs) {
    preferences=&prefs;
    targetSSID=prefs.getString("target_ssid",""); targetBSSID=prefs.getString("target_bssid","");
    targetChannel=prefs.getInt("target_chan",0);
    if(!marauder::parseMacAddress(targetBSSID.c_str(),targetMAC)||targetChannel<1||targetChannel>11) {
        targetSSID=""; targetBSSID=""; targetChannel=0;
    }
    return true;
}
String DreadRecon::securityName(int value) const {
    switch(value) {
    case WIFI_AUTH_OPEN:return "OPEN"; case WIFI_AUTH_WEP:return "WEP";
    case WIFI_AUTH_WPA_PSK:return "WPA"; case WIFI_AUTH_WPA2_PSK:return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:return "WPA/WPA2"; case WIFI_AUTH_WPA2_ENTERPRISE:return "ENTERPRISE";
    case WIFI_AUTH_WPA3_PSK:return "WPA3"; case WIFI_AUTH_WPA2_WPA3_PSK:return "WPA2/WPA3";
    default:return "OTHER";
    }
}
bool DreadRecon::scan() {
    if(scanActive) return false;
    stop(); WiFi.mode(WIFI_STA);esp_wifi_set_country_code("US",true); WiFi.disconnect(false,false); WiFi.scanDelete();
    int result=WiFi.scanNetworks(true,true,true,250);
    scanActive=result==WIFI_SCAN_RUNNING;
    message=scanActive?"Passive AP survey running":"Wi-Fi scan could not start";
    return scanActive;
}
bool DreadRecon::pollScan() {
    if(!scanActive) return false;
    int count=WiFi.scanComplete();
    if(count==WIFI_SCAN_RUNNING) return false;
    scanActive=false; apCount=0;
    if(count>=0) {
        for(int i=0;i<count&&apCount<MAX_APS;i++) {
            auto &ap=aps[apCount++];
            ap.ssid=WiFi.SSID(i); ap.bssid=WiFi.BSSIDstr(i); ap.channel=WiFi.channel(i);
            ap.rssi=WiFi.RSSI(i); ap.security=WiFi.encryptionType(i);
            // Refresh the saved target channel after an AP changes channel.
            if(targetBSSID.equalsIgnoreCase(ap.bssid)&&targetChannel!=ap.channel) {
                targetChannel=ap.channel; preferences->putInt("target_chan",targetChannel);
            }
        }
        message=String(count)+" APs found / "+String(apCount)+" retained";
    } else message="Wi-Fi survey failed";
    WiFi.scanDelete(); WiFi.mode(WIFI_OFF); if(Serial)dumpAPs(); return true;
}
bool DreadRecon::selectTarget(int index) {
    if(index<0||index>=apCount) return false;
    const AP &ap=aps[index];
    uint8_t parsed[6];
    if(ap.channel<1||ap.channel>11||!marauder::parseMacAddress(ap.bssid.c_str(),parsed)) {
        message="Target must use a valid US 2.4 GHz channel"; return false;
    }
    stop();
    portENTER_CRITICAL(&rxMux);memcpy(targetMAC,parsed,6);portEXIT_CRITICAL(&rxMux);
    targetSSID=ap.ssid; targetBSSID=ap.bssid; targetChannel=ap.channel;
    preferences->putString("target_ssid",targetSSID); preferences->putString("target_bssid",targetBSSID);
    preferences->putInt("target_chan",targetChannel);
    message="Target saved: "+targetSSID;
    Serial.printf("TARGET bssid=%s channel=%d ssid=%s\n",targetBSSID.c_str(),targetChannel,targetSSID.c_str());
    return true;
}
bool DreadRecon::start(bool savePcap,bool sdReady) {
    if(scanActive) { message="Wait for the AP survey to finish"; return false; }
    uint8_t parsed[6];
    if(!targetBSSID.length()||targetChannel<1||targetChannel>11||!marauder::parseMacAddress(targetBSSID.c_str(),parsed)) {
        message="Select your owned AP first"; return false;
    }
    if(savePcap&&!sdReady) { message="Insert microSD before recording"; return false; }
    stop();
    portENTER_CRITICAL(&rxMux);memcpy(targetMAC,parsed,6);portEXIT_CRITICAL(&rxMux);
    if(!rxQueue) {
        // Absorb short RF bursts and SD/display stalls using the Pager's PSRAM.
        rxQueueStorage=(uint8_t*)heap_caps_malloc(64*sizeof(RxRecord),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(rxQueueStorage) rxQueue=xQueueCreateStatic(64,sizeof(RxRecord),rxQueueStorage,&rxQueueControl);
        if(rxQueue) queueDepth=64;
        else {
            if(rxQueueStorage) {heap_caps_free(rxQueueStorage);rxQueueStorage=nullptr;}
            rxQueue=xQueueCreate(12,sizeof(RxRecord));queueDepth=rxQueue?12:0;
        }
    }
    if(!rxQueue) { message="Packet queue allocation failed"; return false; }
    xQueueReset(rxQueue); stationCount=0;
    memset(stations,0,sizeof(stations));
    if(savePcap) {
        if(!SD.exists("/DreadPagerAlpha")&&!SD.mkdir("/DreadPagerAlpha")) { message="SD directory error";return false; }
        if(!SD.exists("/DreadPagerAlpha/captures")&&!SD.mkdir("/DreadPagerAlpha/captures")) { message="SD capture directory error";return false; }
        unsigned int index=0;
        do { capturePath="/DreadPagerAlpha/captures/capture-"+String(index++)+".pcap"; } while((SD.exists(capturePath)||SD.exists(capturePath+".txt"))&&index<100000);
        if(SD.exists(capturePath)||SD.exists(capturePath+".txt")) { message="Capture filename limit reached";return false; }
        capture=SD.open(capturePath,FILE_WRITE);
        if(!capture) { message="Could not open PCAP";return false; }
        uint8_t header[marauder::kPcapGlobalHeaderSize]; marauder::makePcapGlobalHeader(SNAP,header);
        if(capture.write(header,sizeof(header))!=sizeof(header)) { capture.close();message="PCAP header write failed";return false; }
        memcpy(captureMAC,targetMAC,6);
        File metadata=SD.open(capturePath+".txt",FILE_WRITE);
        if(metadata) {
            metadata.printf("DreadPager / ESP32 Marauder core\nSSID: %s\nBSSID: %s\nChannel: %d\nLinktype: 105 (802.11)\nSnaplen: %u\nTime source: boot-relative microseconds\nSelected-BSSID frames only; no RF transmissions\n",targetSSID.c_str(),targetBSSID.c_str(),targetChannel,SNAP);
            metadata.close();
        }
    }
    WiFi.mode(WIFI_STA); WiFi.disconnect(false,false); WiFi.setSleep(false);
    esp_wifi_set_country_code("US",true);
    wifi_promiscuous_filter_t filter={}; filter.filter_mask=WIFI_PROMIS_FILTER_MASK_MGMT|WIFI_PROMIS_FILTER_MASK_DATA;
    esp_err_t error=esp_wifi_set_promiscuous_filter(&filter);
    if(error==ESP_OK) error=esp_wifi_set_promiscuous_rx_cb(rxCallback);
    if(error==ESP_OK) error=esp_wifi_set_channel(targetChannel,WIFI_SECOND_CHAN_NONE);
    portENTER_CRITICAL(&rxMux); counters=Stats{}; ++generation; saving=savePcap; active=true; portEXIT_CRITICAL(&rxMux);
    if(error==ESP_OK) error=esp_wifi_set_promiscuous(true);
    if(error!=ESP_OK) {
        portENTER_CRITICAL(&rxMux); active=false;saving=false;portEXIT_CRITICAL(&rxMux);
        if(capture) capture.close(); WiFi.mode(WIFI_OFF);
        message="RX start failed: "+String(error);return false;
    }
    running=true; recording=savePcap; started=lastFlush=millis();
    message=savePcap?"Recording selected AP only":"Monitoring selected AP only";
    Serial.printf("RECON_START bssid=%s channel=%d record=%d queue_depth=%d path=%s\n",targetBSSID.c_str(),targetChannel,recording,queueDepth,capturePath.c_str());
    return true;
}
void DreadRecon::rxCallback(void *buffer,wifi_promiscuous_pkt_type_t kind) {
    if(!buffer||(kind!=WIFI_PKT_MGMT&&kind!=WIFI_PKT_DATA)) return;
    auto packet=static_cast<wifi_promiscuous_pkt_t*>(buffer);
    if(packet->rx_ctrl.rx_state!=0||packet->rx_ctrl.sig_len<28) return;
    uint8_t scope[6]; bool enabled,save; uint32_t epoch;int channel;
    portENTER_CRITICAL(&rxMux);
    enabled=active;save=saving;epoch=generation;channel=recon.targetChannel;memcpy(scope,recon.targetMAC,6);
    portEXIT_CRITICAL(&rxMux);
    if(!enabled||packet->rx_ctrl.channel!=channel) return;
    size_t length=packet->rx_ctrl.sig_len-4;
    dread::FrameInfo info;
    if(!dread::inspectScopedFrame(packet->payload,length,scope,info)) return;
    portENTER_CRITICAL(&rxMux);
    if(!active||generation!=epoch) { portEXIT_CRITICAL(&rxMux);return; }
    ++counters.packets; counters.rssi=packet->rx_ctrl.rssi;
    if(info.type==0&&info.subtype==8) ++counters.beacons;
    if(info.type==0&&(info.subtype==4||info.subtype==5)) ++counters.probes;
    if(info.type==0&&(info.subtype==10||info.subtype==12)) ++counters.deauth;
    if(info.type==2) ++counters.data;
    if(info.eapol) ++counters.eapol;
    portEXIT_CRITICAL(&rxMux);
    callbackRecord.us=esp_timer_get_time(); callbackRecord.generation=epoch;
    callbackRecord.original=length; callbackRecord.length=min(length,size_t(SNAP));
    callbackRecord.rssi=packet->rx_ctrl.rssi; callbackRecord.save=save; callbackRecord.info=info;
    if(save) memcpy(callbackRecord.frame,packet->payload,callbackRecord.length);
    if(xQueueSend(rxQueue,&callbackRecord,0)!=pdTRUE) {
        portENTER_CRITICAL(&rxMux); ++counters.dropped; portEXIT_CRITICAL(&rxMux);
    }
}
void DreadRecon::loop() {
    if(rxQueue) for(int budget=0;budget<12&&xQueueReceive(rxQueue,&mainRecord,0)==pdTRUE;budget++) {
        if(mainRecord.generation!=generation) continue;
        if(mainRecord.info.hasStation) {
            int index=-1;
            for(int i=0;i<stationCount;i++) if(dread::sameMac(stations[i].mac,mainRecord.info.station)) { index=i;break; }
            if(index<0&&stationCount<MAX_STATIONS) { index=stationCount++;memcpy(stations[index].mac,mainRecord.info.station,6); }
            if(index>=0) { stations[index].rssi=mainRecord.rssi;stations[index].packets++;stations[index].lastSeen=millis(); }
        }
        if(capture&&mainRecord.save) {
            uint8_t record[16]; le32(mainRecord.us/1000000,record);le32(mainRecord.us%1000000,record+4);
            le32(mainRecord.length,record+8);le32(mainRecord.original,record+12);
            bool ok=capture.write(record,16)==16&&capture.write(mainRecord.frame,mainRecord.length)==mainRecord.length;
            if(!ok) {
                capture.flush();capture.close();recording=false;
                portENTER_CRITICAL(&rxMux);saving=false;portEXIT_CRITICAL(&rxMux);
                message="SD write failed; monitor remains active";
            } else { portENTER_CRITICAL(&rxMux);++counters.written;counters.bytes+=16+mainRecord.length;portEXIT_CRITICAL(&rxMux); }
        }
    }
    if(capture&&millis()-lastFlush>=1000) { capture.flush();lastFlush=millis(); }
    if(running&&recording&&(millis()-started>=300000||snapshot().bytes>=16*1024*1024)) { stop();message="Capture limit reached (5 min / 16 MiB)"; }
}
void DreadRecon::stop() {
    if(!running&&!capture) return;
    portENTER_CRITICAL(&rxMux);active=false;saving=false;portEXIT_CRITICAL(&rxMux);
    esp_wifi_set_promiscuous(false); running=false;
    while(rxQueue&&uxQueueMessagesWaiting(rxQueue)) loop();
    if(capture) { capture.flush();capture.close(); }
    recording=false;WiFi.mode(WIFI_OFF);message="Receiver stopped; file flushed";
    printStatus();
}
DreadRecon::Stats DreadRecon::snapshot() { portENTER_CRITICAL(&rxMux);auto result=counters;portEXIT_CRITICAL(&rxMux);return result; }
void DreadRecon::dumpAPs() {
    for(int i=0;i<apCount;i++) Serial.printf("AP index=%d bssid=%s channel=%d rssi=%d security=%s ssid=%s\n",i,aps[i].bssid.c_str(),aps[i].channel,aps[i].rssi,securityName(aps[i].security).c_str(),aps[i].ssid.c_str());
    Serial.printf("AP_END count=%d\n",apCount);
}
void DreadRecon::printStatus() {
    auto s=snapshot();
    Serial.printf("RECON running=%d recording=%d bssid=%s channel=%d packets=%lu beacons=%lu probes=%lu data=%lu deauth=%lu eapol=%lu clients=%d dropped=%lu written=%lu bytes=%lu path=%s\n",running,recording,targetBSSID.c_str(),targetChannel,(unsigned long)s.packets,(unsigned long)s.beacons,(unsigned long)s.probes,(unsigned long)s.data,(unsigned long)s.deauth,(unsigned long)s.eapol,stationCount,(unsigned long)s.dropped,(unsigned long)s.written,(unsigned long)s.bytes,capturePath.c_str());
    for(int i=0;i<stationCount;i++) { char mac[18];marauder::formatMacAddress(stations[i].mac,mac);Serial.printf("CLIENT mac=%s packets=%lu rssi=%d\n",mac,(unsigned long)stations[i].packets,stations[i].rssi); }
}
bool DreadRecon::exportCapture() {
    if(running||!capturePath.length()) { Serial.println("PCAP_EXPORT unavailable");return false; }
    File f=SD.open(capturePath,FILE_READ);if(!f) return false;
    Serial.printf("\nPCAP_BEGIN %u\n",(unsigned)f.size());
    uint8_t block[512];while(f.available()) { size_t count=f.read(block,sizeof(block));if(!dreadSerialWriteAll(block,count)){f.close();Serial.println("PCAP_EXPORT host timeout");return false;}delay(1); }
    f.close();return dreadSerialText("\nPCAP_END\n");
}
bool DreadRecon::validateCapture() {
    if(running||!capturePath.length()) { Serial.println("PCAP_CHECK unavailable");return false; }
    File f=SD.open(capturePath,FILE_READ);if(!f) return false;
    uint8_t header[24],expected[24];marauder::makePcapGlobalHeader(SNAP,expected);
    bool valid=f.read(header,24)==24&&memcmp(header,expected,24)==0;uint32_t records=0;
    while(valid&&f.available()) {
        uint8_t rec[16];if(f.read(rec,16)!=16) { valid=false;break; }
        uint32_t length=read32(rec+8),original=read32(rec+12);
        if(read32(rec+4)>=1000000||length>SNAP||original<length||f.available()<int(length)) { valid=false;break; }
        if(f.read(mainRecord.frame,length)!=length) { valid=false;break; }
        dread::FrameInfo info;if(!dread::inspectScopedFrame(mainRecord.frame,length,captureMAC,info)) {valid=false;break;}
        ++records;
    }
    f.close();Serial.printf("PCAP_CHECK valid=%d records=%lu path=%s\n",valid,(unsigned long)records,capturePath.c_str());return valid;
}
bool DreadRecon::selfTest() {
    uint8_t ap[]={2,1,2,3,4,5},other[]={2,9,8,7,6,5},station[]={2,4,3,2,1,6};
    uint8_t frame[64]={};frame[0]=0x80;memcpy(frame+16,ap,6);memcpy(frame+10,ap,6);
    dread::FrameInfo info;bool ok=dread::inspectScopedFrame(frame,24,ap,info)&&info.type==0&&info.subtype==8;
    ok&=!dread::inspectScopedFrame(frame,23,ap,info)&&!dread::inspectScopedFrame(frame,24,other,info);
    frame[0]=8;frame[1]=1;memcpy(frame+4,ap,6);memcpy(frame+10,station,6);
    const uint8_t llc[]={0xaa,0xaa,3,0,0,0,0x88,0x8e};memcpy(frame+24,llc,8);
    ok&=dread::inspectScopedFrame(frame,32,ap,info)&&info.eapol&&info.hasStation;
    frame[1]=0x41;ok&=dread::inspectScopedFrame(frame,32,ap,info)&&!info.eapol;
    frame[1]=3;ok&=!dread::inspectScopedFrame(frame,32,ap,info);
    frame[0]=0x88;frame[1]=1;memcpy(frame+26,llc,8);
    ok&=dread::inspectScopedFrame(frame,34,ap,info)&&info.eapol;
    ok&=!dread::inspectScopedFrame(frame,25,ap,info);
    frame[1]=0x81;ok&=!dread::inspectScopedFrame(frame,29,ap,info);
    frame[0]=8;frame[1]=2;memcpy(frame+10,ap,6);memcpy(frame+4,station,6);memcpy(frame+24,llc,8);
    ok&=dread::inspectScopedFrame(frame,32,ap,info)&&info.eapol&&info.hasStation;
    frame[1]=0;memcpy(frame+16,ap,6);
    ok&=dread::inspectScopedFrame(frame,32,ap,info)&&info.eapol;
    uint8_t mac[6];char text[18];ok&=marauder::formatMacAddress(ap,text)&&marauder::parseMacAddress(text,mac)&&memcmp(ap,mac,6)==0;
    ok&=!marauder::parseMacAddress("GG:00:00:00:00:00",mac);
    uint8_t beacon[25]={0x4c,0,2,0x15};beacon[20]=0x12;beacon[21]=0x34;beacon[22]=0xab;beacon[23]=0xcd;
    marauder::IBeaconPayload decoded;ok&=marauder::parseIBeacon(beacon,25,decoded)&&decoded.major==0x1234&&decoded.minor==0xabcd;
    ok&=!marauder::parseIBeacon(beacon,24,decoded);
    uint8_t pcap[24];marauder::makePcapGlobalHeader(SNAP,pcap);ok&=read32(pcap)==0xa1b2c3d4&&read32(pcap+16)==SNAP&&read32(pcap+20)==105;
    Serial.printf("MARAUDER_SELFTEST passed=%d scope=1 truncation=1 qos=1 protected=1 wds=1 mac=1 ibeacon=1 pcap=1\n",ok);
    return ok;
}
