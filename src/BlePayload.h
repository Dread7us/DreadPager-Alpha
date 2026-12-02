#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
// Advertising formats adapted from ESP32Marauder WiFiScan.cpp, MIT.
// Copyright (c) 2020 Just Call Me Koko; see lib/MarauderCore/LICENSE.
namespace dreadble {
enum Preset { WINDOWS, MACOS, ANDROID, IOS, ALL, PRESET_COUNT };
inline const char *name(int preset){const char *names[]={"Windows","macOS / Apple","Android","iOS / Apple","All presets"};return preset>=0&&preset<PRESET_COUNT?names[preset]:"Invalid";}
inline size_t payload(int preset,uint32_t sequence,uint8_t *out,size_t capacity){
 uint8_t data[31]={};size_t n=0;
 if(preset==ALL)preset=sequence%4;
 if(preset==WINDOWS){
  // Microsoft Swift Pair; a conspicuous local test name, no identity spoofing.
  const char *label="DreadPager Test";size_t len=strlen(label);
  const uint8_t header[]={uint8_t(6+len),0xff,0x06,0x00,0x03,0x00,0x80};
  memcpy(data,header,sizeof(header));memcpy(data+sizeof(header),label,len);n=sizeof(header)+len;
 }else if(preset==MACOS||preset==IOS){
  // Well-formed Apple Nearby Action; no malformed continuation/crash payload.
  const uint8_t apple[]={0x0a,0xff,0x4c,0x00,0x0f,0x05,0xc0,0x09,0,0,0};
  memcpy(data,apple,sizeof(apple));n=sizeof(apple);
  data[8]=uint8_t(sequence);data[9]=uint8_t(sequence>>8);data[10]=uint8_t(sequence>>16);
 }else if(preset==ANDROID){
  if(sequence&1){const uint8_t samsung[]={14,0xff,0x75,0x00,0x01,0x00,0x02,0x00,0x01,0x01,0xff,0x00,0x00,0x43,0x1a};memcpy(data,samsung,sizeof(samsung));n=sizeof(samsung);}
  else{const uint8_t google[]={3,0x03,0x2c,0xfe,6,0x16,0x2c,0xfe,0x00,0xb7,0x27,2,0x0a,0};memcpy(data,google,sizeof(google));n=sizeof(google);}
 }
 if(!n||capacity<n||!out)return 0;memcpy(out,data,n);return n;
}
}
