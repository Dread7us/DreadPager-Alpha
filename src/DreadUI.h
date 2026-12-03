#pragma once
#include <stdarg.h>

// Original DreadPager layout, inspired by the Pineapple Pager's compact field UI.
namespace DreadUI {
constexpr uint32_t BG=DREAD_BACKGROUND, PANEL=DREAD_PANEL, LINE=0x29313B;
constexpr uint32_t AMBER=DREAD_ACCENT, WHITE=0xEDF1F5, MUTED=0x91A0AF, GREEN=0x67D9A4;
lv_obj_t *nav[9], *navText[9], *mode, *batteryText, *batteryFill, *uptime, *headerClock, *headerDate;
lv_obj_t *cards[4], *values[4], *details[4], *notice;
lv_obj_t *contentPanel, *summary, *rows[5], *rowName[5], *rowMetric[5];
lv_obj_t *settingRows[5], *settingNames[5], *settingValues[5], *navigationHint;
const char *names[]={"Overview","Wi-Fi","Bluetooth","GPS","LoRa","NFC","Storage","Settings","Spectrum"};
const char *titles[]={"SYSTEM OVERVIEW","WI-FI SURVEY","BLUETOOTH SURVEY","GPS POSITION","LoRa DIAGNOSTICS","NFC READER","SESSION LOGGING","DEVICE SETTINGS","SPECTRUM"};

void labelText(lv_obj_t *object,const char *value){const char *text=value?value:"";if(strcmp(lv_label_get_text(object),text)==0)return;if(object==heading){lv_point_t measured;lv_text_get_size(&measured,text,&lv_font_montserrat_18,0,0,32767,LV_TEXT_FLAG_NONE);const lv_font_t *font=measured.x>253?&lv_font_montserrat_14:&lv_font_montserrat_18;lv_obj_set_style_text_font(object,font,0);lv_obj_set_height(object,font->line_height);}lv_label_set_text(object,text);}
void labelFormat(lv_obj_t *object,const char *format,...){char b[192];va_list args;va_start(args,format);int count=vsnprintf(b,sizeof(b),format,args);va_end(args);if(count<0)return;if(count<int(sizeof(b)))labelText(object,b);else{char *large=(char*)malloc(count+1);if(!large)return;va_start(args,format);vsnprintf(large,count+1,format,args);va_end(args);labelText(object,large);free(large);}}
lv_obj_t *box(lv_obj_t *parent,int x,int y,int w,int h,uint32_t color,int radius=5) {
    auto o=lv_obj_create(parent); lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y); lv_obj_set_size(o,w,h);
    lv_obj_set_style_bg_color(o,lv_color_hex(color),0); lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
    lv_obj_set_style_radius(o,radius,0); lv_obj_set_style_border_width(o,1,0);
    lv_obj_set_style_border_color(o,lv_color_hex(LINE),0);
    if(w<=2 || h<=2) lv_obj_set_style_border_width(o,0,0);
    lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE); return o;
}
// Single-line by default: fixed font line height makes DOT truncate rather than wrap.
// Detail panels explicitly opt into WRAP and provide their own bounded height.
lv_obj_t *label(lv_obj_t *parent,int x,int y,int w,const char *text,uint32_t color,const lv_font_t *font) {
    auto o=lv_label_create(parent); lv_obj_remove_style_all(o);
    lv_obj_set_pos(o,x,y); lv_obj_set_size(o,w,font->line_height);
    lv_obj_set_style_text_color(o,lv_color_hex(color),0); lv_obj_set_style_text_font(o,font,0);
    lv_label_set_long_mode(o,LV_LABEL_LONG_DOT); labelText(o,text); return o;
}
#include "RadioUI.h"
#include "SpectrumUI.h"
#include "PowerUI.h"
#include "DeviceUI.h"
#include "SpaceUI.h"
#include "DisplaySettingsUI.h"
#include "DiscoveryUI.h"
void create() {
    auto root=lv_screen_active(); lv_obj_remove_style_all(root);
    lv_obj_set_style_bg_color(root,lv_color_hex(BG),0); lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
    lv_obj_set_style_text_color(root,lv_color_hex(WHITE),0); lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
    box(root,0,0,480,30,PANEL,0);
    box(root,0,29,480,2,AMBER,0);
    label(root,10,2,114,DREAD_BRAND,AMBER,&lv_font_montserrat_14);
    label(root,132,5,104,"ALPHA / " DREAD_VERSION "",MUTED,&lv_font_montserrat_10);
    label(root,132,19,104,"US 915 MHz",GREEN,&lv_font_montserrat_10);
    uptime=label(root,10,19,114,"UP 00:00",MUTED,&lv_font_montserrat_10);
    headerClock=label(root,244,2,135,"Set clock",WHITE,&lv_font_montserrat_14);
    headerDate=label(root,244,19,139,"Clock not set",MUTED,&lv_font_montserrat_10);
    batteryText=label(root,387,8,54,"--%",WHITE,&lv_font_montserrat_12);
    lv_obj_set_style_text_align(batteryText,LV_TEXT_ALIGN_RIGHT,0);
    auto battery=box(root,450,9,22,12,BG,2);
    lv_obj_set_style_border_color(battery,lv_color_hex(MUTED),0);
    batteryFill=box(battery,3,3,14,4,GREEN,0); lv_obj_set_style_border_width(batteryFill,0,0);
    box(root,473,13,2,4,MUTED,0);
    box(root,119,37,1,153,LINE,0);
    for(int i=0;i<PAGE_COUNT;i++) {
        nav[i]=box(root,6,37+i*17,107,16,BG,3);
        lv_obj_set_style_border_width(nav[i],0,0);
        char text[32]; snprintf(text,sizeof(text),"%d  %s",i+1,names[i]);
        navText[i]=label(nav[i],7,2,96,text,MUTED,&lv_font_montserrat_12);
    }
    heading=label(root,132,40,253,titles[0],WHITE,&lv_font_montserrat_18);
    mode=label(root,389,44,81,"READY",GREEN,&lv_font_montserrat_10);
    lv_obj_set_style_text_align(mode,LV_TEXT_ALIGN_RIGHT,0);
    contentPanel=box(root,126,66,348,129,PANEL,5);
    body=label(root,134,74,332,"",WHITE,&lv_font_montserrat_14);
    lv_label_set_long_mode(body,LV_LABEL_LONG_WRAP); lv_obj_set_height(body,120);
    lv_obj_set_style_text_line_space(body,3,0);
    summary=label(root,136,74,326,"",AMBER,&lv_font_montserrat_12);
    for(int i=0;i<5;i++) {
        rows[i]=box(root,132,91+i*20,336,19,i%2?PANEL:0x1D252F,2);
        lv_obj_set_style_border_width(rows[i],0,0);
        rowName[i]=label(rows[i],5,2,216,"",WHITE,&lv_font_montserrat_12);
        rowMetric[i]=label(rows[i],220,4,109,"",MUTED,&lv_font_montserrat_10);
        lv_obj_set_style_text_align(rowMetric[i],LV_TEXT_ALIGN_RIGHT,0);
    }
    const char *captions[]={"BATTERY","GPS FIX","LoRa RADIO","MICROSD"};
    for(int i=0;i<4;i++) {
        cards[i]=box(root,132+(i%2)*172,68+(i/2)*59,162,54,PANEL,5);
        label(cards[i],9,6,144,captions[i],MUTED,&lv_font_montserrat_10);
        values[i]=label(cards[i],9,19,144,"--",WHITE,&lv_font_montserrat_22);
        details[i]=label(cards[i],9,42,144,"",MUTED,&lv_font_montserrat_10);
    }
    const char *settingLabels[]={"Haptic alerts","Low battery alert","Reverse thumbwheel","Keyboard light","Idle sleep","Power options","Device tools","Screen brightness","Survey alerts","Auto screen off","Context hints","Units / date & time","Back to modules"};
    for(int i=0;i<5;i++) {
        settingRows[i]=box(root,132,71+i*23,336,21,0x1D252F,3);
        lv_obj_set_style_border_width(settingRows[i],0,0);
        settingNames[i]=label(settingRows[i],7,3,214,settingLabels[i],WHITE,&lv_font_montserrat_12);
        settingValues[i]=label(settingRows[i],222,3,106,"",GREEN,&lv_font_montserrat_12);
        lv_obj_set_style_text_align(settingValues[i],LV_TEXT_ALIGN_RIGHT,0);
    }
    createRadioTools(root);
    notice=label(root,132,187,337,"",MUTED,&lv_font_montserrat_10);
    box(root,0,201,480,21,PANEL,0);
    navigationHint=label(root,9,207,230,"WHEEL / J K  Navigate     1-9  Jump",MUTED,&lv_font_montserrat_10);
    footer=label(root,244,207,226,"",AMBER,&lv_font_montserrat_10);
    lv_obj_set_style_text_align(footer,LV_TEXT_ALIGN_RIGHT,0);
    createSpectrumUI(root);createGpsUI(root);
    createSpaceUI(root);createPowerUI(root);
}
void render(const String &text) {
    hideGpsUI();hideSpaceUI();
    float raw=instance.getBatteryPercent();bool batteryValid=(hardware&HW_GAUGE_ONLINE)&&isfinite(raw)&&raw>=0&&raw<=100;int percent=batteryValid?(int)raw:0;
    if(batteryValid)labelFormat(batteryText,"%d%%",percent);else labelText(batteryText,"--%");
    lv_obj_set_width(batteryFill,max(1,14*percent/100));
    lv_obj_set_style_bg_color(batteryFill,lv_color_hex(percent>batteryLimit?GREEN:AMBER),0);
    int64_t clockNow=displayEpoch();labelText(headerClock,displayTime(clockNow).c_str());labelText(headerDate,(displayDate(clockNow)+(clockNow?" "+displayZone(clockNow):String(""))).c_str());
    labelFormat(uptime,"UP %02lu:%02lu",(unsigned long)(millis()/3600000),(unsigned long)(millis()/60000%60));
    for(int i=0;i<PAGE_COUNT;i++) {
        lv_obj_set_style_bg_color(nav[i],lv_color_hex(i==page?AMBER:BG),0);
        lv_obj_set_style_text_color(navText[i],lv_color_hex(i==page?BG:MUTED),0);
    }
    labelText(heading,titles[page]); labelText(body,text.c_str());
    bool overview=page==0;
    bool table=false;
    if(overview) lv_obj_add_flag(contentPanel,LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(contentPanel,LV_OBJ_FLAG_HIDDEN);
    if(table) {
        lv_obj_remove_flag(summary,LV_OBJ_FLAG_HIDDEN);
        int count=page==1?wifiCount:bleCount;
        labelFormat(summary,"%d %s / SHOWING %d",count,page==1?"NETWORKS":"ADVERTISERS",min(count,5));
        for(int i=0;i<5;i++) {
            if(i<count) {
                lv_obj_remove_flag(rows[i],LV_OBJ_FLAG_HIDDEN);
                labelText(rowName[i],(page==1?wifiNames[i]:bleNames[i]).c_str());
                labelText(rowMetric[i],(page==1?wifiMetrics[i]:bleMetrics[i]).c_str());
            } else lv_obj_add_flag(rows[i],LV_OBJ_FLAG_HIDDEN);
        }
    } else {
        lv_obj_add_flag(summary,LV_OBJ_FLAG_HIDDEN);
        for(auto row:rows) lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
    }
    for(auto card:cards) { if(overview) lv_obj_remove_flag(card,LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(card,LV_OBJ_FLAG_HIDDEN); }
    if(overview||table||page==7) lv_obj_add_flag(body,LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(body,LV_OBJ_FLAG_HIDDEN);
    const char *settingLabels[]={"Haptic alerts","Low battery alert","Reverse thumbwheel","Keyboard light","Idle sleep","Power options","Device tools","Screen brightness","Survey alerts","Auto screen off","Context hints","Units / date & time","Back to modules"};
    String settingTexts[]={alerts?"Enabled":"Muted",settingsEditing&&selectedSetting==1?"< "+String(batteryLimit)+"% >":String(batteryLimit)+"%",wheelReverse?"On":"Off",keyboardLightMode==0?"Auto 15s":keyboardLightMode==1?"On with screen":"Off",idleSleepEnabled?(usbStandbyPresent()?"Battery only":"After 60s"):"Disabled","> Open","> Open",String(screenBrightness)+" /16",surveyAlerts?"On":"Off",autoScreenOffSeconds?String(autoScreenOffSeconds)+"s":"Off",contextHintsEnabled?"On":"Off","> Open","< Back"};
    static_assert(sizeof(settingTexts)/sizeof(settingTexts[0])==SETTINGS_COUNT,"Settings help and controls must stay aligned");
    int settingsStart=settingsFocus?max(0,min(selectedSetting-2,SETTINGS_COUNT-5)):0;
    for(int row=0;row<5;row++) {
        if(page==7) {
            int i=settingsStart+row;
            lv_obj_remove_flag(settingRows[row],LV_OBJ_FLAG_HIDDEN);
            bool focused=settingsFocus&&selectedSetting==i;
            labelText(settingNames[row],settingLabels[i]);labelText(settingValues[row],settingTexts[i].c_str());
            lv_obj_set_style_bg_color(settingRows[row],lv_color_hex(focused?AMBER:0x1D252F),0);
            lv_obj_set_style_text_color(settingNames[row],lv_color_hex(focused?BG:WHITE),0);
            lv_obj_set_style_text_color(settingValues[row],lv_color_hex(focused?BG:(i>=5?MUTED:GREEN)),0);
        } else lv_obj_add_flag(settingRows[row],LV_OBJ_FLAG_HIDDEN);
    }
    if(overview) {
        if(batteryValid)labelFormat(values[0],"%d%%",percent);else labelText(values[0],"--%");
        auto charge=instance.getChargeStatus();
        labelText(details[0],!gaugeCapacityOK?"GAUGE NEEDS SETUP":charge.chargeDone?"CHARGE COMPLETE":charge.charging?"CHARGING":charge.vbusPresent?"USB / NOT CHARGING":"ON BATTERY");
        bool fresh=instance.gps.location.isValid() && instance.gps.location.age()<10000;
        labelText(values[1],fresh?"LOCKED":"NO FIX");
        lv_obj_set_style_text_color(values[1],lv_color_hex(fresh?GREEN:AMBER),0);
        labelFormat(details[1],"%lu SATELLITES",(unsigned long)instance.gps.satellites.value());
        labelText(values[2],(String(loraFrequency/1000.0f,1)+" MHz").c_str());
        labelText(details[2],(hardware&HW_RADIO_ONLINE)?(receiving?"SX1262 / RX LIVE":"SX1262 / READY"):"RADIO UNAVAILABLE");
        labelText(values[3],sdReady?"READY":"NO CARD");
        lv_obj_set_style_text_color(values[3],lv_color_hex(sdReady?GREEN:AMBER),0);
        labelText(details[3],fileShareActive?"FILE SHARING AP":recon.recording?"RECORDING PCAP":gpsTracking?"GPS TRACK ACTIVE":logging?"RECORDING SESSION":"LOGGING OFF");
        if(fileShareActive)labelText(notice,"FILE SHARING ACTIVE / Device tools > Jobs");
        else if(autoSurveySeconds)labelFormat(notice,"AUTO SURVEY %ds / Device tools > Jobs",autoSurveySeconds);
        else if(gpsTracking)labelFormat(notice,"GPS TRACK / %lu points / Device tools > Jobs",(unsigned long)gpsTrackPoints);
        else labelFormat(notice,"%s  /  %s",(hardware&HW_KEYBOARD_ONLINE)?"KEYBOARD ONLINE":"KEYBOARD OFFLINE",alerts?"ALERTS ENABLED":"ALERTS MUTED");
    } else labelText(notice,page==7?"12 settings / scroll for more / auto-save":"");
    lv_obj_set_pos(notice,132,187);
    if(page==7&&settingsFocus&&contextHintsEnabled)labelText(notice,dreadhelp::hint(dreadhelp::Section::Settings,selectedSetting));
    labelText(navigationHint,page==7&&settingsFocus?(settingsEditing?"WHEEL  Adjust value":"WHEEL  Select setting"):"WHEEL / J K  Navigate     1-9  Jump");
    const char *state="READY",*action="PRESS  Device tools";
    uint32_t color=GREEN;
    switch(page) {
    case 1: state=WiFi.scanComplete()==WIFI_SCAN_RUNNING?"SCANNING":"PASSIVE"; action=WiFi.scanComplete()==WIFI_SCAN_RUNNING?"Passive survey in progress":"ENTER  Start Wi-Fi survey"; break;
    case 2: state=NimBLEDevice::getScan()->isScanning()?"SCANNING":"PASSIVE"; action=NimBLEDevice::getScan()->isScanning()?"Passive survey in progress":"ENTER  Scan BLE / 5 seconds"; break;
    case 3: state=instance.gps.location.isValid()&&instance.gps.location.age()<10000?"LIVE":"WAITING"; action="PRESS  GPS tools / track"; break;
    case 4: state=receiving?"RX LIVE":"STANDBY"; action="PRESS  LoRa RX tools"; break;
    case 5: state=nfc.isRunning()?"POLLING":"STANDBY"; action="PRESS  NFC reader tools"; break;
    case 6: state=logging?"REC":"IDLE"; action="PRESS  Storage / file tools"; break;
    case 7: state=settingsFocus?(settingsEditing?"ADJUST":"SELECT"):"READY"; action=settingsFocus?(settingsEditing?"PRESS  Done":"PRESS  Change / Select"):"PRESS  Enter settings"; break;
    }
    if(page==4 && !(hardware&HW_RADIO_ONLINE)) { state="OFFLINE"; color=AMBER; }
    if(page==5 && !(hardware&HW_NFC_ONLINE)) { state="OFFLINE"; color=AMBER; }
    if(page==6 && !sdReady) { state="NO CARD"; action="Insert microSD / restart"; color=AMBER; }
    if(page==3 && !instance.gps.location.isValid()) color=AMBER;
    labelText(mode,state); lv_obj_set_style_text_color(mode,lv_color_hex(color),0);
    labelText(footer,action);
    renderRadioTools();
    renderSpectrumUI();
    renderDeviceTools();renderSpaceUI();renderDisplaySettings();
    renderDiscovery();renderPowerUI();
}
} // namespace DreadUI
