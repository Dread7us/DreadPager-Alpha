#pragma once
// Included inside DreadUI; uses the same palette, typography and list widgets.
lv_obj_t *toolRows[6],*toolNames[6],*toolValues[6];
void createRadioTools(lv_obj_t *root) {
    for(int i=0;i<6;i++) {
        toolRows[i]=box(root,132,71+i*19,336,18,0x1D252F,2);
        lv_obj_set_style_border_width(toolRows[i],0,0);
        toolNames[i]=label(toolRows[i],5,2,218,"",WHITE,&lv_font_montserrat_12);
        toolValues[i]=label(toolRows[i],223,4,106,"",GREEN,&lv_font_montserrat_10);
        lv_obj_set_style_text_align(toolValues[i],LV_TEXT_ALIGN_RIGHT,0);
    }
}
void radioRow(int row,const String &name,const String &metric,bool focus) {
    lv_obj_remove_flag(rows[row],LV_OBJ_FLAG_HIDDEN);
    labelText(rowName[row],name.c_str());labelText(rowMetric[row],metric.c_str());
    lv_obj_set_style_bg_color(rows[row],lv_color_hex(focus?AMBER:(row%2?PANEL:0x1D252F)),0);
    lv_obj_set_style_text_color(rowName[row],lv_color_hex(focus?BG:WHITE),0);
    lv_obj_set_style_text_color(rowMetric[row],lv_color_hex(focus?BG:MUTED),0);
}
void radioBody(const String &text) {
    lv_obj_remove_flag(body,LV_OBJ_FLAG_HIDDEN);labelText(body,text.c_str());
}
void renderRadioTools() {
    for(auto row:toolRows) lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
    if(page!=1&&page!=2) return;
    lv_obj_add_flag(body,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(summary,LV_OBJ_FLAG_HIDDEN);
    for(auto row:rows) lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
    if(page==1) {
        labelText(heading,"WI-FI TOOLKIT");
        labelText(mode,recon.recording?"REC":recon.running?"RX LIVE":recon.scanActive?"SCANNING":"PASSIVE");
        labelText(notice,recon.message.c_str());
        labelText(navigationHint,wifiFocus?"WHEEL  Select tool / item":"WHEEL / J K  Navigate     1-9  Jump");
        labelText(footer,wifiFocus?"PRESS  Select / Run":"PRESS  Enter Wi-Fi tools");
        if(wifiView==WIFI_TOOLS) {
            const char *names[]={"Scan access points","Select target AP","Packet monitor","Observed clients","Record PCAP","Validate last PCAP","Export survey CSV","AP list filter","Auto passive survey","Discovery / named devices","Back to modules"};
            String metrics[]={String(recon.apCount)+" found",recon.targetSSID.length()?recon.targetSSID:String("None"),recon.running?"Running":"Stopped",String(recon.stationCount),recon.recording?"Recording":"Stopped","< Check","< Save",wifiSSIDFilter?"Target SSID":"All APs",autoSurveySeconds?String(autoSurveySeconds)+"s":"Off","< Open","< Back"};
            int start=wifiFocus?constrain(wifiTool-2,0,5):0;
            for(int i=0;i<6;i++) {
                int index=start+i;bool focused=wifiFocus&&wifiTool==index;
                lv_obj_remove_flag(toolRows[i],LV_OBJ_FLAG_HIDDEN);
                labelText(toolNames[i],names[index]);labelText(toolValues[i],metrics[index].c_str());
                lv_obj_set_style_bg_color(toolRows[i],lv_color_hex(focused?AMBER:0x1D252F),0);
                lv_obj_set_style_text_color(toolNames[i],lv_color_hex(focused?BG:WHITE),0);
                lv_obj_set_style_text_color(toolValues[i],lv_color_hex(focused?BG:GREEN),0);
            }
        } else if(wifiView==WIFI_TARGETS) {
            labelText(heading,"SELECT TARGET AP");labelText(footer,"PRESS  Set target / Back");
            if(recon.scanActive) radioBody("Passive survey running...\nListening on 2.4 GHz channels.\n\nPress to return to tools.");
            else {
                int visible=visibleApCount();wifiAPCursor=constrain(wifiAPCursor,0,visible);
                lv_obj_remove_flag(summary,LV_OBJ_FLAG_HIDDEN);
                if(wifiAPCursor<visible) {
                    auto &selected=recon.aps[visibleApIndex(wifiAPCursor)];
                    labelText(summary,(selected.bssid+" / "+recon.securityName(selected.security)).c_str());
                } else labelText(summary,"RETURN TO WI-FI TOOLS");
                int start=max(0,min(wifiAPCursor-2,visible-4));
                for(int r=0;r<5&&start+r<=visible;r++) {
                    int i=start+r;
                    if(i==visible) radioRow(r,"Back to tools","< Back",wifiAPCursor==i);
                    else {auto &ap=recon.aps[visibleApIndex(i)];radioRow(r,deviceAlias(dreadassets::Kind::WiFiAP,ap.bssid,ap.ssid.length()?ap.ssid:"(hidden)"),String(ap.rssi)+" / C"+String(ap.channel)+" "+recon.securityName(ap.security),wifiAPCursor==i);}
                }
            }
        } else if(wifiView==WIFI_PACKETS) {
            auto st=recon.snapshot();
            labelText(heading,"TARGET PACKET MONITOR");
            radioBody(recon.targetSSID+" / CH "+String(recon.targetChannel)+"\n"+recon.targetBSSID+"\nPackets: "+String(st.packets)+" / "+String(st.rssi)+" dBm\nBeacon "+String(st.beacons)+" / Data "+String(st.data)+"\nEAPOL "+String(st.eapol)+" / Deauth "+String(st.deauth)+"\nClients "+String(recon.stationCount)+" / Dropped "+String(st.dropped));
            labelText(navigationHint,"Fixed channel / selected BSSID");labelText(footer,"PRESS  Stop / Back to tools");
        } else if(wifiView==WIFI_CLIENTS) {
            labelText(heading,"OBSERVED CLIENTS");
            lv_obj_remove_flag(summary,LV_OBJ_FLAG_HIDDEN);labelFormat(summary,"%d OBSERVED MAC ADDRESSES",recon.stationCount);
            int start=max(0,min(wifiClientCursor-2,recon.stationCount-4));
            for(int r=0;r<5&&start+r<=recon.stationCount;r++) {
                int i=start+r;char mac[18];
                if(i==recon.stationCount) radioRow(r,"Back to tools","< Back",wifiClientCursor==i);
                else {auto &st=recon.stations[i];marauder::formatMacAddress(st.mac,mac);radioRow(r,deviceAlias(dreadassets::Kind::WiFiClient,mac,mac),String(st.packets)+" / "+String(st.rssi)+" dBm",wifiClientCursor==i);}
            }
        } else {
            if(wifiClientCursor<recon.stationCount) {
                auto &st=recon.stations[wifiClientCursor];char mac[18];marauder::formatMacAddress(st.mac,mac);
                radioBody(String(mac)+"\nPackets: "+String(st.packets)+"\nRSSI: "+String(st.rssi)+" dBm\nLast seen: "+String((millis()-st.lastSeen)/1000)+" seconds ago\nObserved with selected AP");
            }
            labelText(footer,"PRESS  Back to clients");
        }
    } else {
        if(bleLabFocus){
            labelText(heading,"BLE SPAM / ADVERTISING TEST");labelText(mode,bleLabActive?"TX LIVE":"OFF");
            labelText(notice,bleLabMessage.c_str());
            if(bleLabActive){
                uint32_t elapsed=(millis()-bleLabStarted)/1000;
                radioBody(String(dreadble::name(bleLabPreset))+" / 0 dBm\nRemaining "+String(max(0L,long(bleLabDuration-elapsed)))+"s / interval "+String(bleLabInterval)+"ms\nPayload updates "+String(bleLabUpdates)+"\nErrors "+String(bleLabErrors)+"\nNon-connectable / timed session");
                labelText(navigationHint,"PRESS or BACK  Stop immediately");labelText(footer,"TX / Auto-stop timer enabled");
            }else if(bleLabConfirm){
                radioBody("Nearby owned test devices only\n"+String(dreadble::name(bleLabPreset))+" / "+String(bleLabDuration)+" seconds\n"+String(bleLabInterval)+"ms / 0 dBm\nOS prompts depend on receiver\nPress to start / Back cancels");
                labelText(navigationHint,"PRESS  Start timed session");labelText(footer,"BACK  Cancel / no transmission");
            }else{
                const char *names[]={"Platform preset","Session duration","Advertise interval","Start timed test","Back to Bluetooth"};
                String values[]={dreadble::name(bleLabPreset),String(bleLabDuration)+"s",String(bleLabInterval)+"ms","< Start","< Back"};
                for(int i=0;i<5;i++)radioRow(i,names[i],values[i],bleLabRow==i);
                labelText(navigationHint,"WHEEL  Select / PRESS  Change");labelText(footer,"BACK  Bluetooth / TX currently off");
            }
            return;
        }
        labelText(notice,bleText.c_str());
        bool scanning=NimBLEDevice::getScan()->isScanning();
        labelText(mode,scanning?"SCANNING":"PASSIVE");
        labelText(navigationHint,bleFocus?"WHEEL  Select advertiser":"WHEEL / J K  Navigate     1-9  Jump");
        labelText(footer,bleFocus?"PRESS  Details / Select":"PRESS  Enter Bluetooth tools");
        if(scanning) radioBody(bleText);
        else if(bleDetail&&bleCursor>=2&&bleCursor<bleCount+2) {
            radioBody(textWindow(bleDetails[bleCursor-2],bleDetailOffset));labelText(navigationHint,"WHEEL  Scroll advertiser details");labelText(footer,"PRESS  Back to advertisers");
        } else {
            lv_obj_remove_flag(summary,LV_OBJ_FLAG_HIDDEN);labelFormat(summary,"%d BLE ADVERTISERS / PASSIVE",max(0,bleCount));
            int count=max(0,bleCount);int total=count+4;
            int start=bleFocus?max(0,min(bleCursor-2,total-5)):0;
            for(int r=0;r<5&&start+r<total;r++) {
                int i=start+r;
                if(i==0) radioRow(r,"Rescan BLE","5 seconds",bleFocus&&bleCursor==i);
                else if(i==total-1) radioRow(r,"Back to modules","< Back",bleFocus&&bleCursor==i);
                else if(i==total-2)radioRow(r,"Discovery / named devices","< Open",bleFocus&&bleCursor==i);
                else if(i==1)radioRow(r,"BLE spam / test presets","< Open",bleFocus&&bleCursor==i);
                else {int d=i-2;radioRow(r,deviceBLEAlias(d),bleMetrics[d],bleFocus&&bleCursor==i);}
            }
        }
    }
}
