// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
void renderDiscovery(){
 using namespace discovery;if(view==Closed)return;
 hideSpaceUI();lv_obj_remove_flag(contentPanel,LV_OBJ_FLAG_HIDDEN);
 for(auto card:cards)lv_obj_add_flag(card,LV_OBJ_FLAG_HIDDEN);for(auto row:rows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);for(auto row:settingRows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);for(auto row:toolRows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
 for(auto item:{body,summary,spectrumChart,waterfallCanvas,spectrumInfo,spectrumLeft,spectrumRight,spectrumTop,spectrumBottom})lv_obj_add_flag(item,LV_OBJ_FLAG_HIDDEN);
 labelText(heading,"DISCOVERY / NAMED DEVICES");labelText(mode,finding?(paused?"PAUSED":"FINDING"):"PASSIVE");labelText(notice,message.c_str());labelText(navigationHint,"WHEEL Select / PRESS Open");labelText(footer,"BACK Return / private device list");
 if(!ready){deviceBody(message,offset);return;}
 if(view==PairingDetails){labelText(heading,"PRIVATE PAIRING DETAILS");deviceBody(companionInfo(true),offset);labelText(notice,"Keep these keys private / never publish a capture");labelText(footer,"WHEEL Scroll / BACK Return");return;}
 if(view==LinkGuide){labelText(heading,"M1 / DIRECT SHARING");deviceBody("Start the private link on this Pager.\nOpen DreadPager Link on the paired M1.\nNo PC is needed while sharing.\nNames match typed identifiers, not IPs.\nReview conflicts on the M1.\nReadings retain M1 source and age.\nOld samples never become live signals.\nOnly decoded / checksum-valid data.\nSession CSV logging includes readings.\nIdle auto-off 5m / session limit 15m.\nOther Wi-Fi jobs require Disconnect.\nInitial pairing uses trusted USB.",offset);return;}
 if(view==SensorDetail){labelText(heading,"M1 / RECEIVED READING");deviceBody(remoteSampleText(selectedRemote),offset);labelText(mode,"M1 RX");labelText(notice,"Measured by the M1 / not the Pager's RSSI");return;}
 String names[6],values[6];int total=count(),start=constrain(cursor-2,0,max(0,total-6));
 if(view==Help||view==Profiles){
  String text=view==Help?"Name an observed device to save it.\nNames appear in future scan results.\nWi-Fi uses BSSID, BLE uses address.\nAddresses can rotate or be spoofed.\nMatching names alone never links IDs.\nFinder: stronger/weaker, no distance.\nScan sessions stop after 3 minutes.\nNFC requires tapping the actual tag.\nGPS records YOUR observation point.\nJSON / CSV exports contain private IDs.\nImport: discovery/import.csv on SD.\nValidate, then explicitly replace list.\nPrevious catalog is retained on save.":"Native: Wi-Fi AP, BLE, iBeacon, NFC.\nWi-Fi clients: observed with target AP.\nLive finding: Wi-Fi AP / BLE only.\nLoRa: compatible decoded IDs needed.\nWeather / TPMS / meters: model-specific.\nM1: paired direct Wi-Fi link.\nFlipper adapter not connected.\nRSSI belongs to the receiving device.\nNo UWB / no precise direction finding.\nNo GPS receiver discovery capability.";
  labelText(heading,view==Help?"DISCOVERY / HOW IT WORKS":"DISCOVERY / RADIO SUPPORT");deviceBody(text,offset);return;
 }
 if(view==IdentityDetails){auto &a=catalog->assets[selected];auto &id=a.identifiers[identity];labelText(heading,"SAVED DEVICE / IDENTIFIERS");String text=String(identity+1)+"/"+String(a.identifierCount)+" / "+dreadassets::kindName(id.kind)+"\n"+id.value+"\n"+dreadassets::hintName(id.hint)+"\nLast receiver: "+(a.lastReceiver[0]?String(a.lastReceiver):"none")+"\nLast seen: "+(a.lastSeen?displayStamp(a.lastSeen,true,true):String("time unknown"));if(a.positionValid)text+="\nPager observation point only:\n"+String(a.latitude,6)+", "+String(a.longitude,6)+"\n"+displayStamp(a.positionTime,true,true);deviceBody(text,offset);labelText(footer,"PRESS Next identifier / BACK Return");return;}
 if(view==Find){
  labelText(heading,catalog->assets[selected].name);String bars;for(unsigned i=0;i<5;i++)bars+=i<trend.bars(millis())?"|":".";
  String text=trend.fresh(millis())?String(lround(trend.smoothed))+" dBm  "+bars:"Waiting for this identifier";
  text+="\n"+String(trend.direction(millis()))+" / "+(trend.samples?String((millis()-trend.seenAt)/1000)+"s ago":"no observation");
  String shortKey=findKey;if(shortKey.length()>36)shortKey=shortKey.substring(0,33)+"...";
  text+="\n"+String(dreadassets::kindName(findKind))+" / Pager RX\n"+shortKey+"\n";
  text+=cursor==0?"> ":"  ";text+=paused?"Resume":"Pause";text+=cursor==1?"   > Alert ":"   Alert ";text+=foundAlert?"On":"Off";text+=cursor==2?"   > Stop":"   Stop";
  deviceBody(text,offset);labelText(navigationHint,"Signal trend only / walk slowly");labelText(footer,finding?"PRESS Change / BACK Stop":"Session ended / BACK Return");return;
 }
 if(view==Edit){labelText(heading,editField==0?"NAME THIS DEVICE":editField==1?"DEVICE TAG / GROUP":"DEVICE NOTES");lv_obj_remove_flag(summary,LV_OBJ_FLAG_HIDDEN);labelText(summary,editText.length()?editText.c_str():"Type on the keyboard...");for(int i=0;i<3;i++)deviceMenuRow(i+2,i==0?"Save":i==1?"Clear":"Cancel","< Select",cursor==i);labelText(notice,"Printable text / Back erases / Esc cancels");return;}
 if(view==ImportConfirm||view==DeleteConfirm||view==ForgetPairing){labelText(heading,view==ImportConfirm?"REPLACE SAVED DEVICE LIST?":view==ForgetPairing?"FORGET M1 PAIRING?":"REMOVE THIS SAVED DEVICE?");deviceMenuRow(0,view==ImportConfirm?"Replace with validated import":view==ForgetPairing?"Remove pairing / retain device names":"Remove name and saved identifiers","Confirm",cursor==0);deviceMenuRow(1,"Cancel / keep current settings","< Back",cursor==1);return;}
 for(int slot=0;slot<6&&start+slot<total;slot++){
  int i=start+slot;String name,value="< Open";
  if(view==Hub){const char *items[]={"Scan Wi-Fi access points","Scan BLE advertisers","Recently observed","Saved named devices","M1 link / sensor readings","Export CSV","Export JSON","Import CSV / replace list","How Discovery works","Back"};name=items[i];if(i==2)value=String(observedCount);if(i==3)value=String(catalog->count)+" / 128";if(i==4)value=companionBusy()?"Sharing":"< Open";}
  else if(view==Companion){const char *items[]={"Connect / disconnect","Received sensor readings","Private pairing details","Radio support / limits","How sharing works","Forget pairing","Back"};name=items[i];value=i==0?(companionBusy()?"Disconnect":companionPaired()?"Connect":"Not paired"):i==1?String(remoteSampleCount):"< Open";labelText(heading,"M1 / PRIVATE DIRECT LINK");labelText(notice,companionMessage().c_str());labelText(mode,companionBusy()?"LINK ON":"OFF");}
  else if(view==SensorList){labelText(heading,"M1 / RECEIVED READINGS");if(unsigned(i)==remoteSampleCount){name="Back";value="< Back";}else{auto &s=remoteSamples[i];name=alias(Kind(s.data.kind),s.data.identifier,s.data.identifier);uint32_t age=remoteAge(s);value=age==DL_UNKNOWN_AGE?"Age unknown":String(age/1000)+"s / M1";}labelText(notice,"Cached samples retain their age / PRESS Details");}
  else if(view==Observed){if(unsigned(i)==observedCount){name="Back";value="< Back";}else{auto &o=observed[i];name=alias(o.kind,o.key,o.label);value=String(dreadassets::kindName(o.kind));}}
  else if(view==Saved||view==LinkSaved){if(unsigned(i)==catalog->count){name="Back";value="< Back";}else{auto &a=catalog->assets[i];name=a.name;value=a.tag[0]?a.tag:String(a.identifierCount)+" IDs";}if(view==LinkSaved)labelText(heading,"LINK TO A SAVED DEVICE");}
  else if(view==Draft){const char *items[]={"Name","Tag / group","Notes","Save this device","Link to existing device","Cancel"};name=items[i];value=i==0?draftName:i==1?draftTag:i==2?draftNotes:"< Select";}
  else if(view==Detail){auto &a=catalog->assets[selected];const char *items[]={"Find this identifier","Edit name","Edit tag / group","Edit notes","Identifier / press for next","M1 reading / sample details","Save / recover device list","Remove saved device","Back"};name=items[i];value=i==1?a.name:i==2?a.tag:i==3?a.notes:i==4?String(identity+1)+"/"+String(a.identifierCount):"< Select";labelText(heading,a.name);auto &id=a.identifiers[identity];labelText(notice,(String(dreadassets::kindName(id.kind))+" / "+id.value).c_str());}
  deviceMenuRow(slot,name,value,cursor==i);
 }
}
