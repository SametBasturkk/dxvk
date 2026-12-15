#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstdint>
#include <cstring>
template<class T> struct Ptr { T* p=nullptr; ~Ptr(){if(p)p->Release();} T** operator&(){return &p;} T* operator->(){return p;} };
void check(HRESULT h){if(FAILED(h)){std::fprintf(stderr,"HRESULT %08lx\n",(unsigned long)h);std::exit(1);}}
using Clock=std::chrono::steady_clock;
int main(int argc,char** argv){
 unsigned count=argc>1?std::atoi(argv[1]):128;
 if(!count||count>512)return 2;
 constexpr unsigned W=1024;
 Ptr<ID3D11Device> dev;Ptr<ID3D11DeviceContext> ctx;
 check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx));
 Ptr<IDXGIDevice> dx;check(dev->QueryInterface(__uuidof(IDXGIDevice),(void**)&dx.p));
 Ptr<IDXGIAdapter> ad;check(dx->GetAdapter(&ad));
 Ptr<IDXGIAdapter3> ad3;check(ad->QueryInterface(__uuidof(IDXGIAdapter3),(void**)&ad3.p));
 auto memory=[&](){DXGI_QUERY_VIDEO_MEMORY_INFO i={};check(ad3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&i));return i.CurrentUsage;};
 auto wait=[&](){Ptr<ID3D11Query> q;D3D11_QUERY_DESC d={D3D11_QUERY_EVENT,0};check(dev->CreateQuery(&d,&q));ctx->End(q.p);ctx->Flush();while(ctx->GetData(q.p,nullptr,0,0)==S_FALSE)Sleep(1);};
 const char* code="Texture2D<float4> tex:register(t0); RWTexture2D<float4> dst:register(u0); [numthreads(8,8,1)] void main(uint3 id:SV_DispatchThreadID){uint w,h;tex.GetDimensions(w,h);dst[id.xy]=tex.Load(int3(id.xy*uint2(w,h)/1024,0));}";
 Ptr<ID3DBlob> blob,err;check(D3DCompile(code,strlen(code),nullptr,nullptr,nullptr,"main","cs_5_0",0,0,&blob,&err));
 Ptr<ID3D11ComputeShader> cs;check(dev->CreateComputeShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&cs));
 D3D11_TEXTURE2D_DESC od={};od.Width=W;od.Height=W;od.MipLevels=1;od.ArraySize=1;od.Format=DXGI_FORMAT_R8G8B8A8_UNORM;od.SampleDesc.Count=1;od.BindFlags=D3D11_BIND_UNORDERED_ACCESS;
 Ptr<ID3D11Texture2D> output;check(dev->CreateTexture2D(&od,nullptr,&output));
 Ptr<ID3D11UnorderedAccessView> uav;check(dev->CreateUnorderedAccessView(output.p,nullptr,&uav));
 std::vector<ID3D11Texture2D*> textures;std::vector<ID3D11ShaderResourceView*> views;
 std::vector<uint8_t> data(W*W*4);uint64_t payload=0;unsigned converted=0;
 wait();auto before=memory();auto start=Clock::now();
 for(unsigned n=0;n<count;n++){
  unsigned channels=n%4==0?1:n%4==1?2:4;
  for(unsigned y=0;y<W;y++)for(unsigned x=0;x<W;x++){
   unsigned k=(y*W+x)*channels;unsigned v=((x/16+y/16+n)%2)*255;
   for(unsigned c=0;c<channels;c++)data[k+c]=v;
   if(channels==4)data[k+3]=n%4==3?128:255;
  }
  D3D11_TEXTURE2D_DESC d=od;d.Format=channels==1?DXGI_FORMAT_R8_UNORM:channels==2?DXGI_FORMAT_R8G8_UNORM:DXGI_FORMAT_R8G8B8A8_UNORM;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.Usage=D3D11_USAGE_IMMUTABLE;
  d.MipLevels=11;
  std::vector<std::vector<uint8_t>> mipData(11);
  D3D11_SUBRESOURCE_DATA init[11]={};
  for(unsigned m=0;m<11;m++){
    unsigned w=W>>m;
    mipData[m].resize(w*w*channels);
    for(unsigned y=0;y<w;y++)for(unsigned x=0;x<w;x++)
      std::memcpy(mipData[m].data()+(y*w+x)*channels,data.data()+((y<<m)*W+(x<<m))*channels,channels);
    init[m]={mipData[m].data(),w*channels,w*w*channels};
  }
  ID3D11Texture2D* t=nullptr;check(dev->CreateTexture2D(&d,init,&t));textures.push_back(t);
  D3D11_TEXTURE2D_DESC actual;t->GetDesc(&actual);converted+=actual.Format!=d.Format;
  for(unsigned m=0;m<actual.MipLevels;m++){
    unsigned w=actual.Width>>m;if(!w)w=1;
    unsigned blocks=(w+3)/4;
    payload+=actual.Format==DXGI_FORMAT_BC1_UNORM||actual.Format==DXGI_FORMAT_BC4_UNORM?blocks*blocks*8:actual.Format==DXGI_FORMAT_BC5_UNORM?blocks*blocks*16:w*w*channels;
  }
  ID3D11ShaderResourceView* v=nullptr;check(dev->CreateShaderResourceView(t,nullptr,&v));views.push_back(v);
 }
 wait();double upload=std::chrono::duration<double,std::milli>(Clock::now()-start).count();auto after=memory();
 ctx->CSSetShader(cs.p,nullptr,0);ctx->CSSetUnorderedAccessViews(0,1,&uav.p,nullptr);
 auto run=[&](){for(auto v:views){ctx->CSSetShaderResources(0,1,&v);ctx->Dispatch(W/8,W/8,1);}wait();};
 run();start=Clock::now();for(int i=0;i<5;i++)run();double sample=std::chrono::duration<double,std::milli>(Clock::now()-start).count()/5;
 std::printf("{\"textures\":%u,\"converted\":%u,\"payload_bytes\":%llu,\"local_before\":%llu,\"local_after\":%llu,\"upload_ms\":%.3f,\"sampling_pass_ms\":%.3f}\n",count,converted,(unsigned long long)payload,(unsigned long long)before,(unsigned long long)after,upload,sample);
 ctx->ClearState();for(auto v:views)v->Release();for(auto t:textures)t->Release();return 0;
}
