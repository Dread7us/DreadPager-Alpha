#pragma once
lv_obj_t *spectrumChart,*spectrumInfo,*spectrumLeft,*spectrumRight,*spectrumTop,*spectrumBottom;
lv_chart_series_t *spectrumTrace,*spectrumPeakTrace;
lv_obj_t *waterfallCanvas;
uint16_t *waterfallPixels=nullptr,waterfallPalette[128];
uint32_t waterfallStride=0;
uint32_t waterfallRenderedGeneration=UINT32_MAX;
int waterfallRenderedOffset=-1;bool waterfallRenderedFrozen=false;
constexpr int WATERFALL_WIDTH=300,WATERFALL_HEIGHT=80;
uint16_t waterfall565(int r,int g,int b){return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));}
void createWaterfallUI(lv_obj_t *root) {
    waterfallCanvas=lv_canvas_create(root);lv_obj_set_pos(waterfallCanvas,163,92);
    waterfallStride=lv_draw_buf_width_to_stride(WATERFALL_WIDTH,LV_COLOR_FORMAT_RGB565);
    waterfallPixels=(uint16_t*)ps_malloc(waterfallStride*WATERFALL_HEIGHT);
    if(waterfallPixels)lv_canvas_set_buffer(waterfallCanvas,waterfallPixels,WATERFALL_WIDTH,WATERFALL_HEIGHT,LV_COLOR_FORMAT_RGB565);
    const int levels[]={-130,-105,-85,-65,-45,-20};
    const int colors[][3]={{6,10,28},{20,50,130},{0,160,190},{80,220,80},{255,185,25},{255,50,35}};
    for(int i=0;i<128;i++) {
        int dbm=constrain(i-128,-130,-20),segment=0;while(segment<4&&dbm>levels[segment+1])++segment;
        int distance=dbm-levels[segment],span=levels[segment+1]-levels[segment];
        int r=colors[segment][0]+(colors[segment+1][0]-colors[segment][0])*distance/span;
        int g=colors[segment][1]+(colors[segment+1][1]-colors[segment][1])*distance/span;
        int b=colors[segment][2]+(colors[segment+1][2]-colors[segment][2])*distance/span;
        waterfallPalette[i]=waterfall565(r,g,b);
    }
}
String waterfallAge(int depth) {
    if(depth<0||depth>=waterfallDisplayedCount())return "--";
    uint32_t seconds=((waterfallFrozen?waterfallFrozenAt:millis())-waterfallRowTime(depth))/1000;
    return seconds<60?String(seconds)+"s":String(seconds/60)+"m";
}
void renderWaterfall() {
    if(!waterfallPixels||!waterfallAvailable()){labelText(spectrumInfo,"Waterfall memory unavailable / use Graph");return;}
    uint32_t generation=waterfallFrozen?waterfallFrozenGeneration:waterfallGeneration;
    if(generation!=waterfallRenderedGeneration||waterfallOffset!=waterfallRenderedOffset||waterfallFrozen!=waterfallRenderedFrozen) {
        for(int y=0;y<WATERFALL_HEIGHT;y++) {
            const int8_t *row=waterfallRow(waterfallOffset+y*WATERFALL_VISIBLE/WATERFALL_HEIGHT);
            for(int x=0;x<WATERFALL_WIDTH;x++) {
                int bin=min(spectrumCount-1,x*spectrumCount/WATERFALL_WIDTH);
                int value=row?row[bin]:WATERFALL_MISSING;
                waterfallPixels[y*(waterfallStride/2)+x]=value<0?waterfallPalette[value+128]:waterfall565(11,14,18);
            }
        }
        waterfallRenderedGeneration=generation;waterfallRenderedOffset=waterfallOffset;waterfallRenderedFrozen=waterfallFrozen;
        lv_obj_invalidate(waterfallCanvas);
    }
    lv_obj_remove_flag(waterfallCanvas,LV_OBJ_FLAG_HIDDEN);
    if(waterfallFrozen)labelFormat(spectrumInfo,"HOLD rows %d-%d / %d / %s",waterfallOffset+1,min(waterfallOffset+WATERFALL_VISIBLE,waterfallDisplayedCount()),waterfallDisplayedCount(),spectrumBand?"AP RSSI":"RX RSSI");
    else if(!waterfallDisplayedCount())labelText(spectrumInfo,"Waiting for a completed sweep");
    else labelFormat(spectrumInfo,"LIVE / %d sweeps / %s",waterfallDisplayedCount(),spectrumBand?"AP RSSI":"RX RSSI");
    labelText(spectrumTop,waterfallAge(waterfallOffset).c_str());
    labelText(spectrumBottom,waterfallAge(waterfallOffset+WATERFALL_VISIBLE-1).c_str());
    labelText(notice,spectrumRunning?"Newest top / blue weak / yellow-red strong":spectrumMessage.c_str());
    labelText(mode,waterfallFrozen?"HOLD":spectrumRunning?"LIVE":"READY");
    labelText(navigationHint,waterfallFrozen?"WHEEL  Scroll older / newer":"WHEEL  Graph / Waterfall");
    labelText(footer,waterfallFrozen?"PRESS  Resume / BACK Live":"PRESS  Freeze / BACK Stop");
}
void createSpectrumUI(lv_obj_t *root) {
    spectrumChart=lv_chart_create(root);lv_obj_set_pos(spectrumChart,163,91);lv_obj_set_size(spectrumChart,299,83);
    lv_obj_remove_flag(spectrumChart,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(spectrumChart,lv_color_hex(PANEL),0);lv_obj_set_style_bg_opa(spectrumChart,LV_OPA_COVER,0);
    lv_obj_set_style_border_width(spectrumChart,0,0);lv_obj_set_style_pad_all(spectrumChart,1,0);
    lv_obj_set_style_line_color(spectrumChart,lv_color_hex(LINE),LV_PART_MAIN);
    lv_obj_set_style_line_width(spectrumChart,1,LV_PART_ITEMS);lv_obj_set_style_size(spectrumChart,0,0,LV_PART_INDICATOR);
    lv_chart_set_axis_range(spectrumChart,LV_CHART_AXIS_PRIMARY_Y,-130,-20);lv_chart_set_div_line_count(spectrumChart,3,5);
    spectrumTrace=lv_chart_add_series(spectrumChart,lv_color_hex(AMBER),LV_CHART_AXIS_PRIMARY_Y);
    spectrumPeakTrace=lv_chart_add_series(spectrumChart,lv_color_hex(GREEN),LV_CHART_AXIS_PRIMARY_Y);
    spectrumInfo=label(root,134,72,332,"",WHITE,&lv_font_montserrat_10);
    spectrumLeft=label(root,163,175,145,"",MUTED,&lv_font_montserrat_10);
    spectrumRight=label(root,310,175,153,"",MUTED,&lv_font_montserrat_10);lv_obj_set_style_text_align(spectrumRight,LV_TEXT_ALIGN_RIGHT,0);
    spectrumTop=label(root,133,92,29,"-20",MUTED,&lv_font_montserrat_10);
    spectrumBottom=label(root,130,162,32,"-130",MUTED,&lv_font_montserrat_10);
    createWaterfallUI(root);
}
void renderSpectrumUI() {
    for(auto item:{spectrumChart,spectrumInfo,spectrumLeft,spectrumRight,spectrumTop,spectrumBottom})lv_obj_add_flag(item,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(waterfallCanvas,LV_OBJ_FLAG_HIDDEN);
    if(page!=8)return;
    labelText(heading,spectrumBand?"WI-FI CHANNEL GRAPH":"SUB-GHZ RSSI SWEEP");
    labelText(mode,spectrumRunning?"LIVE":"READY");
    lv_obj_add_flag(body,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(summary,LV_OBJ_FLAG_HIDDEN);
    for(auto row:rows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
    labelText(notice,spectrumMessage.c_str());
    if(!spectrumLive) {
        const char *names[]={"Band / source","Range start","Range end","Peak hold","View","Start / clear history","Listen sound","Listen frequency","Audio volume","Listen at frequency","Back to modules"};
        String vals[]={spectrumBand?"Wi-Fi APs":"902-928 MHz",spectrumBand?"CH "+String(spectrumChLow):String(spectrumLow/1000.0f,3),spectrumBand?"CH "+String(spectrumChHigh):String(spectrumHigh/1000.0f,3),spectrumPeakHold?"On / green":"Off",waterfallView?"Waterfall":"Graph","< Start",toneEnabled?"On":"Off",String(toneFrequency/1000.0f,3)+" MHz",String(toneVolume)+"%","< Listen","< Back"};
        int start=spectrumFocus?max(0,min(spectrumRow-2,5)):0;
        for(int i=0;i<6;i++) {
            int index=start+i;bool selected=spectrumFocus&&spectrumRow==index;lv_obj_remove_flag(toolRows[i],LV_OBJ_FLAG_HIDDEN);
            labelText(toolNames[i],names[index]);String value=vals[index];if(selected&&spectrumEditing)value="< "+value+" >";
            labelText(toolValues[i],value.c_str());
            lv_obj_set_style_bg_color(toolRows[i],lv_color_hex(selected?AMBER:0x1D252F),0);
            lv_obj_set_style_text_color(toolNames[i],lv_color_hex(selected?BG:WHITE),0);lv_obj_set_style_text_color(toolValues[i],lv_color_hex(selected?BG:GREEN),0);
        }
        labelText(navigationHint,spectrumFocus?(spectrumEditing?"WHEEL  Adjust value":"WHEEL  Select / scroll options"):"WHEEL  Navigate / 1-9 Jump");
        labelText(footer,spectrumFocus?(spectrumEditing?"PRESS  Save / BACK Done":"PRESS  Select / BACK Return"):"PRESS  Enter / BACK Overview");
    } else if(toneMonitor) {
        for(auto row:toolRows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
        labelText(heading,"SIGNAL STRENGTH AUDIO");lv_obj_remove_flag(body,LV_OBJ_FLAG_HIDDEN);
        int dbm=spectrumValues[0];
        String text="Tune  "+String(toneFrequency/1000.0f,3)+" MHz\n\nRSSI  "+(dbm==SPECTRUM_NONE?String("Waiting"):String(dbm)+" dBm")+"\nTone  "+String(toneHz)+" Hz / Vol "+String(toneVolume)+"%\nAudio  "+(toneEnabled?"On":"Muted");
        labelText(body,text.c_str());labelText(notice,"Stronger signal = higher pitch / RX only");
        labelText(navigationHint,"WHEEL  Tune / 25 kHz steps");labelText(footer,"PRESS  Mute / BACK Stop");
    } else {
        for(auto row:toolRows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
        for(auto item:{spectrumChart,spectrumInfo,spectrumLeft,spectrumRight,spectrumTop,spectrumBottom})lv_obj_remove_flag(item,LV_OBJ_FLAG_HIDDEN);
        labelText(spectrumTop,"-20");labelText(spectrumBottom,"-130");
        lv_chart_set_type(spectrumChart,spectrumBand?LV_CHART_TYPE_BAR:LV_CHART_TYPE_LINE);
        lv_chart_set_point_count(spectrumChart,spectrumCount);
        int best=-999,bestIndex=-1,bestPeak=-999,peakIndex=-1;
        for(int i=0;i<spectrumCount;i++) {
            lv_chart_set_series_value_by_id(spectrumChart,spectrumTrace,i,spectrumValues[i]);
            lv_chart_set_series_value_by_id(spectrumChart,spectrumPeakTrace,i,spectrumPeakHold?spectrumPeaks[i]:SPECTRUM_NONE);
            if(spectrumValues[i]!=SPECTRUM_NONE&&spectrumValues[i]>best){best=spectrumValues[i];bestIndex=i;}
            if(spectrumPeaks[i]!=SPECTRUM_NONE&&spectrumPeaks[i]>bestPeak){bestPeak=spectrumPeaks[i];peakIndex=i;}
        }
        lv_chart_refresh(spectrumChart);
        if(spectrumRunning)labelText(notice,spectrumPeakHold?(spectrumBand?"Amber AP RSSI / green peak / passive":"Amber live / green peak / RX only"):(spectrumBand?"AP RSSI / peak hold off / passive":"RX only / peak hold off"));
        String info=bestIndex<0?(spectrumSweeps?(spectrumBand?"No APs in range":"No valid RSSI readings"):"Waiting for measurements"):"Now "+String(best)+"@"+(spectrumBand?"CH"+String(spectrumChLow+bestIndex):String((spectrumLow+bestIndex*125)/1000.0f,3));
        if(spectrumPeakHold&&peakIndex>=0)info+=" Peak "+String(bestPeak)+"@"+(spectrumBand?"CH"+String(spectrumChLow+peakIndex):String((spectrumLow+peakIndex*125)/1000.0f,3));
        info+=" / S"+String(spectrumSweeps);labelText(spectrumInfo,info.c_str());
        labelText(spectrumLeft,(spectrumBand?"CH "+String(spectrumChLow):String(spectrumLow/1000.0f,3)+" MHz").c_str());
        labelText(spectrumRight,(spectrumBand?"CH "+String(spectrumChHigh):String(spectrumHigh/1000.0f,3)+" MHz").c_str());
        labelText(navigationHint,"WHEEL  Graph / Waterfall");
        labelText(footer,"PRESS  Clear peaks / BACK Stop");
        if(waterfallView){lv_obj_add_flag(spectrumChart,LV_OBJ_FLAG_HIDDEN);renderWaterfall();}
    }
}
