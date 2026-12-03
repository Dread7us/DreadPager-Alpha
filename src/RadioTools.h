#pragma once
#include "DreadRecon.h"
#include <IBeacon.h>
void openPowerMenu();
void printPowerStatus();
void runPowerSleepTest();
void ageIdleForTest();
bool handleSpectrumConsole(const String &line);
void goBack();
bool spectrumIsRunning();

enum WifiToolView { WIFI_TOOLS, WIFI_TARGETS, WIFI_PACKETS, WIFI_CLIENTS, WIFI_CLIENT_DETAIL };
WifiToolView wifiView=WIFI_TOOLS;
bool wifiFocus=false,bleFocus=false,bleDetail=false;
int wifiTool=0,wifiAPCursor=0,wifiClientCursor=0,bleCursor=1;
bool wifiSSIDFilter=false;
bool visibleApMatch(int i){return !wifiSSIDFilter||(recon.targetSSID.length()?recon.aps[i].ssid==recon.targetSSID:recon.aps[i].bssid.equalsIgnoreCase(recon.targetBSSID));}
int visibleApCount(){int n=0;for(int i=0;i<recon.apCount;i++)if(visibleApMatch(i))++n;return n;}
int visibleApIndex(int logical){for(int i=0;i<recon.apCount;i++)if(visibleApMatch(i)&&logical--==0)return i;return recon.apCount;}
char consoleLine[128];size_t consoleLength=0;bool consoleReading=false;

