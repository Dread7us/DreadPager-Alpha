#include <cassert>
#include <cstring>
#include "../src/ContextHelp.h"
int main(){
 using namespace dreadhelp;
 const Section sections[]={Section::Settings,Section::Tools,Section::Satellites,Section::Gallery,Section::WiFi,Section::Observer,Section::Alerts};
 const size_t counts[]={13,12,10,6,6,4,7};
 for(size_t i=0;i<7;i++){
  auto c=catalog(sections[i]);assert(c.size==counts[i]);
  for(size_t n=0;n<c.size;n++){const char *text=hint(sections[i],int(n));assert(text&&*text&&strlen(text)<=46);for(const char *p=text;*p;p++)assert(*p>=32&&*p<=126);}
  assert(!strcmp(hint(sections[i],-1),hint(sections[i],int(c.size))));
 }
 assert(catalog(static_cast<Section>(999)).size==0);
 assert(strlen(hint(static_cast<Section>(999),0))>0);
}
