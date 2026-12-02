#pragma once
#include "GpsGeometry.h"
lv_obj_t *gpsCanvas,*gpsInfo,*gpsSelectedLabel,*gpsSkyNote,*gpsCompass[4],*gpsNames[5],*gpsMetrics[5];
uint16_t *gpsPixels=nullptr;uint32_t gpsStride=0;
constexpr int GPS_WIDTH=332,GPS_HEIGHT=102;
uint16_t gps565(uint32_t color){return uint16_t(((color>>19)&31)<<11|((color>>10)&63)<<5|((color>>3)&31));}
void gpsPixel(int x,int y,uint32_t color){if(gpsPixels&&x>=0&&x<GPS_WIDTH&&y>=0&&y<GPS_HEIGHT)gpsPixels[y*(gpsStride/2)+x]=gps565(color);}
void gpsCircle(int x,int y,int radius,uint32_t color,bool fill=false){for(int dy=-radius;dy<=radius;dy++)for(int dx=-radius;dx<=radius;dx++){int square=dx*dx+dy*dy;if(square<=radius*radius&&(fill||square>=(radius-1)*(radius-1)))gpsPixel(x+dx,y+dy,color);}}
void createGpsUI(lv_obj_t *root){
 gpsCanvas=lv_canvas_create(root);lv_obj_set_pos(gpsCanvas,132,82);gpsStride=lv_draw_buf_width_to_stride(GPS_WIDTH,LV_COLOR_FORMAT_RGB565);gpsPixels=(uint16_t*)ps_malloc(gpsStride*GPS_HEIGHT);if(gpsPixels)lv_canvas_set_buffer(gpsCanvas,gpsPixels,GPS_WIDTH,GPS_HEIGHT,LV_COLOR_FORMAT_RGB565);
 gpsSkyNote=label(root,141,119,96,"Waiting for\nsky positions",MUTED,&lv_font_montserrat_10);lv_obj_set_style_text_align(gpsSkyNote,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_bg_color(gpsSkyNote,lv_color_hex(PANEL),0);lv_obj_set_style_bg_opa(gpsSkyNote,LV_OPA_COVER,0);
 gpsInfo=label(root,132,69,334,"",MUTED,&lv_font_montserrat_10);
 gpsSelectedLabel=label(root,132,82,44,"",WHITE,&lv_font_montserrat_10);
 const char *directions[]={"N","E","S","W"};const int xs[]={185,235,185,132},ys[]={82,127,175,127};
 for(int i=0;i<4;i++)gpsCompass[i]=label(root,xs[i],ys[i],12,directions[i],MUTED,&lv_font_montserrat_10);
 for(int i=0;i<5;i++){gpsNames[i]=label(root,253,87+i*17,112,"",WHITE,&lv_font_montserrat_10);gpsMetrics[i]=label(root,365,87+i*17,99,"",MUTED,&lv_font_montserrat_10);lv_obj_set_style_text_align(gpsMetrics[i],LV_TEXT_ALIGN_RIGHT,0);}
}
void hideGpsUI(){for(auto object:{gpsCanvas,gpsInfo,gpsSelectedLabel,gpsSkyNote})lv_obj_add_flag(object,LV_OBJ_FLAG_HIDDEN);for(auto object:gpsCompass)lv_obj_add_flag(object,LV_OBJ_FLAG_HIDDEN);for(int i=0;i<5;i++){lv_obj_add_flag(gpsNames[i],LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(gpsMetrics[i],LV_OBJ_FLAG_HIDDEN);}}
void renderGpsSatellites(){
 updateGpsSky();labelText(heading,gpsSatelliteMode==1?"GNSS SATELLITE SKY":"GNSS SIGNAL STRENGTH");
 int used=0,tracking=0;for(int i=0;i<gpsSkyCount;i++){used+=gpsSatelliteUsed(gpsSkySatellites[i]);tracking+=gpsSkySatellites[i].has_cn0&&gpsSkySatellites[i].cn0>0;}
 labelText(mode,gpsFresh()?"FIX":"SEARCH");lv_obj_set_style_text_color(mode,lv_color_hex(gpsFresh()?GREEN:AMBER),0);if(gpsSatelliteMode==1)labelFormat(gpsInfo,"%d visible / %d signal / %d used | C/N0 dB-Hz",gpsSkyCount,tracking,used);else labelFormat(gpsInfo,"%d visible / %d used | Bars 0-50 dB-Hz",gpsSkyCount,used);lv_obj_remove_flag(gpsInfo,LV_OBJ_FLAG_HIDDEN);
 labelText(navigationHint,"WHEEL  Select satellite");labelText(footer,gpsSatelliteMode==1?"PRESS  Signal bars / BACK Tools":"PRESS  Sky plot / BACK Tools");
 if(!gpsPixels){deviceBody("Satellite chart memory unavailable",peripheralOffset);return;}
 for(int y=0;y<GPS_HEIGHT;y++)for(int x=0;x<GPS_WIDTH;x++)gpsPixels[y*(gpsStride/2)+x]=gps565(PANEL);
 lv_obj_remove_flag(gpsCanvas,LV_OBJ_FLAG_HIDDEN);
 if(gpsSatelliteMode==1){int plotted=0;
  gpsCircle(57,50,40,LINE);gpsCircle(57,50,20,LINE);gpsCircle(57,50,1,MUTED,true);
  for(int i=-40;i<=40;i++){gpsPixel(57+i,50,LINE);gpsPixel(57,50+i,LINE);}for(auto object:gpsCompass)lv_obj_remove_flag(object,LV_OBJ_FLAG_HIDDEN);
  // All fresh satellites are plotted; only the selected point gets a text tag
  // to avoid unreadable overlapping labels. The right list labels five at once.
  for(int pass=0;pass<2;pass++)for(int i=0;i<gpsSkyCount;i++){
   if((i==gpsSkySelected)!=(pass==1))continue;auto &sat=gpsSkySatellites[i];if(!gpsSatelliteAngles(sat))continue;
   int x,y;if(!gpsProjectSatellite(sat.azimuth,sat.elevation,x,y))continue;++plotted;
   uint32_t color=gpsSatelliteUsed(sat)?GREEN:sat.has_cn0&&sat.cn0>0?AMBER:MUTED;
   gpsCircle(x,y,i==gpsSkySelected?4:2,color,true);
   if(i==gpsSkySelected){gpsCircle(x,y,6,WHITE);lv_obj_set_pos(gpsSelectedLabel,132+constrain(x+7,13,77),82+constrain(y-12,12,81));labelText(gpsSelectedLabel,gpsSatelliteName(sat).c_str());lv_obj_remove_flag(gpsSelectedLabel,LV_OBJ_FLAG_HIDDEN);}
  }
  if(!plotted)lv_obj_remove_flag(gpsSkyNote,LV_OBJ_FLAG_HIDDEN);
 }
 int start=constrain(gpsSkySelected-2,0,max(0,gpsSkyCount-5));
 for(int row=0;row<5&&start+row<gpsSkyCount;row++){
  int index=start+row;auto &sat=gpsSkySatellites[index];bool selected=index==gpsSkySelected;int y=87+row*17;
  lv_obj_set_pos(gpsNames[row],gpsSatelliteMode==1?253:136,y);lv_obj_set_width(gpsNames[row],gpsSatelliteMode==1?112:110);
  lv_obj_set_pos(gpsMetrics[row],gpsSatelliteMode==1?365:375,y);lv_obj_set_width(gpsMetrics[row],gpsSatelliteMode==1?99:89);
  String state=gpsSatelliteUsed(sat)?" FIX":sat.has_cn0&&sat.cn0>0?" SIG":" --";
  labelText(gpsNames[row],((selected?"> ":"  ")+gpsSatelliteName(sat)+state).c_str());
  labelText(gpsMetrics[row],(sat.has_cn0?String(sat.cn0)+" dB-Hz":"-- dB-Hz").c_str());
  lv_obj_set_style_text_color(gpsNames[row],lv_color_hex(selected?AMBER:gpsSatelliteUsed(sat)?GREEN:WHITE),0);
  lv_obj_remove_flag(gpsNames[row],LV_OBJ_FLAG_HIDDEN);lv_obj_remove_flag(gpsMetrics[row],LV_OBJ_FLAG_HIDDEN);
  if(gpsSatelliteMode==2){int length=sat.has_cn0?constrain(int(sat.cn0),0,50)*116/50:0;for(int dy=0;dy<7;dy++)for(int dx=0;dx<116;dx++)gpsPixel(116+dx,8+row*17+dy,dx<length?(gpsSatelliteUsed(sat)?GREEN:AMBER):LINE);}
 }
 if(!gpsSkyCount){lv_obj_set_pos(gpsNames[0],gpsSatelliteMode==1?253:139,102);lv_obj_set_width(gpsNames[0],gpsSatelliteMode==1?210:315);labelText(gpsNames[0],"Waiting for satellite reports");lv_obj_remove_flag(gpsNames[0],LV_OBJ_FLAG_HIDDEN);labelText(notice,"Use a clear sky view / no synthetic satellites");}
 else{auto &sat=gpsSkySatellites[gpsSkySelected];String detail=String(GPS::systemName(sat.system))+" / PRN "+String(sat.prn)+" / "+(gpsSatelliteAngles(sat)?"Az "+String(sat.azimuth)+" / El "+String(sat.elevation):"Angles unavailable");labelText(notice,detail.c_str());}
 lv_obj_invalidate(gpsCanvas);
}
