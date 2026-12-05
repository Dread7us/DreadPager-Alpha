// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include "../src/DiscoveryWire.h"
int main(void){dl_record a={0},b={0};strcpy(a.name,"Test fixture");a.count=1;a.ids[0].kind=0;strcpy(a.ids[0].value,"02:00:00:00:00:01");uint8_t bytes[DL_MAX_PAYLOAD];dl_writer w={bytes,sizeof(bytes),0,1};dl_write_record(&w,&a);assert(w.ok);dl_reader r={bytes,w.at,0,1};assert(dl_read_record(&r,&b)&&!strcmp(a.name,b.name));return 0;}
