// Native Stage: Dock owns inventory and activation. No foreign HWND placement/focus
// changes during hover; DWM owns live thumbnails, stampa owns asynchronous snapshots.
#pragma once
#include "motion.h"
#include "vetro.h"
#include "menu.h"
#include "stampa.h"
#include <windowsx.h>
#include <shellapi.h>
#include <memory>
#include <array>
#include <unordered_map>
#include <utility>

namespace stage {
struct Settings {
    bool enabled = false, perspective = false, autoHide = false, peek = true;
    bool peekLive = true, peekAnimation = true, clickActivate = true;
    int background = 0, railOpacity = 0, cardOpacity = 12, reserveWidth = 240;
    bool reserve = false;
    uint32_t backgroundColor = 0x18202B;
    int monitor = 0, right = 0, height = 126, spacing = 12, opacity = 95;
    int peekDelay = 450, peekSize = 640, edgeGap = 12;
    std::wstring display;
    bool operator==(const Settings&) const = default;
};
struct Window {
    HWND hwnd = nullptr;
    DWORD pid = 0, tid = 0;
    std::wstring identity, name, icon;
    uint64_t generation=0;
    bool valid() const {
        DWORD p = 0;
        const DWORD t = GetWindowThreadProcessId(hwnd, &p);
        return t && p == pid && t == tid && IsWindow(hwnd)&&(!generation||generation==stampa::generation(hwnd));
    }
};
inline RECT aspectFit(int width, int height, RECT box, bool enlarge = true) {
    if (width <= 0 || height <= 0 || IsRectEmpty(&box)) return {};
    double s = std::min(double(box.right-box.left)/width, double(box.bottom-box.top)/height);
    if (!enlarge) s = std::min(1.0, s);
    const LONG w = std::max(1L, LONG(std::lround(width*s))), h = std::max(1L, LONG(std::lround(height*s)));
    const LONG x = box.left + (box.right-box.left-w)/2, y = box.top + (box.bottom-box.top-h)/2;
    return {x,y,x+w,y+h};
}

struct Projection {
    RECT bounds;
    bool right;
    // Legacy Stage: 28-degree yaw, camera distance 1.75 card widths.
    static constexpr float depth=.30984f;
    float yaw=depth;
    D2D1_POINT_2F project(float u,float v) const {
        const float across=right?1-u:u;
        const float scale=1/(1+yaw*across);
        const float x=across*(1+yaw)*scale;
        return {bounds.left+(right?1-x:x)*(bounds.right-bounds.left),
                bounds.top+(.5f+(v-.5f)*scale)*(bounds.bottom-bounds.top)};
    }
    bool hit(POINT point) const {
        if(!PtInRect(&bounds,point))return false;
        const float x=float(point.x-bounds.left)/(bounds.right-bounds.left);
        const float across=right?1-x:x;
        const float u=across/(1+yaw-yaw*across);
        const float y=float(point.y-bounds.top)/(bounds.bottom-bounds.top);
        return std::abs(y-.5f)*(1+yaw*u)<=.5f;
    }
    ID2D1PathGeometry* shape(ID2D1Factory* factory) const {
        ID2D1PathGeometry* path=nullptr;
        ID2D1GeometrySink* sink=nullptr;
        if(FAILED(factory->CreatePathGeometry(&path)))return nullptr;
        if(FAILED(path->Open(&sink))){path->Release();return nullptr;}
        sink->BeginFigure(project(0,0),D2D1_FIGURE_BEGIN_FILLED);
        const D2D1_POINT_2F outline[]{project(1,0),project(1,1),project(0,1)};
        sink->AddLines(outline,3);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        const HRESULT result=sink->Close();
        sink->Release();
        if(FAILED(result)){path->Release();return nullptr;}
        return path;
    }
};

class Manager {
    struct Card {
        std::vector<Window> windows;
        size_t current = 0;
        RECT rect{},fromRect{},targetRect{};
        double reflowAt=0, switchAt=0;
        size_t previousSelection=0;
        float switchAmount(double now)const{
            return switchAt&&motion::enabled()?float(1-vetro::uscita(std::clamp((now-switchAt)/.20,0.,1.))):0.f;
        }
        void select(size_t member){
            if(member==current)return;
            previousSelection=current;current=member;
            switchAt=motion::enabled()?vetro::secondi():0;
        }
        RECT frontImage(RECT r,float dpi,bool right)const{
            const float amount=switchAmount(vetro::secondi());
            const LONG pad=LONG(std::lround(3*dpi*amount));
            InflateRect(&r,-pad,-pad);
            OffsetRect(&r,LONG(std::lround((right?-1:1)*6*dpi*amount)),LONG(std::lround(-3*dpi*amount)));
            return r;
        }
        float lift=0;
        RECT presentation(float dpi,bool right)const{
            RECT r=rect;
            const LONG dx=LONG(std::lround(lift*std::min(3.f*dpi,float(r.right-r.left)*.03f)));
            const LONG dy=LONG(std::lround(lift*std::min(2.f*dpi,float(r.bottom-r.top)*.03f)));
            InflateRect(&r,dx,dy);OffsetRect(&r,right?-dx:dx,-dy);
            return r;
        }
        struct RearImage {
            std::weak_ptr<const stampa::SavedImage> source;
            std::shared_ptr<ID2D1Bitmap> bitmap;
        };
        std::array<RearImage,2> rearImages{};
        HTHUMBNAIL thumbnail = nullptr;
        ID2D1Bitmap* bitmap = nullptr;
        ID2D1Bitmap* icon = nullptr;
        HWND registered = nullptr;
        bool minimized = false;
        unsigned generation = 0;ULONGLONG snapshotAt=0;
        double opacity=0, fromOpacity=0, targetOpacity=0, transitionAt=0;
        Card()=default;
        Card(const Card&)=delete;
        Card& operator=(const Card&)=delete;
        Card(Card&& other) noexcept { swap(other); }
        Card& operator=(Card&& other) noexcept { if(this!=&other){release();swap(other);}return *this; }
        ~Card(){release();}
        void release(){
            rearImages={};
            if(thumbnail)DwmUnregisterThumbnail(thumbnail);thumbnail=nullptr;
            if(bitmap)bitmap->Release();bitmap=nullptr;
            if(icon)icon->Release();icon=nullptr;
        }
        void swap(Card& o) noexcept {
            rearImages.swap(o.rearImages);std::swap(switchAt,o.switchAt);std::swap(previousSelection,o.previousSelection);
            windows.swap(o.windows);std::swap(current,o.current);std::swap(rect,o.rect);std::swap(lift,o.lift);
            std::swap(fromRect,o.fromRect);std::swap(targetRect,o.targetRect);std::swap(reflowAt,o.reflowAt);
            std::swap(thumbnail,o.thumbnail);std::swap(bitmap,o.bitmap);std::swap(icon,o.icon);
            std::swap(registered,o.registered);std::swap(minimized,o.minimized);
            std::swap(generation,o.generation);std::swap(snapshotAt,o.snapshotAt);
            std::swap(opacity,o.opacity);std::swap(fromOpacity,o.fromOpacity);
            std::swap(targetOpacity,o.targetOpacity);std::swap(transitionAt,o.transitionAt);
        }
        void sample(double now) {
            if(!motion::enabled()){opacity=targetOpacity;if(reflowAt){rect=targetRect;reflowAt=0;}return;}
            opacity=fromOpacity+(targetOpacity-fromOpacity)*vetro::uscita((now-transitionAt)/.18);
            if(!reflowAt)return;
            const double time=std::clamp((now-reflowAt)/.18,0.,1.);
            const auto interpolate=[&](LONG from,LONG to){return LONG(std::lround(from+(to-from)*vetro::uscita(time)));};
            rect={interpolate(fromRect.left,targetRect.left),interpolate(fromRect.top,targetRect.top),
                  interpolate(fromRect.right,targetRect.right),interpolate(fromRect.bottom,targetRect.bottom)};
            if(time>=1)reflowAt=0;
        }
        void place(RECT position,LONG dx,LONG dy,double now,bool animate) {
            if(IsRectEmpty(&rect)||!animate||!motion::enabled()){rect=position;reflowAt=0;return;}
            sample(now);
            OffsetRect(&rect,dx,dy);
            if(EqualRect(&rect,&position)){reflowAt=0;return;}
            fromRect=rect;targetRect=position;reflowAt=now;
        }
        void fade(double to,double now){sample(now);fromOpacity=opacity;targetOpacity=to;transitionAt=now;if(!motion::enabled())opacity=fromOpacity=to;}
        bool moving(double now)const{return switchAmount(now)>0||reflowAt||(fromOpacity!=targetOpacity&&now-transitionAt<.18);}
        Window& source() { return windows[current % windows.size()]; }
    };
    struct Rail {
        Manager* owner;
        HMONITOR monitor = nullptr;
        vetro::Finestra glass;
        IDWriteTextFormat* text = nullptr;
        std::vector<Card> cards, departing;
        bool animating=false;unsigned animationFrames=0,renderFrames=0;
        HWND foreground=nullptr,appbar=nullptr;int language=-1;
        RECT reservation{};bool registered=false;
        static constexpr UINT AppBarNotice=WM_APP+40;
        static LRESULT CALLBACK barProc(HWND h,UINT m,WPARAM w,LPARAM l) {
            if(m==WM_NCCREATE)SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
            auto* rail=reinterpret_cast<Rail*>(GetWindowLongPtrW(h,GWLP_USERDATA));
            if(rail&&m==AppBarNotice&&w==ABN_POSCHANGED){SetTimer(rail->glass.fin,6,40,nullptr);return 0;}
            static const UINT explorer=RegisterWindowMessageW(L"TaskbarCreated");
            if(rail&&m==explorer){rail->removeReservation();SetTimer(rail->glass.fin,6,40,nullptr);return 0;}
            return DefWindowProcW(h,m,w,l);
        }
        void removeReservation(){
            if(registered){registered=false;APPBARDATA data{sizeof(data)};data.hWnd=appbar;SHAppBarMessage(ABM_REMOVE,&data);}
            reservation={};
        }
        void reserveSpace(){
            if(!owner->settings.reserve)return;
            MONITORINFO mi{sizeof(mi)};
            if(!GetMonitorInfoW(monitor,&mi))return;
            if(!appbar){
                WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=barProc;wc.lpszClassName=L"TLauncher.Native.StageAppBar";
                RegisterClassW(&wc);
                appbar=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,
                    mi.rcMonitor.left,mi.rcMonitor.top,1,1,nullptr,nullptr,wc.hInstance,this);
                if(!appbar)return;
            }
            APPBARDATA data{sizeof(data)};data.hWnd=appbar;data.uCallbackMessage=AppBarNotice;
            if(!registered){registered=SHAppBarMessage(ABM_NEW,&data)!=0;if(!registered)return;}
            const auto& cfg=owner->settings;
            const int desired=std::max(cfg.reserveWidth,int(std::ceil(cfg.height*1.55+20+2*cfg.edgeGap)));
            const LONG width=std::clamp(LONG(std::ceil(desired*glass.dpi)),1L,std::max(1L,(mi.rcMonitor.right-mi.rcMonitor.left)/2));
            data.uEdge=cfg.right?ABE_RIGHT:ABE_LEFT;data.rc=mi.rcMonitor;
            SHAppBarMessage(ABM_QUERYPOS,&data);
            if(cfg.right)data.rc.left=data.rc.right-width;else data.rc.right=data.rc.left+width;
            if(EqualRect(&data.rc,&reservation))return;
            if(!SHAppBarMessage(ABM_SETPOS,&data))return;
            reservation=data.rc;
            SetWindowPos(appbar,nullptr,data.rc.left,data.rc.top,data.rc.right-data.rc.left,data.rc.bottom-data.rc.top,
                SWP_NOZORDER|SWP_NOACTIVATE);
        }
        int hover = -1, page = 0, capacity = 1;
        bool hidden = false,blocked=false,suppressed=false;RECT available{};
        std::vector<LONG> inputMask;bool inputMaskInstalled=false;
        ULONGLONG hoverAt = 0;
        double hoverTick=0;
        void wakeHover(){
            hoverTick=vetro::secondi();animating=true;vetro::battito(glass.fin,4);
        }
        explicit Rail(Manager* m): owner(m) {}
        ~Rail() { removeReservation(); if(appbar)DestroyWindow(appbar); clear(); if (text) text->Release(); glass.chiudi(); }
        void clear() {
            vetro::fermaBattito(glass.fin,4);animating=false;
            cards.clear();departing.clear();
        }
        RECT control(const Card& card,int index)const{
            const auto box=card.presentation(glass.dpi,owner->settings.right);
            const float d=glass.dpi;
            const LONG unit=LONG(std::lround((index==2?20:30)*d));
            if(index==2){
                const LONG right=box.right-LONG(6*d),top=box.top+LONG(6*d);
                return {right-unit,top,right,top+unit};
            }
            const bool left=index==0;
            const Projection shape{box,bool(owner->settings.right),Projection::depth*(1-.18f*card.lift)};
            const auto edge=owner->settings.perspective?shape.project(left?0.f:1.f,.5f):
                D2D1::Point2F(float(left?box.left:box.right),(box.top+box.bottom)*.5f);
            const LONG x=LONG(std::lround(edge.x)),y=LONG(std::lround(edge.y))-unit/2;
            const LONG inset=LONG(std::lround(2*d));
            const LONG l=left?x+inset:x-unit-inset;
            return {l,y,l+unit,y+unit};
        }
        int hit(POINT p) const {
            if(hover>=0&&hover<int(cards.size())){
                const auto& card=cards[hover];
                for(int i=0;i<3;++i)if(i==2||card.windows.size()>1){const auto r=control(card,i);if(PtInRect(&r,p))return hover;}
            }
            for(size_t i=0;i<cards.size();++i){
                const auto box=cards[i].presentation(glass.dpi,owner->settings.right);
                const RECT iconBox=owner->projectedIcon(box,glass.dpi);
                if(!owner->settings.perspective?PtInRect(&box,p):
                   Projection{box,bool(owner->settings.right),Projection::depth*(1-.18f*cards[i].lift)}.hit(p)||PtInRect(&iconBox,p))return int(i);
            }
            return -1;
        }
        bool messaggio(HWND h, UINT m, WPARAM w, LPARAM l, LRESULT& r) {
            r=0;
            switch(m) {
                case WM_PAINT: owner->draw(*this); return true;
                case WM_NCHITTEST: {
                    POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&point);
                    if(!hidden&&owner->settings.background==0&&hit(point)<0){r=HTTRANSPARENT;return true;}
                    break;
                }
                case WM_MOUSEACTIVATE: r=MA_NOACTIVATE; return true;
                case WM_MOUSEMOVE: {
                    if(hidden) { hidden=false; owner->layout(*this); }
                    TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0}; TrackMouseEvent(&t);
                    int i=hit({GET_X_LPARAM(l),GET_Y_LPARAM(l)});
                    if(i!=hover) { owner->closePeek(); hover=i; hoverAt=GetTickCount64(); wakeHover(); if(i>=0)owner->requestCapture(cards[i].source(),true); KillTimer(h,2); if(i>=0&&owner->settings.peek) SetTimer(h,2,owner->settings.peekDelay,nullptr); owner->draw(*this); }
                    return true;
                }
                case WM_MOUSELEAVE:
                    KillTimer(h,2); hover=-1; wakeHover(); owner->scheduleClosePeek(); owner->draw(*this);
                    if(owner->settings.autoHide&&!owner->settings.reserve) SetTimer(h,3,650,nullptr);
                    return true;
                case WM_TIMER:
                    if(w==4){owner->animate(*this);return true;}
                    if(w==6){KillTimer(h,6);reserveSpace();owner->layout(*this);return true;}
                    KillTimer(h,(UINT_PTR)w);
                    if(w==2&&hover>=0&&hover<int(cards.size())) owner->openPeek(*this,cards[hover].source());
                    if(w==3&&hover<0){if(menu::aperti||owner->pointerInside())SetTimer(h,3,350,nullptr);else{hidden=true;owner->closePeek();owner->layout(*this);}}
                    return true;
                case WM_LBUTTONUP: {
                    const int i=hit({GET_X_LPARAM(l),GET_Y_LPARAM(l)});
                    if(i>=0&&i==hover){
                        auto& card=cards[i];const POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
                        for(int controlId=0;controlId<3;++controlId){
                            if(controlId<2&&card.windows.size()<2)continue;
                            const RECT box=control(card,controlId);
                            if(!PtInRect(&box,point))continue;
                            if(controlId==2){
                                const auto& source=card.source();
                                if(source.valid())PostMessageW(source.hwnd,WM_CLOSE,0,0);
                            }else{
                                const size_t n=card.windows.size();
                                card.select((card.current+n+(controlId==0?-1:1))%n);wakeHover();
                                owner->closePeek();owner->preview(*this,card);owner->draw(*this);
                            }
                            return true;
                        }
                    }
                    if(i>=0&&owner->settings.clickActivate) owner->activate(cards[i].source());
                    return true;
                }
                case WM_RBUTTONUP: {
                    int i=hit({GET_X_LPARAM(l),GET_Y_LPARAM(l)});POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ClientToScreen(h,&p);
                    if(i>=0)owner->groupMenu(*this,i,p);return true;
                }
                case WM_MOUSEWHEEL:
                    if(hover>=0&&hover<int(cards.size())&&cards[hover].windows.size()>1) {
                        auto& c=cards[hover]; const auto n=c.windows.size();
                        c.select((c.current+n+(GET_WHEEL_DELTA_WPARAM(w)>0?1:-1))%n);wakeHover();
                        owner->closePeek(); owner->preview(*this,c); owner->draw(*this);
                    } else { page=std::max(0,page+(GET_WHEEL_DELTA_WPARAM(w)>0?-1:1)); owner->rebuild(*this); }
                    return true;
                case WM_DISPLAYCHANGE: case WM_DPICHANGED: owner->topologyChanged=true; return true;
                case WM_CLOSE: return true;
            }
            return false;
        }
    };
    struct Peek {
        Manager* owner;
        vetro::Finestra glass;
        Window source;
        HTHUMBNAIL thumbnail = nullptr;
        ID2D1Bitmap* bitmap = nullptr;
        double start = 0;unsigned generation=0;
        explicit Peek(Manager* m): owner(m) {}
        ~Peek() { close(); }
        void close() {
            if(thumbnail) DwmUnregisterThumbnail(thumbnail); thumbnail=nullptr;
            if(bitmap) bitmap->Release(); bitmap=nullptr;
            vetro::fermaBattito(glass.fin,1); glass.chiudi(); source={};
        }
        void draw() {
            if(!glass.inizia()) return;
            if(generation!=glass.giroRt){generation=glass.giroRt;if(bitmap){bitmap->Release();bitmap=owner->snapshot(source,glass);}}
            if(bitmap) {
                const auto sz=bitmap->GetPixelSize();
                RECT r=aspectFit(sz.width,sz.height,{8,8,glass.W-8,glass.H-8},false);
                glass.rt->DrawBitmap(bitmap,D2D1::RectF(float(r.left),float(r.top),float(r.right),float(r.bottom)));
            }
            glass.finisci();
        }
        bool messaggio(HWND h,UINT m,WPARAM w,LPARAM,LRESULT& r) {
            r=0;
            if(m==WM_MOUSEACTIVATE) {r=MA_NOACTIVATE;return true;}
            if(m==WM_PAINT) {draw();return true;}
            if(m==WM_LBUTTONUP) {if(owner->settings.clickActivate)owner->activate(source);return true;}
            if(m==WM_MOUSEMOVE){KillTimer(h,2);TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0};TrackMouseEvent(&t);return true;}
            if(m==WM_MOUSELEAVE){owner->scheduleClosePeek();return true;}
            if(m==WM_TIMER&&w==2){KillTimer(h,2);if(!owner->pointerInside())owner->closePeek();return true;}
            if(m==WM_TIMER&&w==1) {
                double k=vetro::uscita((vetro::secondi()-start)/.16);
                glass.alfa(k); if(k>=1) vetro::fermaBattito(glass.fin,1); return true;
            }
            return false;
        }
    };
