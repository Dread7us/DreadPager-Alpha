#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <SD.h>
#include <Preferences.h>
#include <esp_wifi.h>
#include <MarauderMacAddress.h>
#include <PcapHeader.h>
#include "FrameAnalysis.h"

class DreadRecon {
public:
    struct AP { String ssid,bssid; int rssi=0,channel=0,security=0; };
    struct Station { uint8_t mac[6]={}; int rssi=0; uint32_t packets=0,lastSeen=0; };
    struct Stats { uint32_t packets=0,beacons=0,probes=0,data=0,deauth=0,eapol=0,dropped=0,written=0,bytes=0; int rssi=-127; };
    static constexpr int MAX_APS=40,MAX_STATIONS=24;
    AP aps[MAX_APS]; int apCount=0;
    Station stations[MAX_STATIONS]; int stationCount=0;
    String targetSSID,targetBSSID,capturePath,message="Scan and select your network";
    int targetChannel=0;
    bool running=false,recording=false,scanActive=false;
    bool begin(Preferences &prefs);
    bool scan();
    bool pollScan();
    bool selectTarget(int index);
    bool start(bool savePcap,bool sdReady);
    void stop();
    void loop();
    Stats snapshot();
    String securityName(int value) const;
    void dumpAPs();
    void printStatus();
    bool exportCapture();
    bool selfTest();
    bool validateCapture();
private:
    Preferences *preferences=nullptr;
    uint8_t targetMAC[6]={};
    uint8_t captureMAC[6]={};
    File capture;
    uint32_t started=0,lastFlush=0,lastActivity=0;
    static void rxCallback(void *buffer,wifi_promiscuous_pkt_type_t type);
};
extern DreadRecon recon;
