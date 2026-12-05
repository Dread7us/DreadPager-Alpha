// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "DiscoveryWire.h"
namespace dreadlink {
struct HttpRequest {char method[5]={},target[96]={},token[33]={};size_t contentLength=0;bool authenticated=false,hexBody=false,hexResponse=false;};
inline bool asciiEqual(const char *p,size_t n,const char *s){if(strlen(s)!=n)return false;for(size_t i=0;i<n;i++){char a=p[i],b=s[i];if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;if(a!=b)return false;}return true;}
inline bool tokenEqual(const char *a,const char *b){if(strlen(a)!=32||strlen(b)!=32)return false;volatile uint8_t delta=0;for(unsigned i=0;i<32;i++)delta=uint8_t(delta|uint8_t(a[i]^b[i]));return delta==0;}
inline bool unsignedText(const char *text,size_t n,uint32_t &out,uint32_t limit){if(!n)return false;uint32_t value=0;for(size_t i=0;i<n;i++){if(text[i]<'0'||text[i]>'9')return false;unsigned d=unsigned(text[i]-'0');if(value>limit/10||(value==limit/10&&d>limit%10))return false;value=value*10+d;}out=value;return true;}
inline bool parseHttp(const char *data,size_t bytes,const char *expectedToken,HttpRequest &out){
 out=HttpRequest();if(!data||bytes<4||bytes>768||memcmp(data+bytes-4,"\r\n\r\n",4))return false;
 for(size_t i=0;i<bytes;i++)if(data[i]!='\r'&&data[i]!='\n'&&(uint8_t(data[i])<32||uint8_t(data[i])>126))return false;
 size_t end=0;while(end+1<bytes&&memcmp(data+end,"\r\n",2))++end;if(end+1>=bytes)return false;
 const char *space=(const char*)memchr(data,' ',end);if(!space)return false;size_t method=size_t(space-data);if(!((method==3&&!memcmp(data,"GET",3))||(method==4&&!memcmp(data,"POST",4))))return false;
 const char *second=(const char*)memchr(space+1,' ',size_t(data+end-space-1));if(!second)return false;size_t target=size_t(second-space-1);if(!target||target>=sizeof(out.target))return false;
 if(size_t(data+end-second-1)!=8||(memcmp(second+1,"HTTP/1.1",8)&&memcmp(second+1,"HTTP/1.0",8)))return false;
 memcpy(out.method,data,method);memcpy(out.target,space+1,target);
 bool auth=false,length=false,type=false,accept=false;size_t at=end+2;
 while(at+2<bytes){end=at;while(end+1<bytes&&memcmp(data+end,"\r\n",2))++end;if(end+1>=bytes||end==at)return false;
  const char *colon=(const char*)memchr(data+at,':',end-at);if(!colon||colon==data+at||data[at]==' ')return false;size_t name=size_t(colon-data-at);for(size_t i=0;i<name;i++)if(!((data[at+i]>='a'&&data[at+i]<='z')||(data[at+i]>='A'&&data[at+i]<='Z')||data[at+i]=='-'))return false;
  const char *v=colon+1;while(v<data+end&&*v==' ')++v;size_t n=size_t(data+end-v);while(n&&v[n-1]==' ')--n;
  if(asciiEqual(data+at,name,"authorization")){if(auth||n!=39||!asciiEqual(v,6,"Bearer")||v[6]!=' ')return false;memcpy(out.token,v+7,32);auth=true;}
  else if(asciiEqual(data+at,name,"content-length")){uint32_t size;if(length||!unsignedText(v,n,size,DL_MAX_FRAME*2))return false;out.contentLength=size;length=true;}
  else if(asciiEqual(data+at,name,"content-type")){if(type)return false;type=true;out.hexBody=asciiEqual(v,n,"application/vnd.dreadlink.hex");if(out.method[0]!='G'&&!out.hexBody&&!asciiEqual(v,n,"application/octet-stream"))return false;}
  else if(asciiEqual(data+at,name,"accept")){if(accept)return false;accept=true;out.hexResponse=asciiEqual(v,n,"application/vnd.dreadlink.hex");}
  else if(asciiEqual(data+at,name,"transfer-encoding")||asciiEqual(data+at,name,"expect"))return false;
  at=end+2;
 }
 if(at!=bytes-2||!length||(out.method[0]=='G'&&out.contentLength)||(out.method[0]=='P'&&out.contentLength<(out.hexBody?16U:8U))||out.contentLength>(out.hexBody?DL_MAX_FRAME*2:DL_MAX_FRAME)||(out.hexBody&&(out.contentLength&1)))return false;
 if(out.hexBody)out.hexResponse=true;
 out.authenticated=auth&&tokenEqual(out.token,expectedToken);return true;
}
}