public:
    Settings settings;
    std::function<std::vector<Window>()> inventory;
    std::function<void(HWND)> activation;
    std::function<void(const char*)> diagnostic;
    std::function<RECT(HMONITOR)> reserved;
    std::function<std::vector<RECT>(HMONITOR)> exclusions;
    std::function<bool(HMONITOR)> fullscreen;
    // Reuse the shared background icon provider; target-specific bitmap is owned by Stage.
    std::function<ID2D1Bitmap*(ID2D1RenderTarget*,const std::wstring&,int)> icon;
    bool topologyChanged=false;
    void configure(const Settings& s) {
        if(settings==s&&(!s.enabled||!rails.empty()))return;
        settings=s;stampa::retain(s.enabled);
        if(!s.enabled) { stop(); return; }
        rebuildAll();
    }
    void captureEvent(HWND h){
        const auto w=std::find_if(windows.begin(),windows.end(),[&](const Window& candidate){return candidate.hwnd==h;});
        if(w!=windows.end()){requestCapture(*w,true);pollCapture();}
    }
    void changed() {
        if(!settings.enabled) return;
        if(peek.glass.fin&&!peek.source.valid()) closePeek();
        if(topologyChanged) { rebuildAll(); return; }
        auto next=inventory?inventory():std::vector<Window>{};
        // Dock may still retain a destroyed/reused HWND until its queued
        // inventory refresh. A stale record must not suppress the exit fade.
        std::erase_if(next,[](const Window& w){return !w.valid();});
        bool same=next.size()==windows.size();
        if(same) for(size_t i=0;i<next.size();++i) if(next[i].hwnd!=windows[i].hwnd||next[i].pid!=windows[i].pid||next[i].tid!=windows[i].tid||next[i].generation!=windows[i].generation||next[i].identity!=windows[i].identity||next[i].name!=windows[i].name||next[i].icon!=windows[i].icon) {same=false;break;}
        windows=std::move(next);
        for(auto& r:rails) {
            const bool hide=fullscreen&&fullscreen(r->monitor);
            const bool resumed=r->suppressed&&!hide;r->suppressed=hide;
            const RECT area=work(*r);
            if(hide) { settle(*r);closePeek();for(auto& c:r->cards)preview(*r,c);ShowWindow(r->glass.fin,SW_HIDE); }
            else {
                if(!same||resumed||!EqualRect(&area,&r->available))rebuild(*r);
                else if(!r->blocked){
                    bool repaint=r->foreground!=GetAncestor(GetForegroundWindow(),GA_ROOT)||r->language!=testi::attuale();
                    for(auto& c:r->cards){
                        const auto priorSnapshot=c.snapshotAt;const auto priorGeneration=c.generation;
                        const auto priorWindow=c.registered;const bool priorMinimized=c.minimized;
                        const bool priorImage=c.bitmap||c.thumbnail;
                        preview(*r,c);
                        repaint|=priorSnapshot!=c.snapshotAt||priorGeneration!=c.generation||priorWindow!=c.registered||priorMinimized!=c.minimized||priorImage!=bool(c.bitmap||c.thumbnail);
                        if(!r->hidden&&!c.icon&&icon){c.icon=icon(r->glass.rt,c.source().icon,96);repaint|=c.icon!=nullptr;}
                    }
                    if(!r->cards.empty()||!r->departing.empty()){
                        if(!IsWindowVisible(r->glass.fin))ShowWindow(r->glass.fin,SW_SHOWNOACTIVATE);
                        if(repaint&&!r->hidden)draw(*r);
                    }
                }
            }

        }
        if(!windows.empty()){
            if(pending.size()<24)requestCapture(windows[prefetchCursor++%windows.size()]);
        }
        pollCapture();
    }
    void stop() {
        closePeek(); rails.clear(); windows.clear();stampa::retain(false);
        if(capture) stampa::abbandona(capture); capture=nullptr; capturing={}; pending.clear(); retryAfter.clear(); priorityBurst=0;
    }
    size_t windowCount() const {return windows.size();}
    size_t railCount() const {return rails.size();}