void clearToolFocus() { if(bleLabActive)bleLabStop("Left Bluetooth module");bleLabFocus=false;bleLabConfirm=false;wifiFocus=false;bleFocus=false;bleDetail=false;wifiView=WIFI_TOOLS; }
void startBleSurvey() {
    if(discoveryBusy()||spaceNetworkBusy()||bleLabActive||fileShareActive||recon.running||recon.scanActive||spectrumIsRunning()) { bleText="Stop Wi-Fi / file sharing before BLE survey.";return; }
    auto scan=NimBLEDevice::getScan();
    if(scan->isScanning()) return;
    scan->clearResults();scan->setActiveScan(false);scan->setMaxResults(50);
    bool ok=scan->start(5000,false);
    bleText=ok?"Passive BLE survey running...":"BLE survey could not start";
    bleCount=ok?-2:-1;bleFocus=false;bleDetail=false;
}
bool navigateRadioTools(int delta) {
    if(page==1&&wifiFocus) {
        if(wifiView==WIFI_TOOLS) wifiTool=(wifiTool+delta+11)%11;
        else if(wifiView==WIFI_TARGETS) wifiAPCursor=(wifiAPCursor+delta+visibleApCount()+1)%(visibleApCount()+1);
        else if(wifiView==WIFI_CLIENTS) wifiClientCursor=(wifiClientCursor+delta+recon.stationCount+1)%(recon.stationCount+1);
        lastPaint=0;return true;
    }
    if(page==2&&bleLabFocus){if(!bleLabActive){bleLabConfirm=false;bleLabRow=(bleLabRow+delta+5)%5;}lastPaint=0;return true;}
    if(page==2&&bleFocus) {
        if(bleDetail)bleDetailOffset=constrain(bleDetailOffset+delta,0,32);
        else bleCursor=(bleCursor+delta+max(0,bleCount)+4)%(max(0,bleCount)+4);
        lastPaint=0;return true;
    }
    return false;
}
bool activateRadioTools() {
    if(page==1) {
        if(!wifiFocus) { wifiFocus=true;wifiView=WIFI_TOOLS;wifiTool=0; }
        else if(wifiView==WIFI_TOOLS) {
            if(discoveryBusy()||spaceNetworkBusy()||bleLabActive){recon.message="Stop BLE advertising first";return true;}
            if(NimBLEDevice::getScan()->isScanning()&&(wifiTool==0||(wifiTool==1&&!recon.apCount))){recon.message="Wait for BLE survey completion";return true;}
            if(fileShareActive&&(wifiTool==0||wifiTool==1||wifiTool==2||wifiTool==4)){recon.message="Stop file sharing before Wi-Fi tools";return true;}
            if(wifiTool==0) { recon.scan();wifiView=WIFI_TARGETS;wifiAPCursor=0; }
            else if(wifiTool==1) { if(!recon.apCount) recon.scan();wifiView=WIFI_TARGETS;wifiAPCursor=0; }
            else if(wifiTool==2) {
                if(recon.running) recon.stop();
                else if(NimBLEDevice::getScan()->isScanning()) recon.message="Wait for the BLE survey to finish";
                else if(recon.start(false,sdReady)) wifiView=WIFI_PACKETS;
            }
            else if(wifiTool==3) { wifiView=WIFI_CLIENTS;wifiClientCursor=0; }
            else if(wifiTool==4) {
                if(recon.recording) recon.stop();
                else if(NimBLEDevice::getScan()->isScanning()) recon.message="Wait for the BLE survey to finish";
                else if(recon.start(true,sdReady)) wifiView=WIFI_PACKETS;
            }
            else if(wifiTool==5){recon.message=recon.validateCapture()?"PCAP validation passed":"Stop capture / select recorded file first";}
            else if(wifiTool==6){handleDeviceCommand("survey-export");recon.message=deviceMessage;}
            else if(wifiTool==7){if(!recon.targetBSSID.length())recon.message="Select target before enabling filter";else{wifiSSIDFilter=!wifiSSIDFilter;settings.putBool("wifi_filter",wifiSSIDFilter);wifiAPCursor=0;recon.message=wifiSSIDFilter?"Filter: "+recon.targetSSID:"Filter: all access points";}}
            else if(wifiTool==8){cycleAutoSurvey();recon.message=deviceMessage;}
            else if(wifiTool==9)openDiscovery();
            else { wifiFocus=false; }
        } else if(wifiView==WIFI_TARGETS) {
            if(recon.scanActive||wifiAPCursor==visibleApCount()) wifiView=WIFI_TOOLS;
            else if(recon.selectTarget(visibleApIndex(wifiAPCursor))) { wifiView=WIFI_TOOLS;wifiTool=2; }
        } else if(wifiView==WIFI_PACKETS) { recon.stop();wifiView=WIFI_TOOLS; }
        else if(wifiView==WIFI_CLIENTS) {
            if(wifiClientCursor==recon.stationCount) wifiView=WIFI_TOOLS;
            else wifiView=WIFI_CLIENT_DETAIL;
        } else wifiView=WIFI_CLIENTS;
        lastPaint=0;return true;
    }
    if(page==2) {
        if(NimBLEDevice::getScan()->isScanning())return true;
        if(bleLabFocus){bleLabSelect();return true;}
        if(!bleFocus) {
            if(bleCount>=0) { bleFocus=true;bleDetail=false;bleCursor=bleCount?2:0; }
            else {bleCount=0;bleFocus=true;bleCursor=0;bleDetail=false;}
        } else if(bleDetail) bleDetail=false;
        else if(bleCursor==0) startBleSurvey();
        else if(bleCursor==1){bleLabFocus=true;bleLabRow=0;bleLabConfirm=false;}
        else if(bleCursor==max(0,bleCount)+2) openDiscovery();
        else if(bleCursor==max(0,bleCount)+3) bleFocus=false;
        else {bleDetail=true;bleDetailOffset=0;}
        lastPaint=0;return true;
    }
    return false;
}
int batteryRegister(uint8_t address,uint8_t reg,int count=1) {
    Wire.beginTransmission(address);Wire.write(reg);if(Wire.endTransmission(false)!=0)return -1;
    if(Wire.requestFrom(address,(uint8_t)count)!=count)return -1;
    int value=Wire.read();if(count==2)value|=Wire.read()<<8;return value;
}
void printBatteryDiagnostics() {
    bool refreshed=instance.gauge.refresh();LilyGoPowerSnapshot p;instance.readPowerSnapshot(p);
    auto c=instance.getChargeStatus();
    Serial.printf("BATTERY ms=%lu refresh=%d percent=%.1f mv=%.0f ma=%.0f temp_c=%.1f remaining_mah=%.0f full_mah=%.0f design_mah=%.0f\n",(unsigned long)millis(),refreshed,p.batteryPercent.value,p.batteryMv.value,p.batteryMa.value,p.temperatureC.value,p.remainingCapacityMah.value,p.fullChargeCapacityMah.value,p.designCapacityMah.value);
    Serial.printf("CHARGER online=%d usb=%d charging=%d done=%d fault=%lu state=%d target_mv=%u limit_ma=%u\n",c.online,c.vbusPresent,c.charging&&!c.chargeDone,c.chargeDone,(unsigned long)c.faultCode,(int)c.chargingStatus,instance.pmic.charger().getChargeVoltage(),instance.pmic.charger().getFastChargeCurrent());
    Serial.printf("GAUGE_RAW soc=%d mv=%d current_raw=%d status=%d operation=%d\n",batteryRegister(0x55,0x2c,2),batteryRegister(0x55,0x08,2),batteryRegister(0x55,0x0c,2),batteryRegister(0x55,0x0a,2),batteryRegister(0x55,0x3a,2));
    Serial.print("CHARGER_REGS");for(int r=0;r<=0x14;r++)Serial.printf(" %02x=%02x",r,batteryRegister(0x6b,r));Serial.println();
}
// TI BQ27220 RAM-only capacity update. No OTP/ROM programming or charger writes.
bool gaugeWrite(uint8_t reg,const uint8_t *data,size_t size) {
    Wire.beginTransmission(0x55);Wire.write(reg);Wire.write(data,size);bool ok=Wire.endTransmission()==0;delay(2);return ok;
}
bool gaugeRead(uint8_t reg,uint8_t *data,size_t size) {
    Wire.beginTransmission(0x55);Wire.write(reg);if(Wire.endTransmission(false)!=0)return false;
    if(Wire.requestFrom((uint8_t)0x55,(uint8_t)size)!=size)return false;
    for(size_t i=0;i<size;i++)data[i]=Wire.read();delay(2);return true;
}
bool gaugeCommand(uint16_t cmd){uint8_t data[]={uint8_t(cmd),uint8_t(cmd>>8)};return gaugeWrite(0,data,2);}
int gaugeWord(uint8_t reg){uint8_t b[2];return gaugeRead(reg,b,2)?b[0]|b[1]<<8:-1;}
bool gaugeSelect(uint16_t address){uint8_t b[]={uint8_t(address),uint8_t(address>>8)};bool ok=gaugeWrite(0x3e,b,2);delay(20);return ok;}
bool gaugeFullAccess() {
    int op=gaugeWord(0x3a);if(op<0)return false;
    if(((op>>1)&3)==3) {gaugeCommand(0x0414);gaugeCommand(0x3672);delay(100);op=gaugeWord(0x3a);if(((op>>1)&3)==3){gaugeCommand(0x8000);gaugeCommand(0x8000);delay(100);}}
    op=gaugeWord(0x3a);if(op<0||((op>>1)&3)==3)return false;
    if(((op>>1)&3)!=1){gaugeCommand(0xffff);gaugeCommand(0xffff);delay(100);}
    op=gaugeWord(0x3a);return op>=0&&((op>>1)&3)==1;
}
bool gaugeRamRead(uint16_t address,uint8_t *data,uint8_t size) {
    return size<=32&&gaugeSelect(address)&&gaugeRead(0x40,data,size);
}
int gaugeRamCapacity(uint16_t address){uint8_t b[2];return gaugeRamRead(address,b,2)?b[0]<<8|b[1]:-1;}
void gaugeBackup() {
    uint32_t clock=Wire.getClock();Wire.setClock(100000);int original=gaugeWord(0x3a);
    Serial.printf("GAUGE_BACKUP operation=%d design=%d full=%d remaining=%d soc=%d\n",original,gaugeWord(0x3c),gaugeWord(0x12),gaugeWord(0x10),gaugeWord(0x2c));
    if(gaugeFullAccess()) {
        for(int address=0x91b0;address<0x9300;address+=16){uint8_t b[16];bool ok=gaugeRamRead(address,b,16);Serial.printf("GAUGE_RAM address=%04x ok=%d data=",address,ok);if(ok)for(auto v:b)Serial.printf("%02x",v);Serial.println();}
    } else Serial.println("GAUGE_BACKUP access_failed");
    Wire.setClock(clock);
}
bool gaugeCapacityWrite(uint16_t address,uint16_t capacity) {
    uint8_t b[]={uint8_t(capacity>>8),uint8_t(capacity)};
    if(!gaugeSelect(address)||!gaugeWrite(0x40,b,2))return false;
    uint8_t commit[]={uint8_t(255-((uint8_t(address)+uint8_t(address>>8)+b[0]+b[1])&255)),6};
    if(!gaugeWrite(0x60,commit,2))return false;
    delay(100);return gaugeRamCapacity(address)==capacity;
}
bool gaugeUpdateCapacity(uint16_t capacity,bool remember=true) {
    if(!(hardware&HW_GAUGE_ONLINE)||(capacity!=1500&&capacity!=3000))return false;
    uint32_t clock=Wire.getClock();Wire.setClock(100000);
    int original=gaugeWord(0x3a);bool entered=false,requested=false,ok=gaugeFullAccess();
    uint8_t before[6];if(ok)ok=gaugeRamRead(0x929b,before,6);
    if(ok){Serial.print("GAUGE_BEFORE_929b ");for(auto v:before)Serial.printf("%02x",v);Serial.println();ok=gaugeCommand(0x0090);requested=ok;}
    // TI specifies a minimum two-second wait; allow five seconds for transition.
    if(ok){delay(2100);for(int i=0;i<15;i++){int op=gaugeWord(0x3a);if(op>=0&&(op&0x400)){entered=true;break;}delay(200);}ok=entered;}
    if(ok)ok=gaugeCapacityWrite(0x929d,capacity)&&gaugeCapacityWrite(0x929f,capacity);
    if(entered&&!ok){gaugeCapacityWrite(0x929d,uint16_t(before[2])<<8|before[3]);gaugeCapacityWrite(0x929f,uint16_t(before[4])<<8|before[5]);}
    if(requested){bool exited=gaugeCommand(0x0091);delay(2100);int op=gaugeWord(0x3a);ok=ok&&exited&&op>=0&&!(op&0x400);}
    if(original>=0&&((original>>1)&3)==3)gaugeCommand(0x0030);
    delay(1000);instance.gauge.refresh();
    int design=gaugeWord(0x3c),full=gaugeWord(0x12);
    ok=ok&&design==capacity&&full==capacity;gaugeCapacityOK=design==1500;
    Wire.setClock(clock);
    if(ok&&remember)settings.putBool("gauge_1500",capacity==1500);
    Serial.printf("GAUGE_CAPACITY ok=%d requested=%u design=%d full=%d soc=%u operation=%u\n",ok,capacity,design,full,instance.gauge.getStateOfCharge(),(unsigned)gaugeWord(0x3a));
    return ok;
}
void gaugeEnsureCapacity() {
    if(settings.getBool("gauge_1500",false)&&(hardware&HW_GAUGE_ONLINE)) {
        instance.gauge.refresh();
        if(instance.gauge.getDesignCapacity()!=1500)gaugeUpdateCapacity(1500,false);
    }
}
void runConsoleLine(const String &line) {
    if(discoveryConsole(line))return;
    if(spaceConsole(line))return;
    if(bleLabCommand(line))return;
    if(handleDeviceCommand(line))return;
    if((discoveryBusy()||spaceNetworkBusy()||bleLabActive)&&(line=="scan"||line=="monitor"||line=="pcap-start"||line.startsWith("gauge-capacity "))){Serial.println("RADIO_BUSY ble_tx");return;}
    if((line=="scan"||line=="monitor"||line=="pcap-start")&&NimBLEDevice::getScan()->isScanning()){Serial.println("RADIO_BUSY ble_scan");return;}
    if(fileShareActive&&(line=="scan"||line=="monitor"||line=="pcap-start")){Serial.println("RADIO_BUSY file_sharing");return;}
    if(line.startsWith("gauge-capacity ")&&(spectrumIsRunning()||recon.running||recon.scanActive||fileShareActive||receiving||nfc.isRunning()||NimBLEDevice::getScan()->isScanning())){Serial.println("GAUGE_CAPACITY busy");return;}
    if(line=="gauge-backup"){gaugeBackup();return;}
    if(line=="gauge-capacity 1500"){gaugeUpdateCapacity(1500);return;}
    if(line=="gauge-capacity 3000"){gaugeUpdateCapacity(3000);return;}
    if(line=="battery"){printBatteryDiagnostics();return;}
    if(line=="battery-adc"){instance.pmic.adc().startConversion();delay(1100);printBatteryDiagnostics();return;}
    if(handleSpectrumConsole(line)) return;
    if(line=="back") {goBack();return;}
    if(spectrumIsRunning()&&(line=="scan"||line=="monitor"||line=="pcap-start")) {Serial.println("RADIO_BUSY spectrum");return;}
    if(line=="power-menu") openPowerMenu();
    else if(line=="power-status") printPowerStatus();
    else if(line=="power-test") runPowerSleepTest();
    else if(line=="idle-test") ageIdleForTest();
    else if(line=="scan") recon.scan();
    else if(line=="aps") recon.dumpAPs();
    else if(line.startsWith("target ")) {
        const char *text=line.c_str()+7;char *end=nullptr;long index=strtol(text,&end,10);
        if(text==end||*end||index<0||index>=recon.apCount||!recon.selectTarget(index)) Serial.println("TARGET_ERROR");
    } else if(line.startsWith("target-ssid ")) {
        String name=line.substring(12);int index=-1,matches=0;
        for(int i=0;i<recon.apCount;i++) if(recon.aps[i].ssid==name) {index=i;++matches;}
        if(matches==1) recon.selectTarget(index);else Serial.printf("TARGET_MATCHES count=%d; select AP index explicitly\n",matches);
    } else if(line=="monitor") recon.start(false,sdReady);
    else if(line=="pcap-start") recon.start(true,sdReady);
    else if(line=="stop") recon.stop();
    else if(line=="recon"||line=="clients") recon.printStatus();
    else if(line=="pcap-check") recon.validateCapture();
    else if(line=="pcap-export") recon.exportCapture();
    else if(line=="selftest") recon.selfTest();
    else Serial.println("CONSOLE_ERROR unknown command");
    lastPaint=0;
}
bool consumeConsole(char command) {
    if(!consoleReading) {
        if(command!=':') return false;
        consoleReading=true;consoleLength=0;return true;
    }
    if(command=='\r') return true;
    if(command=='\n') {
        consoleLine[consoleLength]=0;consoleReading=false;runConsoleLine(String(consoleLine));return true;
    }
    if(consoleLength+1>=sizeof(consoleLine)) {consoleReading=false;consoleLength=0;Serial.println("CONSOLE_ERROR line too long");return true;}
    consoleLine[consoleLength++]=command;return true;
}
