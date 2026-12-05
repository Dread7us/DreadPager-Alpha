#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "AppConfig.h"
#include "DreadSerial.h"
#include "ContextHelp.h"
#include "AssetCatalog.h"

// Original-release US-band T-LoRa Pager / SX1262.
LILYGO_DECLARE_RADIO();
LilyGoNfcService nfc;
Preferences settings;
lv_obj_t *heading, *body, *footer;
uint32_t hardware, lastPaint, lastLog, lastAlert;
uint32_t loopMaxMs=0,lastLoopMs=0;
int page = 0, wifiCount = -1, bleCount = -1;
int batteryLimit = 20;
bool alerts = true, logging = false, sdReady = false, receiving = false;
bool contextHintsEnabled=true;
bool wheelReverse = true;
bool settingsFocus = false, settingsEditing = false;
int selectedSetting = 0;
String wifiText = "Survey nearby 2.4 GHz networks.\nPress Enter to begin a passive scan.";
String bleText = "Passive survey and timed BLE tests.\nPress to open Bluetooth tools.";
String radioText = "915 MHz receiver ready.\nPress Enter to listen.";
String lastUID, logPath;
extern String deviceMessage;
bool fileShareActive=false,gpsTracking=false,surveyAlerts=false,gaugeCapacityOK=false;
int screenBrightness=12,bleDetailOffset=0;
String bleAddresses[50],bleBeaconKeys[50];int bleRSSI[50]={};dreadassets::Hint bleAddressHints[50];
void openDiscovery();void discoveryClose();void discoveryStop();bool discoveryBusy();
bool discoveryConsole(const String &line);
bool companionBusy();bool companionPaired();bool companionStart();void companionStop();bool companionForget();
String companionInfo(bool secrets=false);String companionMessage();bool companionConsole(const String &line);
String deviceAlias(dreadassets::Kind,const String &,const String &);String deviceBLEAlias(int);
bool idleCpuEnabled=false,idleCpuReduced=false,energyBenchmark=false,radioAsleep=false,uiForcePaint=true;
int autoScreenOffSeconds=60;uint32_t uiPaints=0,uiPaintsSkipped=0;
bool activeLiveView();
void cancelEnergyBench();void restorePendingEnergyTest();void saveLora();
int autoSurveySeconds=0;uint32_t autoSurveyNext=0;
void setAutoSurvey(int seconds);void cycleAutoSurvey();
bool handleDeviceCommand(const String &line);
void stopFileShare();void stopGpsTrack();void resetDeviceFocus();
int hapticPattern=3,hapticStrength=2;
const char *hapticPatternName();const char *hapticStrengthName();bool playHaptic(bool preview=false);
void notify();void openSpace(int parent);void closeSpace();bool spaceNavigate(int delta);bool spaceActivate();bool spaceBack();bool spaceKeyboardInput(char key);bool spaceConsole(const String &line);bool spaceNetworkBusy();bool spaceWorking();void spaceCancel();void spaceStopJobs();uint32_t spaceNextWakeSeconds();void spaceShutdown();bool spaceLiveView();bool spaceIsOpen();
String wifiNames[5], wifiMetrics[5], bleNames[50], bleMetrics[50], bleDetails[50];
const char *pages[] = {"Status", "Wi-Fi survey", "BLE survey", "GPS", "LoRa diagnostics", "NFC reader", "SD logging", "Settings", "Spectrum"};
#include "DreadRecon.h"
#include "BleLab.h"
#include "RadioTools.h"
#include "Spectrum.h"
#include "PowerControl.h"
#include "GpsSatellites.h"
#include "DisplayPreferences.h"
#include "DeviceTools.h"
#include "SpaceControls.h"
#include "DisplaySettingsControls.h"
#include "DiscoveryControls.h"
#include "DiscoveryLink.h"
#include "DreadUI.h"

