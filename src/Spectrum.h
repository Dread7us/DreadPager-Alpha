#pragma once
// Receive-only RSSI sweep; no FFT or RF transmit commands.
void userInteraction();
void selectPage(int next);
void openSpectrumPage();
constexpr int PAGE_COUNT=9,SPECTRUM_BINS=209;
bool spectrumFocus=false,spectrumEditing=false,spectrumLive=false,spectrumRunning=false;
int spectrumBand=0,spectrumRow=0,spectrumIndex=0,spectrumCount=209;
int spectrumLow=902000,spectrumHigh=928000,spectrumChLow=1,spectrumChHigh=11;
bool spectrumPeakHold=true;
int spectrumRestoreError=0;
bool spectrumIsRunning(){return spectrumRunning;}
int32_t spectrumValues[SPECTRUM_BINS],spectrumPeaks[SPECTRUM_BINS];
constexpr int32_t SPECTRUM_NONE=INT32_MAX;
String spectrumMessage="Choose band and range; press Start";
constexpr int WATERFALL_ROWS=64,WATERFALL_VISIBLE=16;
constexpr int8_t WATERFALL_MISSING=127;
bool waterfallView=false,waterfallFrozen=false;
int8_t *waterfallHistory=nullptr,*waterfallSnapshot=nullptr;
uint32_t waterfallTimes[WATERFALL_ROWS]={},waterfallSnapshotTimes[WATERFALL_ROWS]={};
int waterfallHead=0,waterfallCount=0,waterfallSnapshotCount=0,waterfallOffset=0;
uint32_t waterfallGeneration=0,waterfallFrozenGeneration=0,waterfallFrozenAt=0,waterfallTotal=0;
bool waterfallAvailable(){return waterfallHistory&&waterfallSnapshot;}
int waterfallDisplayedCount(){return waterfallFrozen?waterfallSnapshotCount:waterfallCount;}
int waterfallPhysicalRow(int depth){return (waterfallHead-1-depth+WATERFALL_ROWS)%WATERFALL_ROWS;}
const int8_t *waterfallRow(int depth) {
    if(!waterfallAvailable()||depth<0||depth>=waterfallDisplayedCount())return nullptr;
    return waterfallFrozen?waterfallSnapshot+depth*SPECTRUM_BINS:waterfallHistory+waterfallPhysicalRow(depth)*SPECTRUM_BINS;
}
uint32_t waterfallRowTime(int depth){return waterfallFrozen?waterfallSnapshotTimes[depth]:waterfallTimes[waterfallPhysicalRow(depth)];}
void waterfallClear(){waterfallHead=waterfallCount=waterfallSnapshotCount=waterfallOffset=0;waterfallFrozen=false;waterfallTotal=0;++waterfallGeneration;}
void waterfallAppend() {
    if(!waterfallAvailable())return;
    int8_t *row=waterfallHistory+waterfallHead*SPECTRUM_BINS;
    for(int i=0;i<SPECTRUM_BINS;i++)row[i]=(i<spectrumCount&&spectrumValues[i]!=SPECTRUM_NONE)?(int8_t)constrain(spectrumValues[i],-128,-1):WATERFALL_MISSING;
    waterfallTimes[waterfallHead]=millis();waterfallHead=(waterfallHead+1)%WATERFALL_ROWS;
    waterfallCount=min(waterfallCount+1,WATERFALL_ROWS);++waterfallTotal;++waterfallGeneration;
}
void waterfallResume(){waterfallFrozen=false;waterfallOffset=0;lastPaint=0;}
void waterfallToggleFreeze() {
    if(waterfallFrozen){waterfallResume();return;}
    if(!waterfallAvailable()||!waterfallCount){spectrumMessage="Wait for a completed sweep";return;}
    waterfallSnapshotCount=waterfallCount;
    for(int depth=0;depth<waterfallCount;depth++) {
        memcpy(waterfallSnapshot+depth*SPECTRUM_BINS,waterfallHistory+waterfallPhysicalRow(depth)*SPECTRUM_BINS,SPECTRUM_BINS);
        waterfallSnapshotTimes[depth]=waterfallTimes[waterfallPhysicalRow(depth)];
    }
    waterfallFrozenAt=millis();waterfallFrozenGeneration=++waterfallGeneration;waterfallFrozen=true;waterfallOffset=0;lastPaint=0;
}
void spectrumToggleView(){waterfallView=!waterfallView;waterfallResume();settings.putBool("spec_water",waterfallView);lastPaint=0;}
// Dedicated fixed-frequency RSSI sonification; PCM is generated, not demodulated RF.
bool toneMonitor=false,toneEnabled=false;
int toneFrequency=915000,toneVolume=20;
volatile int toneHz=0,toneAmplitude=4800;
volatile bool toneTaskRun=false,toneTaskDone=true;
volatile uint32_t toneBlocks=0,toneWriteErrors=0;
AudioOutputIf *toneOutput=nullptr;
bool toneOutputOpen=false;
int tonePitch(int dbm){return 180+(constrain(dbm,-120,-30)+120)*18;}
void toneTask(void*) {
    int16_t pcm[320];float phase=0;
    while(toneTaskRun) {
        int hz=toneHz;
        for(int i=0;i<320;i++) {
            pcm[i]=hz?(int16_t)(toneAmplitude*sinf(phase)):0;
            phase+=2.0f*PI*hz/16000.0f;if(phase>=2.0f*PI)phase-=2.0f*PI;
        }
        int result=toneOutput->write((uint8_t*)pcm,sizeof(pcm));
        if(result!=0){toneWriteErrors=toneWriteErrors+1;vTaskDelay(pdMS_TO_TICKS(20));}
        toneBlocks=toneBlocks+1;vTaskDelay(1);
    }
    toneTaskDone=true;vTaskDelete(nullptr);
}
void toneClose() {
    toneHz=0;toneTaskRun=false;
    while(!toneTaskDone)delay(1);
    if(toneOutputOpen){toneOutput->setVolume(0);toneOutput->close();toneOutputOpen=false;}
}
bool toneOpen() {
    if(toneOutputOpen)return true;
    toneOutput=instance.getAudioOutput();
    if(!(hardware&HW_CODEC_ONLINE)||!toneOutput||!toneOutput->open(16,1,16000))return false;
    toneOutputOpen=true;toneAmplitude=toneVolume*240;toneOutput->setVolume(100);toneHz=0;toneTaskRun=true;toneTaskDone=false;
    if(xTaskCreate(toneTask,"rssi-tone",4096,nullptr,1,nullptr)!=pdPASS){toneTaskDone=true;toneClose();return false;}
    return true;
}
void toneSave(){toneAmplitude=toneVolume*240;settings.putBool("sig_audio",toneEnabled);settings.putInt("sig_freq",toneFrequency);settings.putInt("sig_vol",toneVolume);}
void toneToggle(){toneEnabled=!toneEnabled;toneHz=0;if(toneOutputOpen)toneOutput->setVolume(100);toneSave();lastPaint=0;}
uint32_t spectrumSweeps=0,spectrumSamples=0,spectrumInvalid=0,spectrumNextWifi=0;
bool spectrumRangeValid(int low,int high) {return low>=902000&&high<=928000&&low<high&&low%125==0&&high%125==0;}
void spectrumClear() {
    waterfallClear();
    for(int i=0;i<SPECTRUM_BINS;i++) spectrumValues[i]=spectrumPeaks[i]=SPECTRUM_NONE;
    spectrumIndex=0;spectrumSweeps=0;spectrumSamples=0;spectrumInvalid=0;
    spectrumCount=toneMonitor?1:spectrumBand?spectrumChHigh-spectrumChLow+1:(spectrumHigh-spectrumLow)/125+1;
}
void spectrumSave() {
    settings.putInt("spec_band",spectrumBand);settings.putInt("spec_rf_lo",spectrumLow);settings.putInt("spec_rf_hi",spectrumHigh);
    settings.putInt("spec_ch_lo",spectrumChLow);settings.putInt("spec_ch_hi",spectrumChHigh);settings.putBool("spec_peak",spectrumPeakHold);
    settings.putBool("spec_water",waterfallView);toneSave();
}
void spectrumBegin() {
    toneEnabled=settings.getBool("sig_audio",false);toneFrequency=constrain(settings.getInt("sig_freq",915000),902000,928000);toneFrequency=toneFrequency/25*25;toneVolume=constrain(settings.getInt("sig_vol",20),0,100);
    spectrumBand=constrain(settings.getInt("spec_band",0),0,1);
    spectrumLow=settings.getInt("spec_rf_lo",902000);spectrumHigh=settings.getInt("spec_rf_hi",928000);
    if(!spectrumRangeValid(spectrumLow,spectrumHigh)){spectrumLow=902000;spectrumHigh=928000;}
    spectrumChLow=constrain(settings.getInt("spec_ch_lo",1),1,10);spectrumChHigh=constrain(settings.getInt("spec_ch_hi",11),spectrumChLow+1,11);
    spectrumPeakHold=settings.getBool("spec_peak",true);spectrumClear();
    waterfallView=settings.getBool("spec_water",false);
    waterfallHistory=(int8_t*)ps_malloc(WATERFALL_ROWS*SPECTRUM_BINS);
    waterfallSnapshot=(int8_t*)ps_malloc(WATERFALL_ROWS*SPECTRUM_BINS);
    if(!waterfallAvailable()){free(waterfallHistory);free(waterfallSnapshot);waterfallHistory=waterfallSnapshot=nullptr;waterfallView=false;spectrumMessage="Waterfall memory unavailable / graph ready";}
}
void spectrumStop() {
    toneClose();if(toneMonitor)toneSave();
    if(spectrumRunning) {
        if(!spectrumBand) {radioAsleep=false;spectrumRestoreError=radio.standby();if(!spectrumRestoreError)spectrumRestoreError=radio.setFrequency(915.0f);}
        else if(recon.scanActive) {WiFi.mode(WIFI_OFF);WiFi.scanDelete();recon.scanActive=false;}
        spectrumRunning=false;spectrumMessage="Stopped / measurements retained";
        Serial.printf("SPECTRUM_STOP band=%d restore_error=%d\n",spectrumBand,spectrumRestoreError);
    }
}
bool spectrumStart(bool listen=false) {
    if(spectrumRunning)spectrumStop();
    if(discoveryBusy()||spaceNetworkBusy()||bleLabActive||fileShareActive||recon.running||recon.scanActive||NimBLEDevice::getScan()->isScanning()||receiving) {spectrumMessage="Stop radio / surveys / sharing first";return false;}
    if((!spectrumBand||listen)&&!(hardware&HW_RADIO_ONLINE)){spectrumMessage="SX1262 unavailable";return false;}
    toneMonitor=listen;
    if(listen){spectrumBand=0;toneEnabled=true;toneSave();}
    spectrumClear();
    if(!spectrumBand) {
        radioAsleep=false;int error=radio.standby();if(!error)error=radio.setBandwidth(125.0f);
        if(error){spectrumMessage="Radio error "+String(error);return false;}
    }
    if(listen&&!toneOpen()){spectrumMessage="Audio codec unavailable";return false;}
    spectrumRunning=true;spectrumLive=true;spectrumFocus=true;spectrumNextWifi=0;
    spectrumMessage=spectrumBand?"AP RSSI per channel / passive survey":"Instant RSSI / 125 kHz BW / RX only";
    Serial.printf("SPECTRUM_START band=%d low=%d high=%d bins=%d\n",spectrumBand,toneMonitor?toneFrequency:spectrumBand?spectrumChLow:spectrumLow,toneMonitor?toneFrequency:spectrumBand?spectrumChHigh:spectrumHigh,spectrumCount);
    return true;
}
void spectrumRecord(int index,int32_t value) {
    spectrumValues[index]=value;
    if(value!=SPECTRUM_NONE&&(spectrumPeaks[index]==SPECTRUM_NONE||value>spectrumPeaks[index]))spectrumPeaks[index]=value;
}
void spectrumScanComplete() {
    if(!spectrumRunning||spectrumBand!=1)return;
    for(int i=0;i<spectrumCount;i++)spectrumValues[i]=SPECTRUM_NONE;
    for(int i=0;i<recon.apCount;i++) {
        if(recon.aps[i].rssi>=0||recon.aps[i].rssi<-127){++spectrumInvalid;continue;}
        int index=recon.aps[i].channel-spectrumChLow;
        if(index>=0&&index<spectrumCount&&(spectrumValues[index]==SPECTRUM_NONE||recon.aps[i].rssi>spectrumValues[index]))spectrumValues[index]=recon.aps[i].rssi;
    }
    for(int i=0;i<spectrumCount;i++){spectrumRecord(i,spectrumValues[i]);if(spectrumValues[i]!=SPECTRUM_NONE)++spectrumSamples;}
    ++spectrumSweeps;waterfallAppend();spectrumNextWifi=millis()+2000;lastPaint=0;
}
void spectrumLoop() {
    if(!spectrumRunning)return;
    if(spectrumBand) {
        if(!recon.scanActive&&int32_t(millis()-spectrumNextWifi)>=0) {
            if(!recon.scan()){spectrumStop();spectrumMessage="Wi-Fi survey failed";}
            else spectrumNextWifi=millis()+60000;
        }
        return;
    }
    // A bounded four-bin batch keeps input responsive; allow RSSI to settle.
    for(int batch=0;batch<4;batch++) {
        int freq=toneMonitor?toneFrequency:spectrumLow+spectrumIndex*125;
        radioAsleep=false;int error=radio.standby();if(!error)error=radio.setFrequency(freq/1000.0f);if(!error)error=radio.startReceive();
        if(error){spectrumStop();spectrumMessage="Radio error "+String(error);return;}
        delay(6);int32_t value=SPECTRUM_NONE;
        for(int sample=0;sample<3;sample++) {
            float rssi=radio.getRSSI(false);
            if(rssi>=-127.5f&&rssi<-0.5f){int32_t dbm=(int32_t)lroundf(rssi);if(value==SPECTRUM_NONE||dbm>value)value=dbm;++spectrumSamples;}
            else ++spectrumInvalid;
            if(sample<2)delay(1);
        }
        if(toneMonitor)toneHz=toneEnabled&&toneVolume>0&&value!=SPECTRUM_NONE?tonePitch(value):0;
        spectrumRecord(spectrumIndex,value);
        if(++spectrumIndex>=spectrumCount){spectrumIndex=0;++spectrumSweeps;waterfallAppend();}
    }
}
bool spectrumNavigate(int delta) {
    if(page!=8||!spectrumFocus)return false;
    if(spectrumLive){
        if(toneMonitor){toneFrequency=constrain(toneFrequency+delta*25,902000,928000);toneHz=0;spectrumClear();lastPaint=0;return true;}
        if(waterfallView&&waterfallFrozen)waterfallOffset=constrain(waterfallOffset+delta,0,max(0,waterfallSnapshotCount-WATERFALL_VISIBLE));
        else spectrumToggleView();
        lastPaint=0;return true;
    }
    if(spectrumEditing) {
        if(spectrumRow==7)toneFrequency=constrain(toneFrequency+delta*25,902000,928000);
        else if(spectrumRow==8)toneVolume=constrain(toneVolume+delta*5,0,100);
        else if(spectrumBand){if(spectrumRow==1)spectrumChLow=constrain(spectrumChLow+delta,1,spectrumChHigh-1);else spectrumChHigh=constrain(spectrumChHigh+delta,spectrumChLow+1,11);}
        else {if(spectrumRow==1)spectrumLow=constrain(spectrumLow+delta*125,902000,spectrumHigh-125);else spectrumHigh=constrain(spectrumHigh+delta*125,spectrumLow+125,928000);}
    } else spectrumRow=(spectrumRow+delta+11)%11;
    lastPaint=0;return true;
}
bool spectrumActivate() {
    if(page!=8)return false;
    if(!spectrumFocus){spectrumFocus=true;spectrumRow=0;}
    else if(spectrumLive){if(toneMonitor)toneToggle();else if(waterfallView)waterfallToggleFreeze();else for(int i=0;i<spectrumCount;i++)spectrumPeaks[i]=spectrumValues[i];}
    else if(spectrumEditing){spectrumEditing=false;spectrumSave();spectrumClear();}
    else if(spectrumRow==0){toneMonitor=false;spectrumBand=1-spectrumBand;spectrumClear();spectrumSave();}
    else if(spectrumRow==1||spectrumRow==2)spectrumEditing=true;
    else if(spectrumRow==3){spectrumPeakHold=!spectrumPeakHold;spectrumSave();}
    else if(spectrumRow==4)spectrumToggleView();
    else if(spectrumRow==5)spectrumStart();
    else if(spectrumRow==6)toneToggle();
    else if(spectrumRow==7||spectrumRow==8)spectrumEditing=true;
    else if(spectrumRow==9)spectrumStart(true);
    else spectrumFocus=false;
    lastPaint=0;return true;
}
void spectrumStatus() {
    Serial.printf("SIGNAL_AUDIO monitor=%d enabled=%d frequency=%d volume=%d hz=%d output=%d amplitude=%d codec_volume=%d blocks=%lu errors=%lu\n",toneMonitor,toneEnabled,toneFrequency,toneVolume,toneHz,toneOutputOpen,toneAmplitude,toneOutputOpen?toneOutput->getVolume():0,(unsigned long)toneBlocks,(unsigned long)toneWriteErrors);
    int count=0,bestIndex=-1,best=-999;
    for(int i=0;i<spectrumCount;i++)if(spectrumValues[i]!=SPECTRUM_NONE){++count;if(spectrumValues[i]>best){best=spectrumValues[i];bestIndex=i;}}
    Serial.printf("SPECTRUM band=%d running=%d focus=%d live=%d editing=%d row=%d low=%d high=%d bins=%d measured=%d sweeps=%lu samples=%lu invalid=%lu strongest=%d at=%d peak_hold=%d\n",spectrumBand,spectrumRunning,spectrumFocus,spectrumLive,spectrumEditing,spectrumRow,toneMonitor?toneFrequency:spectrumBand?spectrumChLow:spectrumLow,toneMonitor?toneFrequency:spectrumBand?spectrumChHigh:spectrumHigh,spectrumCount,count,(unsigned long)spectrumSweeps,(unsigned long)spectrumSamples,(unsigned long)spectrumInvalid,best,bestIndex<0?-1:toneMonitor?toneFrequency:spectrumBand?spectrumChLow+bestIndex:spectrumLow+bestIndex*125,spectrumPeakHold);
    Serial.printf("SPECTRUM_RESTORE error=%d\n",spectrumRestoreError);
    Serial.printf("WATERFALL view=%d frozen=%d available=%d rows=%d snapshot_rows=%d offset=%d total=%lu generation=%lu\n",waterfallView,waterfallFrozen,waterfallAvailable(),waterfallCount,waterfallSnapshotCount,waterfallOffset,(unsigned long)waterfallTotal,(unsigned long)waterfallGeneration);
}
bool handleSpectrumConsole(const String &line) {
    if(!line.startsWith("spectrum"))return false;
    if(line=="spectrum-audio-map"){for(int dbm=-120;dbm<=-30;dbm+=30)Serial.printf("AUDIO_MAP rssi=%d hz=%d\n",dbm,tonePitch(dbm));}
    else if(line=="spectrum-listen"){openSpectrumPage();spectrumStart(true);}
    else if(line=="spectrum-audio on"||line=="spectrum-audio off"){bool desired=line.endsWith(" on");if(desired!=toneEnabled)toneToggle();}
    else if(line.startsWith("spectrum-tune ")) {
        long freq=0;char tail;
        if(sscanf(line.c_str()+14,"%ld %c",&freq,&tail)!=1||freq<902000||freq>928000||freq%25){Serial.println("SIGNAL_AUDIO rejected");return true;}
        toneFrequency=freq;toneHz=0;toneSave();if(toneMonitor)spectrumClear();
    }
    else if(line.startsWith("spectrum-volume ")) {
        int volume=0;char tail;
        if(sscanf(line.c_str()+16,"%d %c",&volume,&tail)!=1||volume<0||volume>100){Serial.println("SIGNAL_AUDIO rejected");return true;}
        toneVolume=volume;toneSave();if(toneOutputOpen)toneOutput->setVolume(100);
    }
    else if(line=="spectrum-start"){openSpectrumPage();spectrumStart();}
    else if(line=="spectrum-stop")spectrumStop();
    else if(line=="spectrum-status")spectrumStatus();
    else if(line=="spectrum-view waterfall"||line=="spectrum-view graph") {
        bool desired=line.endsWith("waterfall");if(desired!=waterfallView)spectrumToggleView();
    }
    else if(line=="spectrum-freeze")waterfallToggleFreeze();
    else if(line=="spectrum-history")spectrumStatus();
    else if(line.startsWith("spectrum-history-row ")) {
        int depth=-1;char tail;
        if(sscanf(line.c_str()+21,"%d %c",&depth,&tail)!=1||!waterfallRow(depth)){Serial.println("WATERFALL_ROW rejected");return true;}
        const int8_t *row=waterfallRow(depth);
        Serial.printf("WATERFALL_ROW depth=%d count=%d timestamp=%lu frozen=%d data=",depth,spectrumCount,(unsigned long)waterfallRowTime(depth),waterfallFrozen);
        for(int i=0;i<spectrumCount;i++){if(i)Serial.print(',');Serial.print((int)row[i]);}Serial.println();
    }
    else if(line=="spectrum-band rf"||line=="spectrum-band wifi"){spectrumStop();toneMonitor=false;spectrumBand=line.endsWith("wifi")?1:0;spectrumLive=false;spectrumClear();spectrumSave();}
    else if(line.startsWith("spectrum-range ")) {
        long lo=0,hi=0;char tail;bool valid=sscanf(line.c_str()+15,"%ld %ld %c",&lo,&hi,&tail)==2;
        valid=valid&&(spectrumBand?(lo>=1&&hi<=11&&lo<hi):spectrumRangeValid(lo,hi));
        if(!valid){Serial.println("SPECTRUM_RANGE rejected");return true;}
        spectrumStop();toneMonitor=false;spectrumLive=false;if(spectrumBand){spectrumChLow=lo;spectrumChHigh=hi;}else{spectrumLow=lo;spectrumHigh=hi;}
        spectrumClear();spectrumSave();Serial.println("SPECTRUM_RANGE saved");
    } else if(line=="spectrum-values") {
        for(int i=0;i<spectrumCount;i++)if(spectrumValues[i]!=SPECTRUM_NONE)Serial.printf("SPECTRUM_BIN index=%d x=%d rssi=%ld peak=%ld\n",i,spectrumBand?spectrumChLow+i:spectrumLow+i*125,(long)spectrumValues[i],(long)spectrumPeaks[i]);
    } else Serial.println("SPECTRUM_COMMAND rejected");
    lastPaint=0;return true;
}
