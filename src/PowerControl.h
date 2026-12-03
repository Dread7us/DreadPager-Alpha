#pragma once
#include <esp_sleep.h>
#include "DreadWakeLease.h"
#include "DreadRecon.h"
void paint();
void logEvent(const String &event);
void saveSettings();
void checkLog();
bool powerMenuOpen=false,screenOff=false,powerBusy=false;
// 0=Auto after 15 s, 1=On while display on, 2=Off.
int keyboardLightMode=0;
bool idleSleepEnabled=true,idleSleepRequested=false;
uint32_t lastUserInput=0,screenOffSince=0;
DreadWakeLease usbWakeLease;uint32_t usbWakeChecked=0;
// USB-powered standby keeps CDC reachable; only automatic deep sleep is blocked.
// Cache the charger read so dark-screen standby adds at most one I2C read/second.
bool usbStandbyPowered=false;uint32_t usbStandbyChecked=0;
bool usbStandbyPresent(bool force=false){uint32_t now=millis();if(force||!usbStandbyChecked||now-usbStandbyChecked>=1000){usbStandbyChecked=now;usbStandbyPowered=instance.getChargeStatus().vbusPresent;}return usbStandbyPowered;}
RTC_DATA_ATTR int idleResumePage=-1;
constexpr int SETTINGS_COUNT=int(dreadhelp::catalog(dreadhelp::Section::Settings).size);
void applyKeyboardLighting() {
    uint8_t level=(!screenOff&&!powerBusy&&keyboardLightMode!=2&&
        (keyboardLightMode==1||millis()-lastUserInput<15000))?127:0;
    if(instance.kb.getBrightness()!=level) instance.kb.setBrightness(level);
}
void boostActiveCpu(){if(idleCpuReduced||getCpuFrequencyMhz()!=240){setCpuFrequencyMhz(240);idleCpuReduced=false;Serial.printf("CPU_ACTIVE mhz=%u\n",getCpuFrequencyMhz());}}
void userInteraction() {if(energyBenchmark)cancelEnergyBench();boostActiveCpu();lastUserInput=millis();applyKeyboardLighting();}
uint32_t idleBusyMask() {
    return (discoveryBusy()?65536:0)|(usbWakeLease.remaining(millis())?32768:0)|(spaceWorking()?16384:0)|(bleLabActive?8192:0)|(recon.running?1:0)|(recon.scanActive?2:0)|(NimBLEDevice::getScan()->isScanning()?4:0)|
        (spectrumRunning?256:0)|(fileShareActive?512:0)|(gpsTracking?1024:0)|(autoSurveySeconds?2048:0)|(energyBenchmark?4096:0)|(receiving?8:0)|(nfc.isRunning()?16:0)|(logging?32:0)|(page==3&&!spaceIsOpen()?64:0)|
        ((consoleReading||Serial.available())?128:0);
}
int powerSelection=3,pendingPower=-1;
uint32_t powerTestWakeSeconds=0;
void ageIdleForTest() {screenOffSince=millis()-61000;powerTestWakeSeconds=5;}
uint8_t wakeBrightness=12;
String powerStatusText;
void runPowerSleepTest() {powerTestWakeSeconds=5;pendingPower=1;powerMenuOpen=false;}
bool wakeScreen() {
    if(!screenOff) return false;
    screenOff=false;powerTestWakeSeconds=0;instance.setBrightness(wakeBrightness);lastPaint=0;userInteraction();
    Serial.println("POWER_SCREEN on=1");return true;
}
bool handleUSBWakeCommand(const String &line){
    if(line=="wake-status"){Serial.printf("USB_WAKE remaining_seconds=%lu\n",(unsigned long)((usbWakeLease.remaining(millis())+999)/1000));return true;}
    if(line!="wake"&&!line.startsWith("wake "))return false;
    unsigned long seconds=120;
    if(line!="wake"){const char *begin=line.c_str()+5;char *end=nullptr;seconds=strtoul(begin,&end,10);if(begin==end||*end||seconds>900){Serial.println("USB_WAKE rejected=duration_range_0_900");return true;}}
    if(!seconds){usbWakeLease.stop();Serial.println("USB_WAKE active=0");return true;}
    if(powerBusy||(pendingPower>=0&&!idleSleepRequested)){Serial.println("USB_WAKE rejected=power_action");return true;}
    if(!usbWakeLease.start(millis(),seconds,instance.getChargeStatus().vbusPresent)){Serial.println("USB_WAKE rejected=USB_power_required");return true;}
    if(idleSleepRequested){pendingPower=-1;idleSleepRequested=false;}
    userInteraction();wakeScreen();lastPaint=0;uiForcePaint=true;
    Serial.printf("USB_WAKE active=1 seconds=%lu\n",seconds);return true;
}
void openPowerMenu() {
    userInteraction();wakeScreen();powerMenuOpen=true;powerSelection=3;lastPaint=0;
    Serial.println("POWER_MENU open=1 selected=3");
}
void handleBootHold(Button2 &) { openPowerMenu(); }
void handleBootClick(Button2 &) { userInteraction();wakeScreen(); }
void printPowerStatus() {
    Serial.printf("POWER menu=%d selected=%d screen_off=%d pending=%d busy=%d brightness=%u\n",powerMenuOpen,powerSelection,screenOff,pendingPower,powerBusy,(unsigned)instance.getBrightness());
    Serial.printf("ENERGY_CONFIG cpu_mhz=%u idle_cpu=%d auto_screen=%d radio_sleep=%d paints=%lu skipped=%lu bench=%d\n",getCpuFrequencyMhz(),idleCpuEnabled,autoScreenOffSeconds,radioAsleep,(unsigned long)uiPaints,(unsigned long)uiPaintsSkipped,energyBenchmark);
    Serial.printf("POWER_USB present=%d auto_sleep_blocked=%d manual_poweroff_available=1\n",usbStandbyPresent(),usbStandbyPowered);
    Serial.printf("LIGHT mode=%d keyboard=%u idle_sleep=%d idle_busy=%lu input_age=%lu off_age=%lu\n",keyboardLightMode,(unsigned)instance.kb.getBrightness(),idleSleepEnabled,(unsigned long)idleBusyMask(),(unsigned long)(millis()-lastUserInput),(unsigned long)(screenOff?millis()-screenOffSince:0));
}
bool navigatePower(int delta) {
    userInteraction();
    if(wakeScreen()) return true;
    if(powerBusy) return true;
    if(!powerMenuOpen) return false;
    powerSelection=(powerSelection+delta+4)%4;lastPaint=0;printPowerStatus();return true;
}
bool activatePower() {
    userInteraction();
    if(wakeScreen()) return true;
    if(powerBusy) return true;
    if(!powerMenuOpen) return false;
    powerMenuOpen=false;if(powerSelection!=3) pendingPower=powerSelection;
    lastPaint=0;printPowerStatus();return true;
}
void processPowerAction() {
    if(pendingPower<0) return;
    if(idleSleepRequested&&usbStandbyPresent(true)){idleSleepRequested=false;pendingPower=-1;Serial.println("POWER_IDLE_SLEEP cancelled=USB_standby");return;}
    if(pendingPower==2) {
        pendingPower=-1;wakeBrightness=instance.getBrightness();if(!wakeBrightness)wakeBrightness=12;
        instance.setBrightness(0);screenOff=true;screenOffSince=millis();applyKeyboardLighting();Serial.println("POWER_SCREEN on=0");return;
    }
    if(spaceNetworkBusy()){spaceCancel();return;}
    uint32_t satelliteWake=idleSleepRequested?spaceNextWakeSeconds():0;
    // The native sleep helper requires BOOT released before arming its wake pin.
    if(digitalRead(0)==LOW) return;
    usbWakeLease.stop();boostActiveCpu();uiForcePaint=true;
    int action=pendingPower;pendingPower=-1;powerBusy=true;
    applyKeyboardLighting();
    powerStatusText=action==0?"Restarting...\nSaving settings and closing files.":"Powering off...\nSaving settings and closing files.";
    paint();lv_refr_now(nullptr);
    discoveryStop();spaceShutdown();autoSurveySeconds=0;if(bleLabActive)bleLabStop("Power cleanup");stopFileShare();stopGpsTrack();spectrumStop();recon.stop();
    if(recon.scanActive) {WiFi.scanDelete();recon.scanActive=false;}
    WiFi.mode(WIFI_OFF);
    auto scan=NimBLEDevice::getScan();if(scan->isScanning()) scan->stop();
    if(nfc.isRunning()) nfc.stop();
    if(hardware&HW_RADIO_ONLINE) radio.sleep();receiving=false;
    if(logging) {logEvent("logging stopped");logging=false;}
    if(powerTestWakeSeconds&&recon.capturePath.length()) recon.validateCapture();
    if(powerTestWakeSeconds&&logPath.length()) checkLog();
    saveSettings();saveLora();spectrumSave();
    Serial.printf("POWER_CLEANUP recording=%d logging=%d radio_rx=%d nfc_poll=%d\n",recon.recording,logging,receiving,nfc.isRunning());
    if(sdReady) {SD.end();sdReady=false;}
    NimBLEDevice::deinit(true);
    if(action==0) {Serial.println("POWER_RESTART");Serial.flush();delay(100);ESP.restart();return;}
    bool shipRequested=(powerTestWakeSeconds||idleSleepRequested)?false:instance.shutdown();
    if(shipRequested) {Serial.println("POWER_SHIP requested=1");Serial.flush();delay(1000);}
    powerStatusText="USB-powered: entering low-power sleep.\nPress BOOT to wake.\nOn battery: hold PWR for one second.";
    paint();lv_refr_now(nullptr);delay(500);
    Serial.printf("POWER_SLEEP timer_test_seconds=%lu\n",(unsigned long)powerTestWakeSeconds);Serial.flush();
    WakeupSource_t source=WAKEUP_SRC_BOOT_BUTTON;
    if(powerTestWakeSeconds||satelliteWake) source=static_cast<WakeupSource_t>(WAKEUP_SRC_BOOT_BUTTON|WAKEUP_SRC_TIMER);
    instance.sleep(source,true,powerTestWakeSeconds?powerTestWakeSeconds:satelliteWake);
    // Never continue with partially suspended hardware if the BSP rejects sleep.
    ESP.restart();
}
void processIdleLighting() {
    if(usbWakeLease.remaining(millis())&&millis()-usbWakeChecked>=1000){usbWakeChecked=millis();usbWakeLease.refresh(millis(),usbStandbyPresent());}
    applyKeyboardLighting();
    if(energyBenchmark)return;
    if(!screenOff&&autoScreenOffSeconds&&!activeLiveView()&&!powerMenuOpen&&!powerBusy&&pendingPower<0&&!consoleReading&&!Serial.available()&&millis()-lastUserInput>=uint32_t(autoScreenOffSeconds)*1000){wakeBrightness=instance.getBrightness();if(!wakeBrightness)wakeBrightness=screenBrightness;instance.setBrightness(0);screenOff=true;screenOffSince=millis();applyKeyboardLighting();Serial.println("POWER_AUTO_SCREEN off=1");}
    boostActiveCpu();
    if(screenOff&&idleSleepEnabled&&!powerBusy&&pendingPower<0&&millis()-screenOffSince>=60000&&!idleBusyMask()&&!usbStandbyPresent()&&digitalRead(0)==HIGH) {
        idleSleepRequested=true;idleResumePage=page;pendingPower=1;
        Serial.println("POWER_IDLE_SLEEP idle_ms=60000");
    }
}
