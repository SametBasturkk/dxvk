#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
template<class T> struct P { T* p=nullptr; ~P(){if(p)p->Release();} T** operator&(){return &p;} T* operator->(){return p;} };
void ck(HRESULT h){if(FAILED(h)){fprintf(stderr,"HRESULT %08lx\n",(unsigned long)h);exit(1);}}
LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM a,LPARAM b){if(m==WM_DESTROY){PostQuitMessage(0);return 0;}return DefWindowProcW(w,m,a,b);}
struct V{float x,y,z,u,v;};
int main(int argc,char**argv){
 unsigned count=argc>1?atoi(argv[1]):128; if(!count||count>512)return 2;
 WNDCLASSW wc={};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"NeuroVRAM3D";RegisterClassW(&wc);
 HWND win=CreateWindowW(wc.lpszClassName,L"NeuroVRAM 3D",(WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME|WS_MAXIMIZEBOX))|WS_VISIBLE,50,50,1300,780,nullptr,nullptr,wc.hInstance,nullptr);if(!win)return 1;
 DXGI_SWAP_CHAIN_DESC sd={};sd.BufferDesc.Width=1280;sd.BufferDesc.Height=720;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=1;sd.OutputWindow=win;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 P<ID3D11Device>d;P<ID3D11DeviceContext>c;P<IDXGISwapChain>sc;
 ck(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sd,&sc,&d,nullptr,&c));
 P<IDXGIDevice> dx;ck(d->QueryInterface(__uuidof(IDXGIDevice),(void**)&dx.p));P<IDXGIAdapter> ad;ck(dx->GetAdapter(&ad));P<IDXGIAdapter3> a;ck(ad->QueryInterface(__uuidof(IDXGIAdapter3),(void**)&a.p));
 auto mem=[&](){DXGI_QUERY_VIDEO_MEMORY_INFO i={};ck(a->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&i));return i.CurrentUsage;};
 P<ID3D11Texture2D> back,depth;P<ID3D11RenderTargetView>rt;P<ID3D11DepthStencilView>ds;
 ck(sc->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&back.p));ck(d->CreateRenderTargetView(back.p,nullptr,&rt)); ShowWindow(win,SW_SHOW); UpdateWindow(win);
 if(getenv("NEUROVRAM_CLEAR_TEST")){for(int i=0;i<600;i++){MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)return 0;TranslateMessage(&msg);DispatchMessageW(&msg);}float color[]={0.1f,(i/60)%2?0.8f:0.1f,(i/60)%2?0.1f:0.8f,1};c->OMSetRenderTargets(1,&rt.p,nullptr);c->ClearRenderTargetView(rt.p,color);c->Flush();HRESULT hr=sc->Present(1,0);if(i%60==0){printf("Clear frame %d Present=0x%08lx\n",i,(unsigned long)hr);fflush(stdout);}ck(hr);Sleep(16);}return 0;}
 if(getenv("NEUROVRAM_TRIANGLE_TEST")){
 const char* src="float4 vs(uint id:SV_VertexID):SV_POSITION { return float4(id==0?0:(id==1?0.8:-0.8),id==0?0.8:-0.8,0,1); } float4 ps():SV_TARGET{return float4(1,0.5,0,1);}";
 P<ID3DBlob> v,p; P<ID3D11VertexShader> vs;P<ID3D11PixelShader> ps;
 ck(D3DCompile(src,strlen(src),nullptr,nullptr,nullptr,"vs","vs_5_0",0,0,&v,nullptr));ck(D3DCompile(src,strlen(src),nullptr,nullptr,nullptr,"ps","ps_5_0",0,0,&p,nullptr));
 ck(d->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));ck(d->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
 D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;P<ID3D11RasterizerState> rs;ck(d->CreateRasterizerState(&rd,&rs));
 D3D11_VIEWPORT vp={0,0,1280,720,0,1};
 for(;;){MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)return 0;TranslateMessage(&msg);DispatchMessageW(&msg);}if(GetAsyncKeyState(VK_ESCAPE)&0x8000)return 0;
 float bg[]={0.1f,0.2f,0.5f,1};c->OMSetRenderTargets(1,&rt.p,nullptr);c->ClearRenderTargetView(rt.p,bg);c->RSSetState(rs.p);c->RSSetViewports(1,&vp);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->VSSetShader(vs.p,nullptr,0);c->PSSetShader(ps.p,nullptr,0);c->Draw(3,0);c->Flush();ck(sc->Present(1,0));Sleep(16);}
 }
 D3D11_TEXTURE2D_DESC dd={};dd.Width=1280;dd.Height=720;dd.MipLevels=dd.ArraySize=dd.SampleDesc.Count=1;dd.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;dd.BindFlags=D3D11_BIND_DEPTH_STENCIL;ck(d->CreateTexture2D(&dd,nullptr,&depth));ck(d->CreateDepthStencilView(depth.p,nullptr,&ds));
 const char* shader=R"(cbuffer C:register(b0){float4 pos;float4 rot;} struct I{float3 p:POSITION;float2 uv:TEXCOORD;};struct O{float4 p:SV_POSITION;float2 uv:TEXCOORD;float light:TEXCOORD1;}; O vs(I i){O o;float3 p=float3(i.p.x*rot.x+i.p.z*rot.y,i.p.y,-i.p.x*rot.y+i.p.z*rot.x);o.p=float4(pos.xy+p.xy*pos.zw,0.5+p.z*0.2,1);o.uv=i.uv;o.light=0.35+0.65*saturate(dot(p,normalize(float3(-0.4,0.7,-1))));return o;} Texture2D tex:register(t0);SamplerState samp:register(s0);float4 ps(O i):SV_TARGET{return float4((0.15+0.85*tex.Sample(samp,i.uv).rgb)*i.light,1);})";
 P<ID3DBlob>vsb,psb;ck(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"vs","vs_5_0",0,0,&vsb,nullptr));ck(D3DCompile(shader,strlen(shader),nullptr,nullptr,nullptr,"ps","ps_5_0",0,0,&psb,nullptr));
 P<ID3D11VertexShader>vs;P<ID3D11PixelShader>ps;ck(d->CreateVertexShader(vsb->GetBufferPointer(),vsb->GetBufferSize(),nullptr,&vs));ck(d->CreatePixelShader(psb->GetBufferPointer(),psb->GetBufferSize(),nullptr,&ps));
 D3D11_INPUT_ELEMENT_DESC il[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0}};P<ID3D11InputLayout>layout;ck(d->CreateInputLayout(il,2,vsb->GetBufferPointer(),vsb->GetBufferSize(),&layout));
 std::vector<V> verts;auto point=[](int x,int y){float u=x/32.f,v=y/16.f,t=u*6.2831853f,p=v*3.14159265f;return V{float(sin(p)*cos(t)),float(cos(p)),float(sin(p)*sin(t)),u,v};};
 for(int y=0;y<16;y++)for(int x=0;x<32;x++){auto a=point(x,y),b=point(x+1,y),c=point(x,y+1),e=point(x+1,y+1);verts.insert(verts.end(),{a,b,c,b,e,c});}
 D3D11_BUFFER_DESC bd={};bd.ByteWidth=verts.size()*sizeof(V);bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;D3D11_SUBRESOURCE_DATA vi={verts.data(),0,0};P<ID3D11Buffer>vb,cb;ck(d->CreateBuffer(&bd,&vi,&vb));bd={};bd.ByteWidth=32;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;ck(d->CreateBuffer(&bd,nullptr,&cb));
 D3D11_SAMPLER_DESC ss={};ss.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;ss.AddressU=ss.AddressV=ss.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;ss.MaxLOD=D3D11_FLOAT32_MAX;ss.ComparisonFunc=D3D11_COMPARISON_NEVER;P<ID3D11SamplerState>sam;ss.MaxAnisotropy=1;ck(d->CreateSamplerState(&ss,&sam));
 D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;P<ID3D11RasterizerState>rs;ck(d->CreateRasterizerState(&rd,&rs));
 P<ID3D11Query> fence; D3D11_QUERY_DESC qd={D3D11_QUERY_EVENT,0}; ck(d->CreateQuery(&qd,&fence));
 auto waitGPU=[&](){c->End(fence.p);c->Flush();HRESULT h;while((h=c->GetData(fence.p,nullptr,0,0))==S_FALSE)SwitchToThread();ck(h);};
 waitGPU();auto before=mem();std::vector<ID3D11ShaderResourceView*> views;
 auto enabled=[](const char* name){char value[8]={};return GetEnvironmentVariableA(name,value,sizeof(value))==1 && value[0]=='1';};
 const bool explicitSrv=enabled("NEUROVRAM_VIRTUAL_SRV");
 const bool unique=enabled("NEUROVRAM_UNIQUE_TEXTURES");
 fprintf(stderr,"Generating textures: %u\n",count);
 for(unsigned n=0;n<count;n++){std::vector<std::vector<unsigned char>> m(11);D3D11_SUBRESOURCE_DATA init[11]={};for(unsigned l=0;l<11;l++){unsigned w=1024>>l;m[l].resize(w*w*4);for(unsigned y=0;y<w;y++)for(unsigned x=0;x<w;x++){unsigned X=x<<l,Y=y<<l,k=(y*w+x)*4;unsigned seed=unique?n:0; bool b=((X/32+Y/32+n)%2) ^ (((X/16)*73856093u ^ (Y/16)*19349663u ^ seed*83492791u) >> ((X/32+Y/32)%24)&1u);m[l][k]=b?255:0;m[l][k+1]=b?255:0;m[l][k+2]=b?255:0;m[l][k+3]=255;}init[l]={m[l].data(),w*4,w*w*4};}
 D3D11_TEXTURE2D_DESC td={};td.Width=td.Height=1024;td.MipLevels=11;td.ArraySize=td.SampleDesc.Count=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;P<ID3D11Texture2D>t;ck(d->CreateTexture2D(&td,init,&t));D3D11_SHADER_RESOURCE_VIEW_DESC sv={};sv.Format=td.Format;sv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sv.Texture2D.MipLevels=11;ID3D11ShaderResourceView*v=nullptr;ck(d->CreateShaderResourceView(t.p,explicitSrv?&sv:nullptr,&v));views.push_back(v);fprintf(stderr,"Texture %u/%u ready\n",n+1,count);}
 fprintf(stderr,"Waiting for texture uploads\n");waitGPU();fprintf(stderr,"Starting render loop\n");UINT stride=sizeof(V),offset=0;c->IASetVertexBuffers(0,1,&vb.p,&stride,&offset);c->IASetInputLayout(layout.p);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->VSSetShader(vs.p,nullptr,0);c->PSSetShader(ps.p,nullptr,0);c->VSSetConstantBuffers(0,1,&cb.p);c->PSSetSamplers(0,1,&sam.p);c->RSSetState(rs.p);D3D11_VIEWPORT vp={0,0,1280,720,0,1};c->RSSetViewports(1,&vp);
 using C=std::chrono::steady_clock;auto start=C::now(),measure=start;unsigned frames=0;bool running=true;unsigned cols=unsigned(ceil(sqrt(count*1280.0/720))),rows=(count+cols-1)/cols;
 while(running){MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)running=false;TranslateMessage(&msg);DispatchMessageW(&msg);}if(GetAsyncKeyState(VK_ESCAPE)&0x8000)break;if(!running)break;float t=std::chrono::duration<float>(C::now()-start).count();float clear[]={0.12f,0.22f,0.35f,1};c->OMSetRenderTargets(1,&rt.p,ds.p);c->RSSetViewports(1,&vp);c->ClearRenderTargetView(rt.p,clear);c->ClearDepthStencilView(ds.p,D3D11_CLEAR_DEPTH,1,0);
 for(unsigned n=0;n<count;n++){float k=0.85f/rows;float constants[]={-1+(2.f*(n%cols)+1)/cols,1-(2.f*(n/cols)+1)/rows,k*720/1280,k,float(cos(t+n*.1f)),float(sin(t+n*.1f)),0,0};c->UpdateSubresource(cb.p,0,nullptr,constants,0,0);c->PSSetShaderResources(0,1,&views[n]);c->Draw(verts.size(),0);}c->Flush();HRESULT present=sc->Present(1,0);if(present!=S_OK){fprintf(stderr,"Present status 0x%08lx\n",(unsigned long)present);ck(present);Sleep(16);}frames++;double elapsed=std::chrono::duration<double>(C::now()-measure).count();if(elapsed>=2){char title[256];auto now=mem();snprintf(title,sizeof(title),"NeuroVRAM 3D | %.1f FPS | DXGI %.1f MiB | delta %.1f MiB | %u spheres",frames/elapsed,now/1048576.0,(double(now)-double(before))/1048576.0,count);SetWindowTextA(win,title);puts(title);fflush(stdout);frames=0;measure=C::now();}}
 c->ClearState();for(auto v:views)v->Release();return 0;
}