void logEvent(const String &event) {
    if(Serial)Serial.println(event);
    if (!logging || !sdReady) return;
    File f = SD.open(logPath, FILE_APPEND);
    if (!f) { logging = false; Serial.println("SD write failed; logging stopped"); return; }
    String escaped = event; escaped.replace("\"", "\"\"");
    f.printf("%lu,\"%s\"\n", (unsigned long)millis(), escaped.c_str());
    f.flush(); f.close();
}
const char *hapticPatternName(){static const char *names[]={"Single","Double","Triple","Buzz"};return names[constrain(hapticPattern,0,3)];}
const char *hapticStrengthName(){static const char *names[]={"Soft","Medium","Strong"};return names[constrain(hapticStrength,0,2)];}
bool playHaptic(bool preview){
    if(!(hardware&HW_DRV_ONLINE)||(!preview&&!alerts))return false;
    instance.drv.stop();instance.drv.selectLibrary(1);
    if(!instance.drv.setMode(HapticMode::INTERNAL_TRIGGER))return false;
    for(int i=0;i<8;i++)instance.drv.setWaveform(i,0);
    static const uint8_t clicks[]={3,2,1},buzzes[]={50,49,47};
    int count=hapticPattern==3?1:hapticPattern+1,slot=0;
    for(int i=0;i<count;i++){instance.drv.setWaveform(slot++,hapticPattern==3?buzzes[hapticStrength]:clicks[hapticStrength]);if(i+1<count)instance.drv.setWaveform(slot++,0x80|10);}
    instance.drv.setWaveform(slot,0);return instance.drv.run();
}
void notify(){playHaptic(false);}
void saveSettings() {
    settings.putBool("help_hints",contextHintsEnabled);settings.putBool("alerts", alerts);settings.putInt("haptic_style",hapticPattern);settings.putInt("haptic_level",hapticStrength);
    settings.putInt("battery", batteryLimit);
    settings.putBool("wheel_reverse", wheelReverse);
    settings.putInt("kb_mode",keyboardLightMode);
    settings.putBool("idle_sleep",idleSleepEnabled);
    settings.putInt("auto_screen",autoScreenOffSeconds);settings.putBool("idle_cpu",idleCpuEnabled);
    settings.putInt("display_level",screenBrightness);settings.putBool("survey_alerts",surveyAlerts);
}
void toggleWheelDirection() {
    wheelReverse = !wheelReverse;
    saveSettings();
    Serial.printf("SETTINGS wheel_reverse=%d\n",wheelReverse);
    lastPaint = 0;
}
void changePage(int delta) {
    discoveryClose();closeDisplaySettings();closeSpace();
    resetDeviceFocus();
    if(page==8){if(spectrumEditing){spectrumSave();spectrumClear();}spectrumStop();spectrumFocus=false;spectrumEditing=false;spectrumLive=false;}
    clearToolFocus(); settingsFocus = false; settingsEditing = false;
    page = (page + delta + PAGE_COUNT) % PAGE_COUNT;
    Serial.printf("PAGE %d %s\n",page+1,pages[page]);
    lastPaint = 0;
}
void selectPage(int next) {
    userInteraction();
    if(wakeScreen()||powerMenuOpen||powerBusy) return;
    if(page==8&&next!=8){if(spectrumEditing){spectrumSave();spectrumClear();}spectrumStop();spectrumFocus=false;spectrumEditing=false;spectrumLive=false;}
    discoveryClose();closeDisplaySettings();closeSpace();resetDeviceFocus();clearToolFocus(); page = next; settingsFocus = false; settingsEditing = false;
    lastPaint = 0;
    Serial.printf("PAGE %d %s\n",page+1,pages[page]);
}
void openSpectrumPage(){wakeScreen();powerMenuOpen=false;selectPage(8);}
void navigate(int delta) {
    if(navigatePower(delta)) return;
    if(discoveryNavigate(delta))return;
    if(displayNavigate(delta))return;
    if(spaceNavigate(delta))return;
    if(deviceToolsNavigate(delta)) return;
    if(spectrumNavigate(delta)) return;
    if(page==7 && settingsFocus) {
        if(settingsEditing) {
            if(selectedSetting==7){screenBrightness=constrain(screenBrightness+delta,1,16);wakeBrightness=screenBrightness;if(!screenOff)instance.setBrightness(screenBrightness);}
            else batteryLimit=constrain(batteryLimit+delta*5,5,50);
            saveSettings();
        } else selectedSetting=(selectedSetting+delta+SETTINGS_COUNT)%SETTINGS_COUNT;
        lastPaint=0;
        Serial.printf("MENU selected=%d editing=%d limit=%d\n",selectedSetting,settingsEditing,batteryLimit);
    } else if(!navigateRadioTools(delta)) changePage(delta);
}
void activate() {
    if(activatePower()) return;
    if(discovery::activate())return;
    if(displayActivate())return;
    if(spaceActivate())return;
    if(deviceToolsActivate()) return;
    if(spectrumActivate()) return;
    if(activateRadioTools()) return;
    if (page == 7) {
        if(!settingsFocus) { settingsFocus=true; selectedSetting=0; settingsEditing=false; }
        else if(settingsEditing) { settingsEditing=false; saveSettings(); }
        else if(selectedSetting==0) { alerts=!alerts; saveSettings(); notify(); }
        else if(selectedSetting==1) settingsEditing=true;
        else if(selectedSetting==2) toggleWheelDirection();
        else if(selectedSetting==3) {keyboardLightMode=(keyboardLightMode+1)%3;saveSettings();applyKeyboardLighting();}
        else if(selectedSetting==4) {idleSleepEnabled=!idleSleepEnabled;saveSettings();}
        else if(selectedSetting==5) openPowerMenu();
        else if(selectedSetting==6) openDeviceHub();
        else if(selectedSetting==7) settingsEditing=true;
        else if(selectedSetting==8){surveyAlerts=!surveyAlerts;saveSettings();}
        else if(selectedSetting==11)openDisplaySettings();
        else if(selectedSetting==10){contextHintsEnabled=!contextHintsEnabled;saveSettings();}
        else if(selectedSetting==9){autoScreenOffSeconds=autoScreenOffSeconds==0?30:autoScreenOffSeconds==30?60:autoScreenOffSeconds==60?120:0;saveSettings();}

        else { settingsFocus=false; settingsEditing=false; }
    }
    lastPaint = 0;
}
void goBack() {
    userInteraction();if(wakeScreen()||powerBusy)return;
    if(powerMenuOpen){powerMenuOpen=false;}
    else if(discoveryBack()){}
    else if(displayBack()){}
    else if(spaceBack()){}
    else if(deviceToolsBack()){}
    else if(page==8&&spectrumEditing){spectrumEditing=false;spectrumSave();spectrumClear();}
    else if(page==8&&spectrumLive&&waterfallFrozen){waterfallResume();}
    else if(page==8&&spectrumLive){spectrumStop();if(toneMonitor){toneMonitor=false;spectrumClear();spectrumRow=9;}else spectrumRow=5;spectrumLive=false;spectrumFocus=true;}
    else if(page==8&&spectrumFocus){spectrumFocus=false;}
    else if(page==7&&settingsEditing){settingsEditing=false;saveSettings();}
    else if(page==7&&settingsFocus){settingsFocus=false;}
    else if(page==1&&wifiFocus){
        if(wifiView==WIFI_CLIENT_DETAIL)wifiView=WIFI_CLIENTS;
        else if(wifiView==WIFI_PACKETS){recon.stop();wifiView=WIFI_TOOLS;}
        else if(wifiView!=WIFI_TOOLS){if(recon.scanActive){WiFi.mode(WIFI_OFF);WiFi.scanDelete();recon.scanActive=false;recon.message="Survey cancelled";}wifiView=WIFI_TOOLS;}
        else wifiFocus=false;
    }
    else if(page==2&&bleLabBack()){}
    else if(page==2&&bleDetail)bleDetail=false;
    else if(page==2&&bleFocus)bleFocus=false;
    else if(page==2&&NimBLEDevice::getScan()->isScanning()){NimBLEDevice::getScan()->stop();bleCount=-1;bleText="Survey cancelled";}
    else if(page!=0)selectPage(0);
    lastPaint=0;Serial.printf("BACK page=%d\n",page+1);
}
void paint() {
    if(screenOff&&!powerBusy)return;
    String text;
    switch (page) {
    case 0:
        text = "Battery: " + String(instance.getBatteryPercent(), 0) + "%\n";
        text += "Probe mask: 0x" + String(hardware, HEX) + "\n";
        text += "Keyboard: " + String((hardware & HW_KEYBOARD_ONLINE) ? "online" : "unavailable");
        text += "   SD: " + String(sdReady ? "mounted" : "unavailable");
        text += "\nRadio build: " LILYGO_RADIO_NAME " (identity requires verification)";
        break;
    case 1: text = wifiText; break;
    case 2: text = bleText; break;
    case 3:
        text = "Receiver: " + String(instance.gps.probeSuccess() ? "Online" : (instance.gps.probeInProgress() ? "Searching" : "Unavailable"));
        text += "\nSatellites: " + String(instance.gps.satellites.value());
        if (instance.gps.location.isValid() && instance.gps.location.age() < 10000)
            text += "\nLat: " + String(instance.gps.location.lat(), 6) + "\nLon: " + String(instance.gps.location.lng(), 6);
        else text += "\nWaiting for satellite lock.\nUse a clear view of the sky.";
        break;
    case 4: text = (hardware & HW_RADIO_ONLINE) ? radioText : "Radio initialization failed; check actual module variant."; break;
    case 5:
        text = (hardware & HW_NFC_ONLINE) ? (nfc.isRunning()?"Polling for nearby NFC tags.":"Ready to discover an NFC tag.") : "NFC module unavailable.";
        text += "\nHold a tag close to the Pager.\n\nUID: " + (lastUID.length()?lastUID:String("No tag read yet"));
        break;
    case 6:
        text = "Storage: " + String(sdReady ? "Ready" : "No card");
        text += "\nSession: " + String(logging ? "Recording" : "Stopped");
        text += "\n\nFile: " + (logPath.length()?logPath:String("No session yet"));
        break;
    case 7:
        text = "Haptic feedback: " + String(alerts ? "Enabled" : "Muted");
        text += "\nLow battery alert: " + String(batteryLimit) + "%";
        text += "\nReverse wheel: " + String(wheelReverse ? "On" : "Off");
        text += "\n\nSettings are saved automatically.";
        break;
    }
    bool dynamic=discovery::view!=discovery::Closed||spaceLiveView()||powerBusy||energyBenchmark||bleLabFocus||bleLabActive||(spectrumLive&&spectrumRunning)||(page==1&&recon.running)||(page==4&&receiving)||(page==5&&nfc.isRunning())||(page==3&&peripheralLive)||deviceScreen==DEVICE_BATTERY||deviceScreen==DEVICE_SYSTEM||deviceScreen==DEVICE_CLOCK||deviceScreen==DEVICE_HISTORY||deviceScreen==DEVICE_JOBS||deviceScreen==DEVICE_ENERGY;
    static String previousKey,previousText,previousNotice;
    if(!dynamic&&!uiForcePaint){auto charge=instance.getChargeStatus();String key=String((unsigned long)(displayEpoch()/60))+String(millis()/60000)+","+String(instance.getBatteryPercent(),0)+","+String(instance.gps.satellites.value())+","+String(gpsFresh())+","+String(receiving)+String(logging)+String(gpsTracking)+String(fileShareActive)+","+String(autoSurveySeconds)+","+String(charge.charging)+String(charge.chargeDone)+String(charge.vbusPresent)+","+String(shareRequests)+","+String(fileShareActive?WiFi.softAPgetStationNum():0);if(key==previousKey&&text==previousText&&deviceMessage==previousNotice){++uiPaintsSkipped;return;}previousKey=key;previousText=text;previousNotice=deviceMessage;}else previousKey="";
    DreadUI::render(text);++uiPaints;uiForcePaint=false;
}
void screenshot() {
    uiForcePaint=true;paint(); lv_obj_invalidate(lv_screen_active()); lv_refr_now(nullptr);
    lv_screen_capture_t capture;
    if(!lv_get_screen_capture(&capture)) { Serial.println("DPFRAME_ERROR"); return; }
    size_t bytes=(size_t)capture.width*capture.height*2;
    Serial.printf("\nDPFRAME %u %u %u %u\n",capture.width,capture.height,capture.rgb565_swapped,(unsigned)bytes);
    const uint8_t *pixels=(const uint8_t*)capture.pixels;
    for(size_t offset=0;offset<bytes;offset+=1024) {
        if(!dreadSerialWriteAll(pixels+offset,min((size_t)1024,bytes-offset))){Serial.println("DPFRAME_ERROR host timeout");return;} delay(1);
    }
    dreadSerialText("\nDPFRAME_END\n");
}
void printStatus() {
    Serial.printf("CONTEXT_HELP enabled=%d\n",contextHintsEnabled);
    printPowerStatus();printBleLabStatus(); spectrumStatus();handleDeviceCommand("device-status");
    Serial.printf("TOOLS wifi_focus=%d wifi_view=%d wifi_tool=%d ap_cursor=%d ble_focus=%d ble_cursor=%d ble_detail=%d radio_rx=%d nfc_poll=%d\n",wifiFocus,(int)wifiView,wifiTool,wifiAPCursor,bleFocus,bleCursor,bleDetail,receiving,nfc.isRunning());
    Serial.printf("STATUS page=%d mask=%08lx sd=%d gnss=%d fix=%d sats=%lu heap=%u alerts=%d limit=%d log=%d wheel_reverse=%d settings_focus=%d selected_setting=%d settings_editing=%d\n",page+1,(unsigned long)hardware,sdReady,instance.gps.probeSuccess(),instance.gps.location.isValid()&&instance.gps.location.age()<10000,(unsigned long)instance.gps.satellites.value(),ESP.getFreeHeap(),alerts,batteryLimit,logging,wheelReverse,settingsFocus,selectedSetting,settingsEditing);
}
void checkLog() {
    if(!sdReady || logging || !logPath.length()) { Serial.println("SDLOG_CHECK unavailable"); return; }
    File f=SD.open(logPath,FILE_READ);
    if(!f || f.size()>4096) { Serial.println("SDLOG_CHECK open_or_size_error"); return; }
    unsigned int bytes=f.size(); String contents=f.readString(); f.close();
    Serial.printf("SDLOG_CHECK path=%s bytes=%u header=%d start=%d stop=%d\n",logPath.c_str(),bytes,contents.startsWith("uptime_ms,event"),contents.indexOf("logging started")>=0,contents.indexOf("logging stopped")>=0);
}
void setup() {
    Serial.setTxBufferSize(4096);Serial.begin(115200);Serial.setTxTimeoutMs(0);
    settings.begin("dreadpager", false);
    loadDisplayPreferences();
    wifiSSIDFilter=settings.getBool("wifi_filter",false);
    contextHintsEnabled=settings.getBool("help_hints",true);alerts = settings.getBool("alerts", true);hapticPattern=constrain(settings.getInt("haptic_style",3),0,3);hapticStrength=constrain(settings.getInt("haptic_level",2),0,2);
    batteryLimit = constrain(settings.getInt("battery", 20), 5, 50);
    wheelReverse = settings.getBool("wheel_reverse", DREAD_DEFAULT_REVERSE_WHEEL);
    keyboardLightMode=constrain(settings.getInt("kb_mode",0),0,2);
    idleSleepEnabled=settings.getBool("idle_sleep",true);
    autoScreenOffSeconds=settings.getInt("auto_screen",DREAD_DEFAULT_AUTO_SCREEN_SECONDS);if(autoScreenOffSeconds!=0&&autoScreenOffSeconds!=30&&autoScreenOffSeconds!=60&&autoScreenOffSeconds!=120)autoScreenOffSeconds=60;idleCpuEnabled=false;
    screenBrightness=constrain(settings.getInt("display_level",DREAD_DEFAULT_BRIGHTNESS),1,16);wakeBrightness=screenBrightness;surveyAlerts=settings.getBool("survey_alerts",false);
    auto options = instance.getDefaultInitOptions();
    // Disable automatic FATFS formatting; initialize native audio, skip unused sensor.
    options.initFatfs = false; options.initAudio = true;
    options.initCodec = true; options.initSensor = false;
    hardware = instance.begin(options);
    restorePendingEnergyTest();gaugeEnsureCapacity();gaugeCapacityOK=instance.gauge.getDesignCapacity()==1500;
    sdReady = (hardware & HW_SD_ONLINE) != 0;
    beginLvglHelper(instance);
    // This application consumes native inputs directly; prevent LVGL stealing them.
    if (lv_get_keyboard_indev()) lv_indev_enable(lv_get_keyboard_indev(), false);
    if (lv_get_encoder_indev()) lv_indev_enable(lv_get_encoder_indev(), false);
    instance.bootButton.setLongClickTime(1800);
    instance.bootButton.setLongClickDetectedHandler(handleBootHold);
    instance.bootButton.setClickHandler(handleBootClick);
    instance.bootButton.setDoubleClickHandler(handleBootClick);
    recon.begin(settings);spectrumBegin();deviceToolsBegin();spaceBegin();discovery::begin();companion::load();
    DreadUI::create();
    instance.setBrightness(screenBrightness);
    NimBLEDevice::init("DreadPager");
    userInteraction();
    if((esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_EXT1||esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_TIMER)&&idleResumePage>=0&&idleResumePage<PAGE_COUNT) page=idleResumePage;
    idleResumePage=-1;
    Serial.printf("DreadPager Alpha v" DREAD_VERSION " START mask=%08lx\n", (unsigned long)hardware);
    Serial.printf("WAKE cause=%d reset_reason=%d\n",(int)esp_sleep_get_wakeup_cause(),(int)esp_reset_reason());
    paint();
}
void loop() {
    uint32_t loopStartedAt=millis();
    instance.loop(); nfc.loop(); recon.loop();
    // Bounded USB batches avoid one I2C-heavy loop per uploaded character.
    for(uint8_t serialBudget=0;serialBudget<16&&Serial.available();++serialBudget) {
        DreadSerialReplyScope reply;char command=Serial.read();userInteraction();
        if(consumeConsole(command)) {}
        else if(command>='1' && command<='9') selectPage(command-'1');
        else if(command=='\b'||command==127||command==27) goBack();
        else if(command=='e') activate();
        else if(command=='S') screenshot();
        else if(command=='i') printStatus();
        else if(command=='L') checkLog();
        else if(command=='j') navigate(1);
        else if(command=='k') navigate(-1);
    }
    char key;
    if (instance.getKeyChar(&key) == KB_PRESSED) {
        userInteraction();
        bool woke=wakeScreen();
        if(discoveryKeyboardInput(key)){}
        else if(displayKeyboardInput(key)){}
        else if(spaceKeyboardInput(key)){}
        else if(woke) {}
        else if(key=='\b'||key==127||key==27)goBack();
        else if (key >= '1' && key <= '9') selectPage(key-'1');
        else if (key == 'j') navigate(1);
        else if (key == 'k') navigate(-1);
        else if (key == '\n' || key == '\r') activate();
    }
    auto wheel = instance.getRotary();
    if(screenOff&&(wheel.dir!=ROTARY_DIR_NONE||wheel.centerBtnClicked)) wakeScreen();
    else {
    if (wheel.dir != ROTARY_DIR_NONE) {
        int delta = wheel.dir == ROTARY_DIR_DOWN ? 1 : -1;
        if(wheelReverse) delta = -delta;
        Serial.printf("WHEEL raw=%s reverse=%d step=%d\n",wheel.dir==ROTARY_DIR_DOWN?"down":"up",wheelReverse,delta);
        navigate(delta);
    }
    if (wheel.centerBtnClicked) activate();
    }
    instance.clearRotaryMsg();
    if(recon.pollScan()) { wifiCount=recon.apCount;discovery::observeWifi();recordSurveyEvent(0); spectrumScanComplete();if(surveyAlerts&&!spectrumRunning)notify();lastPaint=0; }
    spectrumLoop();bleLabTick();deviceToolsLoop();spaceLoop();discovery::tick();companion::tick();
    auto scan = NimBLEDevice::getScan();
    if (bleCount == -2 && !scan->isScanning()) {
        auto results = scan->getResults(); bleCount = results.getCount();
        bleCount=min(bleCount,50);
        bleText = String(bleCount) + " BLE advertisers";
        for (int i=0;i<bleCount;i++) {
            auto device=results.getDevice(i);
            String address=device->getAddress().toString().c_str();
            bleAddresses[i]=address;bleRSSI[i]=device->getRSSI();bleBeaconKeys[i]="";
            bleAddressHints[i]=dreadassets::addressHint(dreadassets::Kind::BLEAddress,address.c_str(),device->getAddress().getType());
            bleNames[i]=device->haveName()?String(device->getName().c_str()):address;
            if(!bleNames[i].length())bleNames[i]=address;
            bleMetrics[i]=String(device->getRSSI())+" dBm";
            bleDetails[i]=bleNames[i]+"\n"+address+"\nRSSI: "+String(device->getRSSI())+" dBm";
            if(device->haveManufacturerData()) {
                auto data=device->getManufacturerData();marauder::IBeaconPayload beacon;
                if(marauder::parseIBeacon((const uint8_t*)data.data(),data.size(),beacon)) {
                    bleMetrics[i]="iBeacon "+String(device->getRSSI());
                    String uuid;char pair[3];for(auto byte:beacon.uuid){snprintf(pair,sizeof(pair),"%02x",byte);uuid+=pair;}
                    bleBeaconKeys[i]=uuid+"/"+String(beacon.major)+"/"+String(beacon.minor);
                    bleDetails[i]+="\niBeacon "+String(beacon.major)+":"+String(beacon.minor)+" / TX "+String(beacon.measured_power)+"\nUUID: "+uuid;
                } else bleDetails[i]+="\nManufacturer bytes: "+String(data.size());
            }
            if(Serial)Serial.printf("BLE_DEVICE index=%d name=%s metric=%s\n",i,bleNames[i].c_str(),bleMetrics[i].c_str());
        }
        discovery::observeBLE();recordSurveyEvent(1);if(surveyAlerts&&!discoveryBusy())notify();
        logEvent("ble_count=" + String(bleCount)); scan->clearResults();
        if(page==2) {bleFocus=true;bleCursor=bleCount?2:0;bleDetail=false;bleDetailOffset=0;}
        lastPaint=0;
    }
    const auto &tag = nfc.lastResult();
    if (tag.uidLen && lastUID != tag.uidText) { lastUID = tag.uidText; discovery::observe(dreadassets::Kind::NFCUID,lastUID,"NFC tag",-127,false,dreadassets::Hint::ProtocolID); logEvent("nfc_uid=" + lastUID); notify();lastPaint=0; }
    if (receiving) {
        uint32_t irq = radio.getIrqFlags();
        if (irq & RADIOLIB_SX126X_IRQ_RX_DONE) {
            uint8_t bytes[255]; size_t len = radio.getPacketLength();
            int state = radio.readData(bytes, min(len, sizeof(bytes)));
            radioText = "RX state=" + String(state) + " bytes=" + String(len) + "\nRSSI=" + String(radio.getRSSI()) + " SNR=" + String(radio.getSNR());
            ++radioPackets;logEvent(radioText);int restart=radio.startReceive();if(restart){receiving=false;radioText+=" / RX restart error "+String(restart);}
        }
    }
    if (millis() - lastLog >= 10000) {
        lastLog = millis(); logEvent("battery=" + String(instance.getBatteryPercent(), 0));
        if(Serial){printStatus(); if(recon.running) recon.printStatus();}
        if (instance.gps.location.isValid() && instance.gps.location.age() < 10000)
            logEvent("gps_lat=" + String(instance.gps.location.lat(), 6) + ";lon=" + String(instance.gps.location.lng(), 6));
    }
    float battery = instance.getBatteryPercent();
    if ((hardware & HW_GAUGE_ONLINE) && gaugeCapacityOK && battery >= 0 && battery <= batteryLimit && millis() - lastAlert > 60000) {
        lastAlert = millis(); notify(); logEvent("low_battery");
    }
    if (!screenOff && (millis() - lastPaint >= 500 || lastPaint == 0)) {uiForcePaint=uiForcePaint||lastPaint==0;lastPaint = millis(); paint(); }
    if(!screenOff||powerBusy||powerMenuOpen)lv_timer_handler(); processIdleLighting(); processPowerAction();lastLoopMs=millis()-loopStartedAt;loopMaxMs=max(loopMaxMs,lastLoopMs); delay(2);
}

