// PrintWindow con un limite di tempo. PrintWindow manda un messaggio alla finestra e aspetta la sua risposta senza
// limite: con un'app bloccata o lentissima fermerebbe tutto FluidWin (dock, capsule, animazioni). La fa un thread a
// parte; se entro 'limite' ms non ha finito si rinuncia, e il thread finisce da solo quando l'app risponde,
// liberando tutto lui. Con un'app che Windows da' gia' per bloccata ("Non risponde") non si prova nemmeno.
#pragma once
#include "tlauncher_identity.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "pool.h"
#include "gpu.h"
#include "viva.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <new>
#include <vector>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <atomic>
#include <cstdint>

namespace stampa {

// Shared, bounded last-valid images from the accepted capture/motion pipeline.
// Retention exists only while Stage requests it; no capture session is added.
struct SavedImage {DWORD pid=0,tid=0;uint64_t generation=0;int w=0,h=0;ULONGLONG at=0;std::vector<UINT> pixels;};
inline std::atomic<bool> keepSnapshots{false};inline std::mutex savedMutex;
inline std::unordered_map<HWND,std::shared_ptr<const SavedImage>> saved;
inline std::unordered_map<HWND,uint64_t> generations;inline uint64_t nextGeneration=0;
inline uint64_t generation(HWND h){std::lock_guard<std::mutex> lock(savedMutex);auto& id=generations[h];if(!id)id=++nextGeneration;return id;}
inline void retain(bool enabled){keepSnapshots=enabled;if(!enabled){std::lock_guard<std::mutex> lock(savedMutex);saved.clear();generations.clear();}}
inline void forget(HWND h){std::lock_guard<std::mutex> lock(savedMutex);saved.erase(h);generations.erase(h);}
inline std::shared_ptr<const SavedImage> lastImage(HWND h){
    std::lock_guard<std::mutex> lock(savedMutex);auto i=saved.find(h);return i==saved.end()?nullptr:i->second;
}
inline bool remember(HWND hwnd,DWORD pid,DWORD tid,uint64_t token,int w,int h,const UINT* pixels,size_t stride=0,bool blackIsValid=false,const std::atomic<bool>* canceled=nullptr){
    if(!keepSnapshots||!pixels||w<=0||h<=0||!token)return false;
    DWORD current=0;if(GetWindowThreadProcessId(hwnd,&current)!=tid||pid!=current)return false;
    auto image=std::make_shared<SavedImage>();image->pid=pid;image->tid=tid;image->generation=token;image->at=GetTickCount64();
    const double scale=std::min({1.,1280./w,800./h});image->w=std::max(1,int(w*scale));image->h=std::max(1,int(h*scale));image->pixels.resize(size_t(image->w)*image->h);
    if(!stride)stride=w;
    bool colored=false;
    for(int y=0;y<image->h;++y) for(int x=0;x<image->w;++x){
        // Integrate the source footprint in linear light before encoding BGRA.
        const double left=double(x)*w/image->w,right=double(x+1)*w/image->w;
        const double top=double(y)*h/image->h,bottom=double(y+1)*h/image->h;
        double weight=0, sum[3]{};
        static const auto linear=[]{
            std::array<double,256> table{};
            for(int i=0;i<256;++i){const double c=i/255.;table[i]=c<=.04045?c/12.92:std::pow((c+.055)/1.055,2.4);}
            return table;
        }();
        for(int sy=int(top);sy<std::min(h,int(std::ceil(bottom)));++sy)
            for(int sx=int(left);sx<std::min(w,int(std::ceil(right)));++sx){
                const double area=(std::min(right,sx+1.)-std::max(left,double(sx)))*
                                  (std::min(bottom,sy+1.)-std::max(top,double(sy)));
                const UINT c=pixels[size_t(sy)*stride+sx];colored|=(c&0xffffff)!=0;
                for(int channel=0;channel<3;++channel)sum[channel]+=area*linear[(c>>(channel*8))&255];
                weight+=area;
            }
        UINT c=0xff000000;
        for(int channel=0;channel<3;++channel){
            const double v=sum[channel]/weight;
            const double srgb=v<=.0031308?12.92*v:1.055*std::pow(v,1./2.4)-.055;
            c|=UINT(std::clamp(std::lround(srgb*255),0L,255L))<<(channel*8);
        }
        image->pixels[size_t(y)*image->w+x]=c;
    }
    if(!colored&&!blackIsValid)return false;
    std::lock_guard<std::mutex> lock(savedMutex);auto id=generations.find(hwnd);if((canceled&&canceled->load())||!keepSnapshots||id==generations.end()||id->second!=token)return false;saved[hwnd]=std::move(image);
    size_t bytes=0;for(const auto& v:saved)bytes+=v.second->pixels.size()*4;
    while(bytes>16*1024*1024&&!saved.empty()){
        auto old=saved.end();bool oldMinimized=false;
        for(auto it=saved.begin();it!=saved.end();++it){
            const bool minimized=IsIconic(it->first)!=FALSE;
            if(old==saved.end()||(oldMinimized&&!minimized)||
                (oldMinimized==minimized&&it->second->at<old->second->at)){
                old=it;oldMinimized=minimized;
            }
        }
        const auto& src=*old->second;
        if(oldMinimized&&std::max(src.w,src.h)>320){
            auto compact=std::make_shared<SavedImage>();
            compact->pid=src.pid;compact->tid=src.tid;compact->generation=src.generation;
            compact->at=src.at;
            const double scale=320./std::max(src.w,src.h);
            compact->w=std::max(1,int(src.w*scale));compact->h=std::max(1,int(src.h*scale));
            compact->pixels.resize(size_t(compact->w)*compact->h);
            for(int y=0;y<compact->h;++y)for(int x=0;x<compact->w;++x){
                unsigned sum[3]{},n=0;
                for(int sy=y*src.h/compact->h;sy<(y+1)*src.h/compact->h;++sy)
                    for(int sx=x*src.w/compact->w;sx<(x+1)*src.w/compact->w;++sx){
                        const auto pixel=src.pixels[size_t(sy)*src.w+sx];++n;
                        for(int i=0;i<3;++i)sum[i]+=(pixel>>(8*i))&255;
                    }
                compact->pixels[size_t(y)*compact->w+x]=0xff000000|(sum[0]/n)|((sum[1]/n)<<8)|((sum[2]/n)<<16);
            }
            bytes-=(src.pixels.size()-compact->pixels.size())*4;
            old->second=std::move(compact);
        }else{bytes-=src.pixels.size()*4;saved.erase(old);}
    }
    return true;
}
struct Lavoro { HWND h; int w, hh; std::vector<UINT> px; BOOL ok; HANDLE fatto; LONG rif; DWORD pid=0,tid=0;uint64_t generation=0; bool snapshotOnly=false,wgc=false;std::atomic<bool> canceled{false};const char* outcome="no-frame";const char* backend="none";HRESULT wgcStatus=E_PENDING; };

// Finestre con una foto ancora in corso (thread fermo dentro PrintWindow perche' l'app non risponde): finche' non
// finisce non se ne avvia un'altra, altrimenti thread e memoria (una DIB grande quanto la finestra per ognuno) si
// accumulerebbero. (Mai liberato: un thread fermo puo' finire anche durante la chiusura di FluidWin)
struct InCorso { CRITICAL_SECTION cs; std::vector<HWND> h,snapshots; InCorso() { InitializeCriticalSection(&cs); } };
inline InCorso& inCorso() { static InCorso* i = new InCorso; return *i; }
inline bool prenota(HWND h,bool snapshot=false) {
    InCorso& c = inCorso(); EnterCriticalSection(&c.cs);
    const bool libera = (!snapshot||c.snapshots.size()<2)&&std::find(c.h.begin(), c.h.end(), h) == c.h.end();
    if (libera){c.h.push_back(h);if(snapshot)c.snapshots.push_back(h);}
    LeaveCriticalSection(&c.cs);
    return libera;
}
inline void libera(HWND h) {
    InCorso& c = inCorso(); EnterCriticalSection(&c.cs);
    c.h.erase(std::remove(c.h.begin(), c.h.end(), h), c.h.end());
    std::erase(c.snapshots,h);
    LeaveCriticalSection(&c.cs);
}

// chi finisce per ultimo (thread o chiamante) libera
inline void lascia(Lavoro* l) { if (InterlockedDecrement(&l->rif) == 0) { CloseHandle(l->fatto); delete l; } }

inline bool captureWgc(Lavoro& l) {
    const HRESULT apartment=RoInitialize(RO_INIT_MULTITHREADED);
    if(FAILED(apartment)){l.wgcStatus=apartment;return false;}
    struct Apartment {~Apartment(){RoUninitialize();}} cleanup;
    const auto& graphics=gpu::condivisa();
    viva::Cattura capture;
    if(!capture.avvia(graphics.dev,l.h,12000000)){l.wgcStatus=E_NOTIMPL;return false;}
    const int w=capture.larghezza(),h=capture.altezza();
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=w;desc.Height=h;desc.MipLevels=1;desc.ArraySize=1;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;
    desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* texture=nullptr;
    l.wgcStatus=graphics.dev->CreateTexture2D(&desc,nullptr,&texture);if(FAILED(l.wgcStatus))return false;
    struct Texture {ID3D11Texture2D* value;~Texture(){value->Release();}} release{texture};
    const ULONGLONG deadline=GetTickCount64()+250;
    bool copied=false;
    int width=0,height=0;
    while(!l.canceled.load()&&GetTickCount64()<deadline){
        if(IsIconic(l.h))break;
        if(!copied){
            copied=capture.copia(graphics.ctx,texture,0,0,{0,0,w,h},&width,&height);
            if(copied){
                capture.ferma();
                if(width!=w||height!=h)break;
                graphics.ctx->Flush();
            }
        }
        if(copied){
            D3D11_MAPPED_SUBRESOURCE mapped{};
            const HRESULT hr=graphics.ctx->Map(texture,0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&mapped);
            if(SUCCEEDED(hr)){
                struct Mapping {ID3D11DeviceContext* ctx;ID3D11Texture2D* tex;~Mapping(){ctx->Unmap(tex,0);}} unmap{graphics.ctx,texture};
                return remember(l.h,l.pid,l.tid,l.generation,width,height,static_cast<const UINT*>(mapped.pData),mapped.RowPitch/4,true,&l.canceled);
            }
            if(hr!=DXGI_ERROR_WAS_STILL_DRAWING){l.wgcStatus=hr;return false;}
        }
        Sleep(8);
    }
    l.wgcStatus=HRESULT_FROM_WIN32(ERROR_TIMEOUT);return false;
}

inline DWORD WINAPI thread(LPVOID p) {
    Lavoro* l = (Lavoro*)p;
    DWORD affinity=0;
    if(l->snapshotOnly&&GetWindowDisplayAffinity(l->h,&affinity)&&affinity){
        l->outcome="protected";
        libera(l->h);SetEvent(l->fatto);lascia(l);return 0;
    }
    if(l->wgc){
        try{l->backend="WGC";l->ok=captureWgc(*l);if(l->ok)l->outcome="saved";}catch(const std::bad_alloc&){l->wgcStatus=E_OUTOFMEMORY;}
        if(l->ok||l->canceled.load()||IsIconic(l->h)){
            libera(l->h);SetEvent(l->fatto);lascia(l);return 0;
        }
    }
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), l->w, -l->hh, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HDC scr = GetDC(nullptr), mem = CreateCompatibleDC(scr);
    HBITMAP dib = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (dib && bits && mem) {
        HGDIOBJ vecchio = SelectObject(mem, dib);
        l->backend="PrintWindow";
        l->ok = PrintWindow(l->h, mem, PW_RENDERFULLCONTENT);
        GdiFlush();
        // (memoria finita: foto non riuscita invece di un'eccezione che chiuderebbe FluidWin, R20261121-001054-S18)
        if(l->ok && l->snapshotOnly){
            try{l->ok=remember(l->h,l->pid,l->tid,l->generation,l->w,l->hh,static_cast<const UINT*>(bits),0,false,&l->canceled);}
            catch(const std::bad_alloc&){l->ok=FALSE;}
        }
        else if (l->ok) { try { l->px.assign((const UINT*)bits, (const UINT*)bits + (size_t)l->w * l->hh); } catch (const std::bad_alloc&) { l->ok = FALSE; l->px.clear(); } }
        SelectObject(mem, vecchio);
    }
    l->outcome=l->ok?"saved":"no-frame";
    if (dib) DeleteObject(dib);
    if (mem) DeleteDC(mem);
    ReleaseDC(nullptr, scr);
    if(l->ok&&!l->snapshotOnly)try{remember(l->h,l->pid,l->tid,l->generation,l->w,l->hh,l->px.data());}catch(const std::bad_alloc&){}
    libera(l->h);
    SetEvent(l->fatto);
    lascia(l);
    return 0;
}

