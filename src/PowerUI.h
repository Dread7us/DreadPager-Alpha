#pragma once
lv_obj_t *powerPanel,*powerTitle,*powerText,*powerRows[4],*powerLabels[4];
void createPowerUI(lv_obj_t *root) {
    powerPanel=box(root,126,66,348,129,PANEL,5);
    lv_obj_set_style_border_color(powerPanel,lv_color_hex(AMBER),0);
    powerTitle=label(powerPanel,10,7,326,"POWER",AMBER,&lv_font_montserrat_14);
    powerText=label(powerPanel,10,32,326,"",WHITE,&lv_font_montserrat_12);
    lv_label_set_long_mode(powerText,LV_LABEL_LONG_WRAP);lv_obj_set_height(powerText,88);
    const char *names[]={"Restart","Power off","Screen off","Cancel"};
    for(int i=0;i<4;i++) {
        powerRows[i]=box(powerPanel,7,29+i*23,332,21,0x1D252F,3);
        powerLabels[i]=label(powerRows[i],7,3,312,names[i],WHITE,&lv_font_montserrat_12);
    }
}
void renderPowerUI() {
    if(!powerMenuOpen&&!powerBusy) {lv_obj_add_flag(powerPanel,LV_OBJ_FLAG_HIDDEN);return;}
    lv_obj_remove_flag(powerPanel,LV_OBJ_FLAG_HIDDEN);
    labelText(heading,"DEVICE POWER");labelText(mode,powerBusy?"SAVING":"SELECT");
    labelText(notice,"");
    if(powerBusy) {
        lv_obj_remove_flag(powerText,LV_OBJ_FLAG_HIDDEN);labelText(powerText,powerStatusText.c_str());
        for(auto row:powerRows)lv_obj_add_flag(row,LV_OBJ_FLAG_HIDDEN);
        labelText(navigationHint,"");labelText(footer,"Closing files safely");
    } else {
        lv_obj_add_flag(powerText,LV_OBJ_FLAG_HIDDEN);
        for(int i=0;i<4;i++) {
            bool selected=powerSelection==i;lv_obj_remove_flag(powerRows[i],LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(powerRows[i],lv_color_hex(selected?AMBER:0x1D252F),0);
            lv_obj_set_style_text_color(powerLabels[i],lv_color_hex(selected?BG:WHITE),0);
        }
        labelText(navigationHint,"WHEEL  Select power action");labelText(footer,"PRESS  Confirm / Cancel");
    }
}
