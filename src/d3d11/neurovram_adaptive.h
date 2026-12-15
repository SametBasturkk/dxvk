#pragma once
#include "neurovram_mode6.h"
namespace dxvk::neurovram {
inline bool channelBlock(const uint8_t* values,uint8_t* out) {
  unsigned lo=255,hi=0;
  for(unsigned i=0;i<16;i++){lo=std::min(lo,unsigned(values[i]));hi=std::max(hi,unsigned(values[i]));}
  unsigned p[8]={hi,lo};
  if(hi==lo){out[0]=hi;out[1]=lo;std::memset(out+2,0,6);return true;}
  for(unsigned i=1;i<=6;i++)p[i+1]=((7-i)*hi+i*lo)/7;
  uint64_t bits=0;unsigned total=0;
  for(unsigned i=0;i<16;i++){unsigned best=~0u,k=0;for(unsigned j=0;j<8;j++){int d=int(values[i])-int(p[j]);unsigned e=d*d;if(e<best){best=e;k=j;}}total+=best;bits|=uint64_t(k)<<(3*i);}
  if(total>164)return false;
  out[0]=hi;out[1]=lo;for(unsigned i=0;i<6;i++)out[i+2]=bits>>(8*i);return true;
}
inline bool rgbaBlock(const uint8_t* rgba,uint8_t* out) {
  // Encode opaque RGBA as a synthetic BC7 mode 6 block only when endpoints
  // and interpolation reproduce the original exactly is unnecessarily restrictive.
  // Use direct RGB565 min/max instead.
  unsigned lo[3]={255,255,255},hi[3]={0,0,0};
  for(unsigned i=0;i<16;i++){if(rgba[4*i+3]!=255)return false;for(unsigned c=0;c<3;c++){lo[c]=std::min(lo[c],unsigned(rgba[4*i+c]));hi[c]=std::max(hi[c],unsigned(rgba[4*i+c]));}}
  auto pack=[](const unsigned* e){return uint16_t(((e[0]*31+127)/255)<<11|((e[1]*63+127)/255)<<5|((e[2]*31+127)/255));};
  uint16_t a=pack(hi),b=pack(lo);if(a==b){if(a<65535)++a;else --b;}
  unsigned p[4][3];for(unsigned i=0;i<2;i++){unsigned v=i?b:a,r=v>>11,g=(v>>5)&63,z=v&31;p[i][0]=(r<<3)|(r>>2);p[i][1]=(g<<2)|(g>>4);p[i][2]=(z<<3)|(z>>2);}
  for(unsigned c=0;c<3;c++){p[2][c]=(2*p[0][c]+p[1][c])/3;p[3][c]=(p[0][c]+2*p[1][c])/3;}
  uint32_t bits=0;unsigned total=0;for(unsigned i=0;i<16;i++){unsigned best=~0u,k=0;for(unsigned j=0;j<4;j++){unsigned e=0;for(unsigned c=0;c<3;c++){int d=int(rgba[4*i+c])-int(p[j][c]);e+=d*d;}if(e<best){best=e;k=j;}}total+=best;bits|=k<<(2*i);}
  if(total>494)return false;out[0]=a;out[1]=a>>8;out[2]=b;out[3]=b>>8;for(unsigned i=0;i<4;i++)out[4+i]=bits>>(8*i);return true;
}
}