// Foto in sottofondo: parte adesso e non si aspetta (nullptr = non partita). Poi pronta() a ogni fotogramma e,
// quando lo e', prendi(); se non serve piu', abbandona(). Tutta la finestra (w x hh = GetWindowRect), BGRA
inline Lavoro* avvia(HWND h, int w, int hh, int priorita = THREAD_PRIORITY_NORMAL, bool snapshotOnly = false, bool wgc=false) {
    // (al massimo 8K x 8K: una finestra piu' grande e' un errore o un caso che non vale due copie in memoria)
    if (w <= 0 || hh <= 0 || (long long)w * hh > 7680LL * 4320 * 2 || !IsWindow(h) || IsHungAppWindow(h)) return nullptr;
    if (!prenota(h,snapshotOnly)) return nullptr;   // ce n'e' gia' una ferma su questa finestra
    Lavoro* l = new Lavoro{h, w, hh, {}, FALSE, CreateEventW(nullptr, TRUE, FALSE, nullptr), 2};
    l->snapshotOnly=snapshotOnly;l->wgc=wgc;
    l->tid=GetWindowThreadProcessId(h,&l->pid);if(keepSnapshots)l->generation=generation(h);
    // nel pool di thread (vedi pool.h): "lungo" perche' con un'app bloccata PrintWindow puo' non tornare per molto
    if (!l->fatto || !pool::lancia(thread, l, priorita, true)) { if (l->fatto) CloseHandle(l->fatto); delete l; libera(h); return nullptr; }
    return l;
}
inline bool pronta(Lavoro* l) { return l && WaitForSingleObject(l->fatto, 0) == WAIT_OBJECT_0; }
inline bool prendi(Lavoro* l, std::vector<UINT>& px) {
    if (!l) return false;
    const bool ok = pronta(l) && l->ok && l->px.size() == (size_t)l->w * l->hh;
    if (ok) px.swap(l->px);
    lascia(l);
    return ok;
}
inline void abbandona(Lavoro* l) { if (l) {l->canceled=true;lascia(l);} }   // il thread, se e' ancora fermo, libera lui quando finisce

// Tutta la finestra h (w x hh = GetWindowRect), pixel BGRA riga per riga. false: non riuscita o troppo lenta
inline bool finestra(HWND h, int w, int hh, std::vector<UINT>& px, DWORD limite = 300) {
    Lavoro* l = avvia(h, w, hh, GetThreadPriority(GetCurrentThread()));
    if (!l) return false;
    WaitForSingleObject(l->fatto, limite);
    return prendi(l, px);
}

}  // namespace stampa
