#pragma once
#include <cstdint>
#include <algorithm>
#include <cstring>
namespace dxvk::neurovram {
inline bool convertBlock(const uint8_t* src, uint8_t* dst) {
  if ((src[0]&127)!=64) return false;
  unsigned pos=7;
  auto read=[&](unsigned n){unsigned v=0;for(unsigned i=0;i<n;i++,pos++)v|=((src[pos/8]>>(pos%8))&1u)<<i;return v;};
  unsigned ep[2][4];
  for(unsigned c=0;c<4;c++)for(auto& e:ep)e[c]=read(7);
  for(auto& e:ep){unsigned p=read(1);for(auto& c:e)c=c*2+p;}
  if(ep[0][3]!=255||ep[1][3]!=255)return false;
  constexpr unsigned weights[]={0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64};
  unsigned rgb[16][3];
  for(unsigned i=0;i<16;i++){unsigned w=weights[read(i?4:3)];for(unsigned c=0;c<3;c++)rgb[i][c]=(ep[0][c]*(64-w)+ep[1][c]*w+32)/64;}
  auto pack=[](const unsigned* e){return uint16_t(((e[0]*31+127)/255)<<11|((e[1]*63+127)/255)<<5|((e[2]*31+127)/255));};
  uint16_t a=pack(ep[0]),b=pack(ep[1]);if(a<b)std::swap(a,b);if(a==b){if(a<65535)++a;else --b;}
  unsigned p[4][3];
  for(unsigned i=0;i<2;i++){unsigned v=i?b:a;unsigned r=v>>11,g=(v>>5)&63,bl=v&31;p[i][0]=(r<<3)|(r>>2);p[i][1]=(g<<2)|(g>>4);p[i][2]=(bl<<3)|(bl>>2);}
  for(unsigned c=0;c<3;c++){p[2][c]=(2*p[0][c]+p[1][c])/3;p[3][c]=(p[0][c]+2*p[1][c])/3;}
  uint32_t indices=0;unsigned total=0;
  for(unsigned i=0;i<16;i++){unsigned best=~0u,k=0;for(unsigned j=0;j<4;j++){unsigned err=0;for(unsigned c=0;c<3;c++){int d=int(rgb[i][c])-int(p[j][c]);err+=d*d;}if(err<best){best=err;k=j;}}total+=best;indices|=k<<(2*i);}
  if(total>494)return false; // approximately 38 dB per block
  dst[0]=a;dst[1]=a>>8;dst[2]=b;dst[3]=b>>8;for(unsigned i=0;i<4;i++)dst[4+i]=indices>>(8*i);
  return true;
}
}