#ifdef TLAUNCHER_NATIVE_CI
    bool ciTransparentInputRegion()const{
        if(rails.empty()||rails.front()->cards.empty())return false;
        const auto& rail=*rails.front();HRGN region=CreateRectRgn(0,0,0,0);
        const int type=GetWindowRgn(rail.glass.fin,region);const auto card=rail.cards.front().rect;
        const bool valid=type!=ERROR&&rail.inputMaskInstalled&&
            PtInRegion(region,(card.left+card.right)/2,(card.top+card.bottom)/2)&&!PtInRegion(region,1,1);
        DeleteObject(region);return valid;
    }
    bool ciProjectionPixels(bool right,int sw,int sh,std::vector<UINT>& pixels,SIZE& size){
        const auto saved=settings;
        struct Restore{Manager* manager;Settings settings;~Restore(){manager->settings=settings;}} restore{this,saved};
        settings.right=right;settings.background=0;settings.cardOpacity=0;
        vetro::Finestra glass;
        struct Close{vetro::Finestra& glass;~Close(){glass.chiudi();}} close{glass};
        if(!glass.crea(L"TLauncher.Native.StageProjectionFixture",DefWindowProcW,nullptr,false,1,false,true,true)){fprintf(stderr,"STAGE_FIXTURE_CREATE_FAILED\n");return false;}
        glass.posiziona(0,0,360,220);
        if(!glass.inizia(0))return false;
        glass.rt->EndDraw();
        if(!vetro::readCompositionPixels(glass.compositionContext,pixels,size))return false;
        for(UINT pixel:pixels)if(pixel){fprintf(stderr,"STAGE_EMPTY_PIXEL=%08x\n",pixel);return false;} // Empty rail has exact zero alpha.
        std::vector<UINT> source(size_t(sw)*sh);
        for(int y=0;y<sh;++y)for(int x=0;x<sw;++x)source[size_t(y)*sw+x]=((x/16+y/16)&1)?0xffeeeeee:0xff2567d9;
        Card card;card.rect={20,20,340,200};card.windows.push_back({});
        if(FAILED(glass.rt->CreateBitmap(D2D1::SizeU(sw,sh),source.data(),sw*4,
            D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED)),&card.bitmap)))return false;
        if(!glass.inizia(0))return false;
        drawProjection(glass,card,1);
        const HRESULT draw=glass.rt->EndDraw();
        if(FAILED(draw)){fprintf(stderr,"STAGE_PROJECTED_DRAW_HR=%08lx\n",draw);return false;}
        return vetro::readCompositionPixels(glass.compositionContext,pixels,size);
    }
    bool ciNavigationGeometry() {
        const auto saved=settings;
        Rail rail(this);rail.glass.dpi=1;rail.hover=0;
        rail.cards.emplace_back();auto& card=rail.cards.back();
        card.rect={12,20,132,146};card.windows.resize(2);
        for(bool perspective:{false,true})for(bool right:{false,true}){
            settings.perspective=perspective;settings.right=right;card.lift=.65f;
            const auto box=card.presentation(1,right),left=rail.control(card,0),next=rail.control(card,1);
            const auto center=[](RECT r){return POINT{(r.left+r.right)/2,(r.top+r.bottom)/2};};
            if(left.right-left.left!=30||next.right-next.left!=30||left.left!=box.left+2||next.right!=box.right-2||
               center(left).y!=(box.top+box.bottom+1)/2||center(next).y!=center(left).y||
               rail.hit(center(left))!=0||rail.hit(center(next))!=0){settings=saved;return false;}
        }
        settings=saved;return true;
    }
    size_t ciThumbnailCount()const{size_t n=0;for(const auto&r:rails)for(const auto&c:r->cards)if(c.thumbnail)n++;return n;}
    bool ciCapturePending()const{return capture!=nullptr||!pending.empty();}
    bool ciAnimating()const{for(const auto&r:rails)if(r->animating)return true;return false;}
    size_t ciDeparting()const{size_t n=0;for(const auto&r:rails)n+=r->departing.size();return n;}
    HTHUMBNAIL ciThumbnail()const{return rails.empty()||rails[0]->cards.empty()?nullptr:rails[0]->cards[0].thumbnail;}
    double ciOpacity()const{return rails.empty()||rails[0]->cards.empty()?0:rails[0]->cards[0].opacity;}
    unsigned ciRenderFrames()const{unsigned n=0;for(const auto&r:rails)n+=r->renderFrames;return n;}
    unsigned ciAnimationFrames()const{unsigned n=0;for(const auto&r:rails)n+=r->animationFrames;return n;}
    HWND ciSelected()const{return rails.empty()||rails[0]->cards.empty()?nullptr:rails[0]->cards[0].source().hwnd;}
#endif
    size_t cachedPreviewCount()const{size_t n=0;for(const auto&r:rails)for(const auto&c:r->cards)if(c.minimized&&c.bitmap)n++;return n;}
    size_t snapshotBytes() const {std::lock_guard<std::mutex> lock(stampa::savedMutex);size_t n=0;for(auto& s:stampa::saved)n+=s.second->pixels.size()*4;return n;}
    ~Manager() {stop();}
    Manager():peek(this) {}
private:
    std::vector<Window> windows;
    std::vector<std::unique_ptr<Rail>> rails;
    Peek peek;
    stampa::Lavoro* capture=nullptr;
    Window capturing;
    struct Pending {Window window; bool priority=false;};
    std::vector<Pending> pending;
    struct Retry {uint64_t generation=0; ULONGLONG after=0; unsigned attempts=0;};
    std::unordered_map<HWND,Retry> retryAfter;
    unsigned priorityBurst=0; size_t prefetchCursor=0;
    ULONGLONG captureAt=0;
    void activate(const Window& w) {Window copy=w;closePeek();if(copy.valid()&&activation)activation(copy.hwnd);}
    void closePeek() {peek.close();}
    bool pointerInside() const {
        POINT p{};GetCursorPos(&p);HWND h=GetAncestor(WindowFromPoint(p),GA_ROOT);
        if(peek.glass.fin&&h==peek.glass.fin)return true;
        for(const auto& r:rails)if(h==r->glass.fin)return true;return false;
    }
    void scheduleClosePeek(){if(peek.glass.fin)SetTimer(peek.glass.fin,2,180,nullptr);}
    void rebuildAll() {
        closePeek();rails.clear();topologyChanged=false;
        windows=inventory?inventory():std::vector<Window>{};
        std::vector<HMONITOR> monitors;
        EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR m,HDC,LPRECT,LPARAM p)->BOOL {reinterpret_cast<std::vector<HMONITOR>*>(p)->push_back(m);return TRUE;},reinterpret_cast<LPARAM>(&monitors));
        HMONITOR chosen=MonitorFromRect(&vetro::schermoDock(),MONITOR_DEFAULTTOPRIMARY);
        if(settings.monitor==1) chosen=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
        if(settings.monitor==3) for(auto m:monitors) {MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(m,&mi);if(settings.display==mi.szDevice)chosen=m;}
        for(auto m:monitors) {
            if(settings.monitor!=2&&m!=chosen) continue;
            auto r=std::make_unique<Rail>(this);r->monitor=m;
            if(!r->glass.crea(L"TLauncher.Native.Stage",vetro::procedura<Rail>,r.get(),false,1,false,true,true)) continue;
            const COLORREF noBorder=0xfffffffeu;DwmSetWindowAttribute(r->glass.fin,34,&noBorder,sizeof(noBorder));
            if(settings.background==0){
                // The premultiplied composition surface owns alpha; no whole-rail frame.
                const int noNonClient=1;DwmSetWindowAttribute(r->glass.fin,2,&noNonClient,sizeof(noNonClient));
                const int square=1;DwmSetWindowAttribute(r->glass.fin,DWMWA_WINDOW_CORNER_PREFERENCE,&square,sizeof(square));
            }
            r->glass.dpi=vetro::dpiMonitor(m);r->text=r->glass.formato(11*r->glass.dpi);r->reserveSpace();
            rebuild(*r);rails.push_back(std::move(r));
        }
    }
    RECT work(Rail& rail, bool useReservation=true) const {
        MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(rail.monitor,&mi);
        RECT area=menu::areaLibera(rail.monitor,mi.rcWork);
        // Reserve the actual Notch/Dock footprint without altering Windows work areas.
        if(reserved){RECT r=reserved(rail.monitor),over{};if(IntersectRect(&over,&area,&r)){
            if(r.right-r.left>=r.bottom-r.top){if(r.bottom>=mi.rcMonitor.bottom-1)area.bottom=std::min(area.bottom,r.top);else if(r.top<=mi.rcMonitor.top+1)area.top=std::max(area.top,r.bottom);}
            else{if(r.left<=mi.rcMonitor.left+1)area.left=std::max(area.left,r.right);else if(r.right>=mi.rcMonitor.right-1)area.right=std::min(area.right,r.left);}
        }}
        if(useReservation&&!IsRectEmpty(&rail.reservation)){
            area.left=rail.reservation.left;area.right=rail.reservation.right;
            area.top=std::max(area.top,rail.reservation.top);area.bottom=std::min(area.bottom,rail.reservation.bottom);
        }
        if(exclusions&&useReservation){
            const int width=int((settings.height*1.55+20)*rail.glass.dpi),gap=int(settings.edgeGap*rail.glass.dpi);
            RECT side{settings.right?area.right-width-gap:area.left+gap,area.top,settings.right?area.right-gap:area.left+width+gap,area.bottom};
            // Subtract all intersecting intervals before choosing the largest
            // free section. The result cannot depend on popup enumeration order.
            std::vector<std::pair<LONG,LONG>> free{{area.top,area.bottom}};
            for(auto obstacle:exclusions(rail.monitor)){RECT overlap{};if(!IntersectRect(&overlap,&side,&obstacle))continue;
                std::vector<std::pair<LONG,LONG>> next;for(auto [top,bottom]:free){
                    if(overlap.bottom+gap<=top||overlap.top-gap>=bottom)next.push_back({top,bottom});
                    else{if(overlap.top-gap>top)next.push_back({top,std::min(bottom,overlap.top-gap)});if(overlap.bottom+gap<bottom)next.push_back({std::max(top,overlap.bottom+gap),bottom});}
                }free=std::move(next);
            }
            auto best=std::max_element(free.begin(),free.end(),[](auto a,auto b){return a.second-a.first<b.second-b.first;});
            if(best==free.end())area.bottom=area.top;else{area.top=best->first;area.bottom=best->second;}
        }
        return area;
    }
    void settle(Rail& rail){
        vetro::fermaBattito(rail.glass.fin,4);rail.animating=false;rail.departing.clear();
        for(auto& c:rail.cards){c.opacity=c.fromOpacity=c.targetOpacity=1;if(c.reflowAt)c.rect=c.targetRect;c.reflowAt=0;c.lift=0;}
    }
    void animate(Rail& rail){
        if(!rail.animating)return;
        if(rail.hidden||rail.blocked||rail.suppressed){settle(rail);return;}
        const double now=vetro::secondi();bool moving=false;
        const float step=motion::enabled()?float(std::clamp((now-rail.hoverTick)*7.,0.,1.)):1.f;
        rail.hoverTick=now;
        for(size_t i=0;i<rail.cards.size();++i){
            auto& c=rail.cards[i];
            const float target=rail.hover==int(i)?1.f:0.f;
            c.lift+=std::clamp(target-c.lift,-step,step);
            moving|=c.lift!=target;
            c.sample(now);moving|=c.moving(now);preview(rail,c);
        }
        for(auto& c:rail.departing){c.sample(now);moving|=c.moving(now);}
        rail.animationFrames++;
        const bool removed=std::erase_if(rail.departing,[&](const Card& c){return !c.moving(now);})!=0;
        if(!moving){vetro::fermaBattito(rail.glass.fin,4);rail.animating=false;}
        if(removed)layout(rail);else draw(rail);
    }
    void layout(Rail& rail) {
        const RECT area=work(rail);const float d=rail.glass.dpi;
        const int pad=int(10*d),ch=int(settings.height*d),gap=int(settings.spacing*d),edge=int(settings.edgeGap*d);
        const int width=int(settings.height*1.55*d)+2*pad;rail.available=area;
        rail.blocked=area.right-area.left<width+2*edge||area.bottom-area.top<(rail.cards.empty()?2*pad:ch+2*pad)+2*edge;
        if(rail.blocked){settle(rail);closePeek();for(auto& c:rail.cards)preview(rail,c);ShowWindow(rail.glass.fin,SW_HIDE);return;}
        const int h=std::max(1,std::min(int(area.bottom-area.top-2*edge),int(rail.cards.size())*(ch+gap)+2*pad));
        const int x=settings.right?area.right-width-edge:area.left+edge;
        const int y=area.top+std::max(edge,int((area.bottom-area.top-h)/2));
        RECT previous{};GetWindowRect(rail.glass.fin,&previous);
        int top=y,bottom=y+h;
        // Keep the old viewport until outgoing cards finish fading. Both old
        // and new rectangles remain in the allowed work region.
        if(!rail.hidden&&(!rail.departing.empty()||std::any_of(rail.cards.begin(),rail.cards.end(),[](const Card& c){return !IsRectEmpty(&c.rect);}))) {top=std::max(int(area.top),std::min(y,int(previous.top)));bottom=std::min(int(area.bottom),std::max(y+h,int(previous.bottom)));}
        for(auto& c:rail.departing){c.reflowAt=0;OffsetRect(&c.rect,previous.left-x,previous.top-top);}
        if(rail.hidden||rail.suppressed)settle(rail);
        rail.glass.posiziona(rail.hidden?(settings.right?area.right-int(5*d):area.left):x,top,rail.hidden?int(5*d):width,std::max(1,bottom-top));
        rail.glass.alfa(settings.opacity/100.0);
        const double now=vetro::secondi();
        for(size_t i=0;i<rail.cards.size();++i) {
            auto& c=rail.cards[i];int inset=settings.perspective?int(8*d):0;
            const int cardTop=y-top+pad+int(i)*(ch+gap);
            c.place({pad+inset,cardTop,width-pad-inset,cardTop+ch},previous.left-x,previous.top-top,now,!rail.hidden&&!rail.suppressed);
            preview(rail,c);
        }
        if(!rail.suppressed&&!(fullscreen&&fullscreen(rail.monitor)))ShowWindow(rail.glass.fin,SW_SHOWNOACTIVATE);
        rail.animating=!rail.departing.empty();
        for(auto& c:rail.cards){c.sample(now);rail.animating|=c.moving(now)||c.lift!=(rail.hover==int(&c-rail.cards.data())?1.f:0.f);preview(rail,c);}
        if(!settings.reserve&&rail.cards.empty()&&rail.departing.empty())ShowWindow(rail.glass.fin,SW_HIDE);
        if(rail.animating)vetro::battito(rail.glass.fin,4);else vetro::fermaBattito(rail.glass.fin,4);
        draw(rail);
    }
    void groupMenu(Rail&rail,int index,POINT at){
        closePeek();const auto choices=rail.cards[index].windows;const HWND selected=rail.cards[index].source().hwnd;
        std::vector<menu::Voce> items{menu::titolo(testi::t(L"Finestre dell'app",L"Application windows"))};
        for(size_t i=0;i<choices.size();i++){auto item=menu::voce(choices[i].name,UINT(i+1));item.spuntata=choices[i].hwnd==selected;item.disattivata=!choices[i].valid();items.push_back(std::move(item));}
        const HWND destination=rail.glass.fin;
        UINT choice=menu::mostra(items,at,destination);
        // The shared menu pumps core events: topology/inventory may rebuild or
        // destroy this rail while it is open. Reacquire it before selecting.
        if(!settings.enabled||!choice||choice>choices.size()||!choices[choice-1].valid())return;
        const auto chosen=choices[choice-1];
        for(auto& currentRail:rails)if(currentRail->glass.fin==destination){
            for(auto& card:currentRail->cards)for(size_t i=0;i<card.windows.size();++i)
                if(card.windows[i].hwnd==chosen.hwnd&&card.windows[i].valid()){
                    card.current=i;preview(*currentRail,card);draw(*currentRail);
                }
        }
        activate(chosen);
    }
    void rebuild(Rail& rail) {
        std::unordered_map<std::wstring,HWND> selection;for(auto&c:rail.cards)selection[c.source().identity]=c.source().hwnd;
        closePeek();rail.hover=-1;
        std::vector<Card> previous=std::move(rail.cards);
        std::vector<Card> groups;
        for(const auto& w:windows) {
            if(!w.valid()||(settings.monitor==2&&MonitorFromWindow(w.hwnd,MONITOR_DEFAULTTONEAREST)!=rail.monitor))continue;
            auto it=std::find_if(groups.begin(),groups.end(),[&](Card& c){return c.source().identity==w.identity;});
            if(it==groups.end()) {Card c;c.windows.push_back(w);groups.push_back(std::move(c));}else it->windows.push_back(w);
        }
        for(auto&c:groups){auto old=selection.find(c.source().identity);if(old!=selection.end())for(size_t i=0;i<c.windows.size();i++)if(c.windows[i].hwnd==old->second){c.current=i;break;}}
        const RECT a=work(rail);const float d=rail.glass.dpi;
        rail.capacity=std::max(1,int((a.bottom-a.top-2*(settings.edgeGap+10)*d)/((settings.height+settings.spacing)*d)));
        rail.page=std::clamp(rail.page,0,std::max(0,(int(groups.size())-1)/rail.capacity));
        int from=rail.page*rail.capacity,to=std::min(int(groups.size()),from+rail.capacity);
        const double now=vetro::secondi();
        for(int i=from;i<to;++i){
            auto& next=groups[i];
            auto found=std::find_if(previous.begin(),previous.end(),[&](Card& c){return !c.windows.empty()&&c.source().identity==next.source().identity;});
            if(found!=previous.end()){
                if(found->source().hwnd!=next.source().hwnd||found->source().pid!=next.source().pid||found->source().tid!=next.source().tid||found->source().generation!=next.source().generation)found->release();
                else if(found->source().icon!=next.source().icon&&found->icon){found->icon->Release();found->icon=nullptr;}
                found->windows=std::move(next.windows);found->current=next.current;
                rail.cards.push_back(std::move(*found));
            }else{next.fade(1,now);rail.cards.push_back(std::move(next));}
        }
        for(auto& old:previous)if(!old.windows.empty()){
            // Never keep a live DWM registration or capture request for a
            // removed source. Only the existing validated snapshot/icon fades.
            if(!old.bitmap&&old.source().valid())old.bitmap=snapshot(old.source(),rail.glass);
            if(old.thumbnail)DwmUnregisterThumbnail(old.thumbnail);old.thumbnail=nullptr;
            old.fade(0,now);rail.departing.push_back(std::move(old));
        }
        // Rapid topology/inventory changes cannot accumulate outgoing surfaces.
        while(rail.departing.size()>size_t(rail.capacity)*2)rail.departing.erase(rail.departing.begin());
        layout(rail);
    }
    void requestCapture(const Window& w,bool refresh=false) {
        if(!w.valid()||IsIconic(w.hwnd))return;
        const auto same=[&](const Window& q){return q.hwnd==w.hwnd&&q.pid==w.pid&&q.tid==w.tid&&q.generation==w.generation;};
        if(capture&&same(capturing))return;
        if(refresh&&retryAfter.size()>128)retryAfter.clear();
        if(!refresh&&stampa::lastImage(w.hwnd))return;
        const auto now=GetTickCount64();
        auto retry=retryAfter.find(w.hwnd);
        if(retry!=retryAfter.end()&&retry->second.generation==w.generation&&(now<retry->second.after||(!refresh&&retry->second.attempts>=3)))return;
        auto duplicate=std::find_if(pending.begin(),pending.end(),[&](const Pending& p){return same(p.window);});
        if(duplicate!=pending.end()){duplicate->priority|=refresh;return;}
        if(pending.size()>=48){
            if(!refresh)return;
            auto replace=std::find_if(pending.rbegin(),pending.rend(),[](const Pending& p){return !p.priority;});
            if(replace==pending.rend())return;
            pending.erase(std::next(replace).base());
        }
        pending.push_back({w,refresh});
    }
    void pollCapture() {
        const auto now=GetTickCount64();
        if(capture){
            const bool completed=stampa::pronta(capture);
            const bool valid=capturing.valid();
            if(!completed&&valid&&now-captureAt<=800)return;
            if(diagnostic){
                char line[300];
                snprintf(line,sizeof(line),"Stage capture hwnd=%p pid=%lu tid=%lu generation=%llu elapsed=%llu outcome=%s backend=%s wgc=0x%08lx size=%dx%d",capturing.hwnd,
                    (unsigned long)capturing.pid,(unsigned long)capturing.tid,(unsigned long long)capturing.generation,(unsigned long long)(now-captureAt),
                    !valid?"stale":!completed?"timeout":capture->outcome,completed?capture->backend:"pending",
                    completed?(unsigned long)capture->wgcStatus:0ul,capture->w,capture->hh);
                diagnostic(line);
            }
            stampa::abbandona(capture);capture=nullptr;capturing={};
        }
        std::erase_if(retryAfter,[&](const auto& p){return !IsWindow(p.first);});
        while(!pending.empty()){
            auto best=pending.begin();
            if(priorityBurst<2){
                auto preferred=std::find_if(pending.begin(),pending.end(),[](const Pending& p){return p.priority;});
                if(preferred!=pending.end())best=preferred;
            }
            const auto item=*best;pending.erase(best);
            const auto& w=item.window;
            if(!w.valid()||IsIconic(w.hwnd))continue;
            RECT r{};
            if(!GetWindowRect(w.hwnd,&r))continue;
            const int width=r.right-r.left,height=r.bottom-r.top;
            auto& retry=retryAfter[w.hwnd];
            if(retry.generation!=w.generation)retry={w.generation,0,0};
            retry.attempts=std::min(3u,retry.attempts+1);retry.after=now+2000*retry.attempts;
            DWORD cloaked=0;
            DwmGetWindowAttribute(w.hwnd,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
            if(cloaked||width<=0||height<=0||static_cast<long long>(width)*height>12000000){
                if(diagnostic){char line[180];snprintf(line,sizeof(line),"Stage capture skipped hwnd=%p size=%dx%d reason=%s",w.hwnd,width,height,cloaked?"cloaked":"source-size");diagnostic(line);}
                continue;
            }
            capture=stampa::avvia(w.hwnd,width,height,THREAD_PRIORITY_BELOW_NORMAL,true,true);
            if(capture){capturing=w;captureAt=now;priorityBurst=item.priority?priorityBurst+1:0;return;}
        }
    }
    ID2D1Bitmap* snapshot(const Window& w,vetro::Finestra& v) {
        if(!w.valid())return nullptr;
        if(auto shared=stampa::lastImage(w.hwnd);shared&&shared->pid==w.pid&&shared->tid==w.tid&&(!w.generation||shared->generation==w.generation)){
            ID2D1Bitmap* b=nullptr;v.rt->CreateBitmap(D2D1::SizeU(shared->w,shared->h),shared->pixels.data(),shared->w*4,D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED)),&b);return b;
        }
        return nullptr;
    }
    void preview(Rail& rail,Card& c) {
        const Window& w=c.source();auto cached=stampa::lastImage(w.hwnd);const ULONGLONG at=cached?cached->at:0;
        if(c.registered==w.hwnd&&c.minimized==bool(IsIconic(w.hwnd))&&c.generation==rail.glass.giroRt&&c.snapshotAt==at&&!rail.hidden&&!rail.blocked&&!rail.suppressed&&(c.thumbnail||c.bitmap)) {
            if(c.thumbnail){SIZE sz{};DwmQueryThumbnailSourceSize(c.thumbnail,&sz);RECT r=c.frontImage(c.presentation(rail.glass.dpi,settings.right),rail.glass.dpi,settings.right);r.bottom-=int(25*rail.glass.dpi);r=aspectFit(sz.cx,sz.cy,r);DWM_THUMBNAIL_PROPERTIES p{};p.dwFlags=DWM_TNP_RECTDESTINATION|DWM_TNP_OPACITY;p.rcDestination=r;p.opacity=BYTE(std::lround(c.opacity*(1-.22*c.switchAmount(vetro::secondi()))*255));DwmUpdateThumbnailProperties(c.thumbnail,&p);}return;
        }
        if(c.generation!=rail.glass.giroRt)c.rearImages={};
        if(c.generation!=rail.glass.giroRt&&c.icon){c.icon->Release();c.icon=nullptr;}
        if(c.thumbnail)DwmUnregisterThumbnail(c.thumbnail);c.thumbnail=nullptr;
        const bool reuseBitmap=c.bitmap&&w.valid()&&c.registered==w.hwnd&&c.generation==rail.glass.giroRt;
        if(!reuseBitmap&&c.bitmap){c.bitmap->Release();c.bitmap=nullptr;}
        const bool restoring=c.registered==w.hwnd&&c.minimized&&!IsIconic(w.hwnd);
        c.registered=w.hwnd;c.minimized=IsIconic(w.hwnd);c.generation=rail.glass.giroRt;c.snapshotAt=at;
        if(!w.valid()||rail.hidden||rail.blocked||rail.suppressed)return;
        if(restoring)requestCapture(w,true);
        auto updateBitmap=[&]{
            if(auto replacement=snapshot(w,rail.glass)){
                if(c.bitmap)c.bitmap->Release();
                c.bitmap=replacement;
            }
        };
        if(IsIconic(w.hwnd)||settings.perspective){updateBitmap();if(!IsIconic(w.hwnd))requestCapture(w);}
        else if(SUCCEEDED(DwmRegisterThumbnail(rail.glass.fin,w.hwnd,&c.thumbnail))) {
            SIZE sz{};DwmQueryThumbnailSourceSize(c.thumbnail,&sz);RECT r=c.frontImage(c.presentation(rail.glass.dpi,settings.right),rail.glass.dpi,settings.right);r.bottom-=int(25*rail.glass.dpi);r=aspectFit(sz.cx,sz.cy,r);
            DWM_THUMBNAIL_PROPERTIES p{};p.dwFlags=DWM_TNP_RECTDESTINATION|DWM_TNP_VISIBLE|DWM_TNP_OPACITY|DWM_TNP_SOURCECLIENTAREAONLY;p.rcDestination=r;p.fVisible=TRUE;p.opacity=BYTE(std::lround(c.opacity*(1-.22*c.switchAmount(vetro::secondi()))*255));p.fSourceClientAreaOnly=FALSE;DwmUpdateThumbnailProperties(c.thumbnail,&p);
            if(c.bitmap){c.bitmap->Release();c.bitmap=nullptr;}
            requestCapture(w);
        }else{updateBitmap();requestCapture(w);}
    }
    RECT projectedIcon(RECT card,float dpi) const {
        const LONG side=std::min(LONG(38*dpi),(card.bottom-card.top)/3);
        const LONG x=settings.right?card.left+LONG(4*dpi):card.right-side-LONG(4*dpi);
        const LONG y=card.bottom-side-LONG(3*dpi);
        return {x,y,x+side,y+side};
    }

    void drawProjectedBitmap(vetro::Finestra& glass,ID2D1Bitmap* bitmap,Projection project,float alpha) const {
        const RECT box=project.bounds;
        const float d=glass.dpi;
        if(bitmap) {
            const auto source=bitmap->GetPixelSize();
            RECT face=box;
            InflateRect(&face,-LONG(4*d),-LONG(4*d));
            const RECT fit=aspectFit(source.width,source.height,face);
            const float width=float(box.right-box.left),height=float(box.bottom-box.top);
            if(!IsRectEmpty(&fit)&&width>0&&height>0) {
                // One homogeneous texture draw. D2D divides x/y by w per sample;
                // no strip boundaries or source-rectangle rounding can create seams.
                const float k=project.yaw;
                const float a=(settings.right?-k:k)/width;
                const float b=settings.right?1+k*box.right/width:1-k*box.left/width;
                const float nearEdge=float(settings.right?box.right:box.left);
                const float center=(box.top+box.bottom)*.5f;
                const D2D1_MATRIX_4X4_F perspective{
                    nearEdge*a+1+k,center*a,0,a,
                    0,1,0,0,
                    0,0,1,0,
                    nearEdge*(b-1-k),center*(b-1),0,b};
                if(glass.compositionContext)glass.compositionContext->DrawBitmap(bitmap,
                    D2D1::RectF(float(fit.left),float(fit.top),float(fit.right),float(fit.bottom)),
                    alpha,D2D1_INTERPOLATION_MODE_LINEAR,nullptr,&perspective);
                // HQ_CUBIC pre-downscale rejects this non-affine draw (E_INVALIDARG).
                // Linear samples the homogeneous quad continuously, without strips.
            }
        }
    }

    void drawRearCards(vetro::Finestra& glass,Card& card,Projection project,float alpha,bool perspective) {
        const float d=glass.dpi;
        const int layers=std::min(2,int(card.windows.size())-1);
        for(int layer=layers;layer>0;--layer){
            const auto& w=card.windows[(card.current+layer)%card.windows.size()];
            auto image=w.valid()?stampa::lastImage(w.hwnd):nullptr;
            auto& entry=card.rearImages[layer-1];
            if(!image||image->pid!=w.pid||image->tid!=w.tid||(w.generation&&image->generation!=w.generation)){
                entry={};continue;
            }
            if(entry.source.lock()!=image){
                entry={};
                if(auto b=snapshot(w,glass)){entry.source=image;entry.bitmap={b,[](ID2D1Bitmap* p){p->Release();}};}
            }
            auto back=project;
            const float amount=(card.previousSelection==(card.current+layer)%card.windows.size())?card.switchAmount(vetro::secondi()):0.f;
            const float depth=layer*(1-amount);
            const LONG room=settings.right?back.bounds.left:glass.W-back.bounds.right;
            const LONG dx=std::min(std::max(0L,room-1),LONG(std::lround(depth*12*d)));
            const LONG dy=std::min(std::max(0L,back.bounds.top),LONG(std::lround(depth*std::min(8.f,settings.spacing*.5f)*d)));
            OffsetRect(&back.bounds,settings.right?-dx:dx,-dy);
            back.bounds.bottom-=LONG(std::lround(depth*3*d));
            if(perspective)drawProjectedBitmap(glass,entry.bitmap.get(),back,alpha*(.94f-.07f*depth));
            else if(entry.bitmap){
                const auto size=entry.bitmap->GetPixelSize();
                const auto dst=aspectFit(size.width,size.height,back.bounds);
                glass.rt->DrawBitmap(entry.bitmap.get(),D2D1::RectF(dst.left,dst.top,dst.right,dst.bottom),alpha*(.94f-.07f*depth));
            }
        }
        for(int i=layers;i<int(card.rearImages.size());++i)card.rearImages[i]={};
    }

    void drawProjection(vetro::Finestra& glass,Card& card,float alpha) {
        const RECT box=card.presentation(glass.dpi,settings.right);
        auto project=Projection{box,bool(settings.right),Projection::depth*(1-.18f*card.lift)};
        const float d=glass.dpi;
        drawRearCards(glass,card,project,alpha,true);
        auto path=project.shape(glass.f2d);
        if(!path)return;
        glass.pen->SetColor(stageFill(glass,(.88f+.12f*card.lift)*alpha*settings.cardOpacity/100.f));
        glass.rt->FillGeometry(path,glass.pen);
        const Projection image{card.frontImage(box,d,settings.right),project.right,project.yaw};
        drawProjectedBitmap(glass,card.bitmap,image,alpha*(1-.22f*card.switchAmount(vetro::secondi())));
        path->Release();
        const RECT icon=projectedIcon(box,d);
        if(card.icon)glass.rt->DrawBitmap(card.icon,{float(icon.left),float(icon.top),float(icon.right),float(icon.bottom)},alpha);
    }
    D2D1_COLOR_F stageFill(const vetro::Finestra& glass,float opacity) const {
        if(settings.background==2) {
            const auto c=settings.backgroundColor;
            return D2D1::ColorF(float(c&255)/255,float((c>>8)&255)/255,float((c>>16)&255)/255,opacity);
        }
        return glass.scuro?D2D1::ColorF(.10f,.12f,.16f,opacity):D2D1::ColorF(.93f,.95f,.98f,opacity);
    }
    void draw(Rail& rail) {
        auto& v=rail.glass;if(!v.inizia(0))return;
        rail.renderFrames++;rail.foreground=GetAncestor(GetForegroundWindow(),GA_ROOT);rail.language=testi::attuale();
        testi::aggiornaFormato(v.fdw,rail.text);
        if(rail.hidden){
            if(rail.inputMaskInstalled){rail.inputMask.clear();rail.inputMaskInstalled=false;SetWindowRgn(v.fin,nullptr,FALSE);}
            v.finisci();return;
        }
        if(settings.background==0){
            // HTTRANSPARENT alone only forwards within the same input thread.
            // Exclude the gaps from the HWND itself so windows in other processes
            // receive clicks too. Cache geometry to avoid synthetic mouse loops.
            std::vector<LONG> mask;
            auto append=[&](const Card& card){
                if(card.opacity<=0)return;
                const RECT box=card.presentation(v.dpi,settings.right);
                const Projection projection{box,bool(settings.right),Projection::depth*(1-.18f*card.lift)};
                for(auto uv:{D2D1::Point2F(0,0),D2D1::Point2F(1,0),D2D1::Point2F(1,1),D2D1::Point2F(0,1)}){
                    const auto point=settings.perspective?projection.project(uv.x,uv.y):
                        D2D1::Point2F(box.left+uv.x*(box.right-box.left),box.top+uv.y*(box.bottom-box.top));
                    mask.push_back(LONG(std::lround(point.x)));mask.push_back(LONG(std::lround(point.y)));
                }
                const RECT icon=projectedIcon(box,v.dpi);
                mask.insert(mask.end(),{icon.left,icon.top,icon.right,icon.bottom});
            };
            for(const auto& card:rail.cards)append(card);
            for(const auto& card:rail.departing)append(card);
            if(rail.hover>=0&&rail.hover<int(rail.cards.size())){
                const auto& card=rail.cards[rail.hover];
                for(int i=0;i<3;++i)if(i==2||card.windows.size()>1){
                    const auto r=rail.control(card,i);
                    mask.insert(mask.end(),{r.left,r.top,r.right,r.top,r.right,r.bottom,r.left,r.bottom,r.left,r.top,r.right,r.bottom});
                }
            }
            if(mask!=rail.inputMask||!rail.inputMaskInstalled){
                HRGN region=CreateRectRgn(0,0,0,0);
                for(size_t i=0;i+11<mask.size();i+=12){
                    POINT polygon[4];for(int j=0;j<4;++j)polygon[j]={mask[i+j*2],mask[i+j*2+1]};
                    HRGN card=CreatePolygonRgn(polygon,4,WINDING);
                    HRGN icon=CreateRectRgn(mask[i+8],mask[i+9],mask[i+10],mask[i+11]);
                    CombineRgn(region,region,card,RGN_OR);CombineRgn(region,region,icon,RGN_OR);
                    DeleteObject(card);DeleteObject(icon);
                }
                if(!SetWindowRgn(v.fin,region,FALSE))DeleteObject(region);
                rail.inputMask=std::move(mask);rail.inputMaskInstalled=true;
            }
        }
        if(settings.background!=0&&settings.railOpacity>0){
            v.pen->SetColor(stageFill(v,settings.railOpacity/100.f));
            v.rt->FillRectangle({0,0,float(v.W),float(v.H)},v.pen);
        }
        const float d=v.dpi;
        auto drawCard=[&](Card& c,bool outgoing){
            if(c.generation!=v.giroRt){if(outgoing)c.release();else preview(rail,c);}
            const auto& w=c.source();if((!outgoing&&!w.valid())||c.opacity<=0)return;
            const float alpha=float(c.opacity);
            if(!outgoing&&!c.icon&&icon)c.icon=icon(v.rt,w.icon,96);
            if(settings.perspective){drawProjection(v,c,alpha);return;}
            auto r=c.presentation(d,settings.right);D2D1_RECT_F f{float(r.left),float(r.top),float(r.right),float(r.bottom)};
            drawRearCards(v,c,Projection{r,bool(settings.right)},alpha,false);
            const float cardAlpha=std::clamp(settings.cardOpacity,0,100)/100.0f;
            v.pen->SetColor(stageFill(v,(.88f+.12f*c.lift)*alpha*cardAlpha));v.rt->FillRoundedRectangle({f,8*d,8*d},v.pen);
            if(c.bitmap){auto size=c.bitmap->GetPixelSize();RECT dest=c.frontImage(r,d,settings.right);dest.bottom-=int(25*d);dest=aspectFit(size.width,size.height,dest,false);v.rt->DrawBitmap(c.bitmap,{float(dest.left),float(dest.top),float(dest.right),float(dest.bottom)},alpha);}
            if(c.icon)v.rt->DrawBitmap(c.icon,{f.left+4*d,f.bottom-23*d,f.left+24*d,f.bottom-3*d},alpha);
            std::wstring label=w.name;if(c.windows.size()>1)label+=L" ("+std::to_wstring(c.current+1)+L"/"+std::to_wstring(c.windows.size())+L")";
            v.testo(label,rail.text,{f.left+28*d,f.bottom-25*d,f.right-4*d,f.bottom},v.inchiostro(alpha));
        };
        for(auto& c:rail.departing)drawCard(c,true);
        for(size_t i=0;i<rail.cards.size();++i)drawCard(rail.cards[i],false);
        if(rail.hover>=0&&rail.hover<int(rail.cards.size())){
            const auto& card=rail.cards[rail.hover];
            for(int i=0;i<3;++i){
                if(i<2&&card.windows.size()<2)continue;
                const auto r=rail.control(card,i);
                const D2D1_RECT_F b{float(r.left),float(r.top),float(r.right),float(r.bottom)};
                const float x=(b.left+b.right)/2,y=(b.top+b.bottom)/2,k=(i==2?4:6)*d;
                const float radius=(i==2?9:11)*d;
                POINT pointer{};GetCursorPos(&pointer);ScreenToClient(v.fin,&pointer);
                const bool hot=PtInRect(&r,pointer),pressed=hot&&GetKeyState(VK_LBUTTON)<0;
                const float shade=pressed?.85f:hot?.72f:.48f;
                v.pen->SetColor(v.scuro?D2D1::ColorF(.08f,.09f,.11f,shade):D2D1::ColorF(.98f,.98f,1.f,shade));
                v.rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x,y),radius,radius),v.pen);
                v.pen->SetColor(v.inchiostro());
                if(i==2){
                    v.rt->DrawLine({x-k,y-k},{x+k,y+k},v.pen,1.5f*d);
                    v.rt->DrawLine({x+k,y-k},{x-k,y+k},v.pen,1.5f*d);
                }else{
                    const float direction=i==0?-1.f:1.f;
                    v.rt->DrawLine({x-direction*k,y-k},{x+direction*k,y},v.pen,1.5f*d);
                    v.rt->DrawLine({x+direction*k,y},{x-direction*k,y+k},v.pen,1.5f*d);
                    for(auto p:{D2D1::Point2F(x-direction*k,y-k),D2D1::Point2F(x+direction*k,y),D2D1::Point2F(x-direction*k,y+k)})
                        v.rt->FillEllipse(D2D1::Ellipse(p,.75f*d,.75f*d),v.pen);
                }
            }
            if(card.windows.size()>1){
                const auto box=card.presentation(d,settings.right);
                const auto close=rail.control(card,2);
                const float cx=(box.left+box.right)*.5f;
                v.testo(std::to_wstring(card.current+1)+L"/"+std::to_wstring(card.windows.size()),rail.text,
                    {cx-22*d,float(close.top),cx+22*d,float(close.bottom)},v.inchiostro());
            }
        }
        v.finisci();
    }
    void openPeek(Rail& rail,const Window& w) {
        closePeek();if(!settings.peek||!w.valid()||rail.blocked||rail.suppressed)return;
        if(!peek.glass.crea(L"TLauncher.Native.StagePeek",vetro::procedura<Peek>,&peek,false))return;
        peek.source=w;const float d=rail.glass.dpi;RECT a=work(rail,false),rr{};GetWindowRect(rail.glass.fin,&rr);
        RECT wr{};GetWindowRect(w.hwnd,&wr);int sw=wr.right-wr.left,sh=wr.bottom-wr.top;
        bool cached=IsIconic(w.hwnd)||!settings.peekLive;
        if(cached){peek.bitmap=snapshot(w,peek.glass);if(!peek.bitmap){closePeek();return;}auto s=peek.bitmap->GetPixelSize();sw=s.width;sh=s.height;}
        const int available=int(a.right-a.left-((IsRectEmpty(&rail.reservation)?rr.right-rr.left:0))-32*d);
        if(available<80*d||a.bottom-a.top<96*d||sw<=0||sh<=0){closePeek();return;}
        peek.glass.dpi=d;
        RECT r=aspectFit(sw,sh,{0,0,std::min(int(settings.peekSize*d),available),int((a.bottom-a.top)*.8)},!cached);
        int width=r.right-r.left+16,height=r.bottom-r.top+16;
        int x=std::clamp(int(settings.right?rr.left-width-int(12*d):rr.right+int(12*d)),int(a.left),std::max(int(a.left),int(a.right)-width)),y=std::clamp(int(rr.top),int(a.top),std::max(int(a.top),int(a.bottom)-height));
        peek.glass.posiziona(x,y,width,height);const bool animatePeek=settings.peekAnimation&&motion::enabled();peek.glass.alfa(animatePeek?0:1);
        if(!cached&&SUCCEEDED(DwmRegisterThumbnail(peek.glass.fin,w.hwnd,&peek.thumbnail))) {
            SIZE sz{};DwmQueryThumbnailSourceSize(peek.thumbnail,&sz);RECT dest=aspectFit(sz.cx,sz.cy,{8,8,width-8,height-8});
            DWM_THUMBNAIL_PROPERTIES p{};p.dwFlags=DWM_TNP_RECTDESTINATION|DWM_TNP_VISIBLE|DWM_TNP_OPACITY;p.rcDestination=dest;p.fVisible=TRUE;p.opacity=255;DwmUpdateThumbnailProperties(peek.thumbnail,&p);
        }
        ShowWindow(peek.glass.fin,SW_SHOWNOACTIVATE);peek.draw();
        if(animatePeek){peek.start=vetro::secondi();vetro::battito(peek.glass.fin,1);}
    }
};
} // namespace stage
