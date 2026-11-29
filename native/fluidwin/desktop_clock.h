#pragma once
#include "tlauncher_identity.h"
#include "testi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <shellscalingapi.h>
#include <string>
#include <vector>
#include <windowsx.h>
#include <usp10.h>
#include <fstream>
#include <unordered_set>

namespace desktopclock {
struct Settings {
    bool enabled=false, locked=true, clickThrough=true, date=true, seconds=false;
    int style=0, scale=100, opacity=72, language=0; // System / Vietnamese / English
    COLORREF color=RGB(185,231,245);
    std::wstring font, display;
    int x=-1,y=-1;
    std::array<int,3> lineOpacity{100,100,100};
    std::array<int,6> lineOffsets{}; // X/Y in design units: time, weekday, date.
    bool operator==(const Settings&)const=default;
};
struct Monitor {
    HMONITOR handle=nullptr;
    RECT area{};
    std::wstring name;
    bool primary=false;
};
inline std::vector<Monitor> monitors() {
    std::vector<Monitor> result;
    EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR h,HDC,LPRECT,LPARAM data)->BOOL {
        MONITORINFOEXW info{};info.cbSize=sizeof(info);
        if(GetMonitorInfoW(h,&info))
            reinterpret_cast<std::vector<Monitor>*>(data)->push_back({h,info.rcWork,info.szDevice,bool(info.dwFlags&MONITORINFOF_PRIMARY)});
        return TRUE;
    },reinterpret_cast<LPARAM>(&result));
    return result;
}
inline std::array<int,4> fontRegistrations{};
inline void registerFonts() {
    static bool loaded=false;
    if(loaded)return;
    loaded=true;
    wchar_t executable[32768]{};
    const DWORD length=GetModuleFileNameW(nullptr,executable,DWORD(std::size(executable)));
    if(!length||length>=std::size(executable))return;
    const auto base=std::filesystem::path(executable).parent_path()/L"assets"/L"widget";
    size_t index=0;
    for(const auto* file:{L"steelfish rg.ttf",L"steelfish rg it.ttf",L"la Compagnie des Ombres.ttf",L"Gravity-Light.ttf"})
        fontRegistrations[index++]=AddFontResourceExW((base/file).c_str(),FR_PRIVATE,nullptr);
}
inline HWND desktopHost() {
    HWND result=nullptr;
    EnumWindows([](HWND h,LPARAM state)->BOOL{
        if(IsWindowVisible(h)&&FindWindowExW(h,nullptr,L"SHELLDLL_DefView",nullptr)){
            *reinterpret_cast<HWND*>(state)=h;
            return FALSE;
        }
        return TRUE;
    },reinterpret_cast<LPARAM>(&result));
    return result;
}

class Clock {
public:
    Clock()=default;
    Clock(const Clock&)=delete;
    Clock& operator=(const Clock&)=delete;
    ~Clock(){stop();}
    std::function<void(const Settings&)> moved;
    std::function<void(const std::wstring&)> diagnostic;
#ifdef TLAUNCHER_NATIVE_CI
    SYSTEMTIME frozen{};
    std::vector<unsigned> ciPixels;
    SIZE ciSize{};
    std::vector<std::wstring> ciFaces;
    int ciFallbacks=0;
#endif

    void configure(const Settings& next,bool second,bool refresh=false) {
        if(!refresh&&next==config&&hwnd&&language==testi::attuale())return;
        config=next;
        secondClock=second;
        language=testi::attuale();
        if(!config.enabled){stop();return;}
        auto list=monitors();
        auto selected=std::find_if(list.begin(),list.end(),[&](const Monitor& m){return !config.display.empty()?m.name==config.display:m.primary;});
        if(selected==list.end()){stop();return;}
        if(second&&config.display.empty()&&list.size()>1){
            auto alternate=std::find_if(list.begin(),list.end(),[](const Monitor& m){return !m.primary;});
            if(alternate!=list.end())selected=alternate;
        }
        screen=*selected;
        registerFonts();
        if(!hwnd){
            WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"TLauncher.Native.DesktopClock";
            cls.lpfnWndProc=procedure;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&cls);
            hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"TLauncher Desktop Clock",
                WS_POPUP,0,0,1,1,nullptr,nullptr,cls.hInstance,this);
            if(!hwnd)return;
        }
        LONG_PTR flags=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        if(config.clickThrough)flags|=WS_EX_TRANSPARENT;
        else flags&=~WS_EX_TRANSPARENT;
        SetWindowLongPtrW(hwnd,GWL_EXSTYLE,flags);
        render();
        ShowWindow(hwnd,SW_SHOWNOACTIVATE);
        order();
    }

#ifdef TLAUNCHER_NATIVE_CI
    HWND ciHandle()const{return hwnd;}
#endif
    void stop() {
        if(!hwnd)return;
        KillTimer(hwnd,1);
        if(GetCapture()==hwnd)ReleaseCapture();
        DestroyWindow(hwnd);hwnd=nullptr;
    }

    void order() {
        if(!hwnd)return;
        HWND desktop=desktopHost(),above=desktop?GetWindow(desktop,GW_HWNDPREV):nullptr;
        if(above==hwnd)return;
        const UINT flags=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER;
        if(desktop&&above)SetWindowPos(hwnd,above,0,0,0,0,flags);
        else SetWindowPos(hwnd,HWND_BOTTOM,0,0,0,0,flags);
    }

private:
    Settings config;
    Monitor screen;
    HWND hwnd=nullptr;
    int language=-1;
    bool dragging=false,secondClock=false;
    POINT anchor{},origin{},canvasShift{};
    std::unordered_set<std::wstring> loggedFaces;

    static LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM w,LPARAM l) {
        if(msg==WM_NCCREATE)SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
        auto* self=reinterpret_cast<Clock*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(self)switch(msg){
            case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
            case WM_NCHITTEST:if(self->config.clickThrough)return HTTRANSPARENT;break;
            case WM_TIMECHANGE:
            case WM_TIMER:self->render();return 0;
            case WM_LBUTTONDOWN:
                if(!self->config.locked&&!self->config.clickThrough) {
                    RECT bounds{};GetWindowRect(h,&bounds);
                    self->origin={bounds.left,bounds.top};
                    GetCursorPos(&self->anchor);
                    self->dragging=true;SetCapture(h);
                }
                return 0;
            case WM_MOUSEMOVE:
                if(self->dragging){
                    POINT point{};GetCursorPos(&point);
                    SetWindowPos(h,nullptr,self->origin.x+point.x-self->anchor.x,self->origin.y+point.y-self->anchor.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
                }
                return 0;
            case WM_LBUTTONUP:
                if(self->dragging){self->dragging=false;ReleaseCapture();self->savePosition();}
                return 0;
            case WM_CAPTURECHANGED:self->dragging=false;return 0;
        }
        return DefWindowProcW(h,msg,w,l);
    }

    void savePosition() {
        RECT bounds{};GetWindowRect(hwnd,&bounds);
        const auto current=MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST);
        for(const auto& monitor:monitors())if(monitor.handle==current){screen=monitor;break;}
        config.display=screen.name;
        config.x=bounds.left-screen.area.left-canvasShift.x;
        config.y=bounds.top-screen.area.top-canvasShift.y;
        if(moved)moved(config);
        render();
    }

    void render() {
        if(!hwnd)return;
        SYSTEMTIME time{};GetLocalTime(&time);
#ifdef TLAUNCHER_NATIVE_CI
        if(frozen.wYear)time=frozen;
        ciFaces.clear();ciFallbacks=0;
#endif
        const int interval=config.seconds?1000-time.wMilliseconds:60000-time.wSecond*1000-time.wMilliseconds;
        SetTimer(hwnd,1,UINT(std::max(20,interval)),nullptr);
        if(dragging)return;

        UINT dpi=96,yDpi=96;
        if(FAILED(GetDpiForMonitor(screen.handle,MDT_EFFECTIVE_DPI,&dpi,&yDpi)))dpi=96;
        #ifdef TLAUNCHER_NATIVE_CI
        if(frozen.wYear)dpi=96;
#endif
        const float scale=config.scale*dpi/9600.f;
        HDC screenDC=GetDC(nullptr);
        if(!screenDC)return;
        HDC dc=CreateCompatibleDC(screenDC);
        if(!dc){ReleaseDC(nullptr,screenDC);return;}
        wchar_t systemLocale[LOCALE_NAME_MAX_LENGTH]{};
        if(!GetUserDefaultLocaleName(systemLocale,LOCALE_NAME_MAX_LENGTH))lstrcpynW(systemLocale,L"en-US",LOCALE_NAME_MAX_LENGTH);
        const wchar_t* locale=config.language==1?L"vi-VN":config.language==2?L"en-US":systemLocale;
        const bool vietnamese=_wcsnicmp(locale,L"vi",2)==0;
        const bool english=_wcsnicmp(locale,L"en",2)==0;
        wchar_t hour[40]{},weekday[128]{},date[128]{};
        GetTimeFormatEx(locale,0,&time,config.seconds?L"HH:mm:ss":L"HH:mm",hour,40);
        GetDateFormatEx(locale,0,&time,L"dddd",weekday,128,nullptr);
        if(config.style==0&&english){
            wchar_t month[48]{};GetDateFormatEx(L"en-US",0,&time,L"MMMM",month,48,nullptr);
            const auto day=time.wDay;
            const wchar_t* suffix=day>=11&&day<=13?L"th":day%10==1?L"st":day%10==2?L"nd":day%10==3?L"rd":L"th";
            swprintf(date,128,L"%u%ls %ls %u",unsigned(day),suffix,month,unsigned(time.wYear));
        }else GetDateFormatEx(locale,0,&time,L"d MMMM yyyy",date,128,nullptr);
        if(config.style==0)CharUpperBuffW(date,DWORD(wcslen(date)));
        const bool classic=config.style==0;
        const wchar_t* straight=config.font.empty()?(classic?L"Steelfish Rg":L"Gravity"):config.font.c_str();
        const wchar_t* script=config.font.empty()&&classic?L"la Compagnie des Ombres":straight;
        struct Run {std::wstring text;HFONT font;COLORREF color;RECT rect;SCRIPT_STRING_ANALYSIS shaping=nullptr;int line;};
        std::vector<Run> runs;
        RECT canvas{0,0,LONG(320*scale),LONG((config.date?(classic?230:135):105)*scale)};
        RECT defaultCanvas=canvas;
        const auto layout=[&](const wchar_t* value,const wchar_t* face,int size,int base,COLORREF color,int line){
            const int px=std::max(1,int(size*scale));
            HFONT font=CreateFontW(classic?px:-px,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,face);
            if(!font)return;
            const auto previous=SelectObject(dc,font);SIZE extent{};
            auto covers=[&](const wchar_t* text){
                std::vector<WORD> glyphs(wcslen(text));
                return GetGlyphIndicesW(dc,text,int(glyphs.size()),glyphs.data(),GGI_MARK_NONEXISTING_GLYPHS)!=GDI_ERROR&&
                    std::find(glyphs.begin(),glyphs.end(),WORD(0xffff))==glyphs.end();
            };
            const bool missing=!covers(value);
            // Choose a compatible complete face for the whole run before shaping.
            // Never split Vietnamese clusters or synthesize accents geometrically.
            if(missing&&vietnamese&&config.font.empty()){
                SelectObject(dc,previous);DeleteObject(font);
                const bool handwritten=wcscmp(face,script)==0&&wcscmp(script,straight)!=0;
                const wchar_t* fallback=handwritten?L"Segoe Print":L"Bahnschrift SemiCondensed";
                // Preserve Classic's three-layer ink proportions. Segoe Print's
                // ascenders/marks occupy much more of the em than the bundled script.
                const int fallbackPx=handwritten?std::max(1,int(px*.78f)):px;
                const int averageWidth=handwritten?0:std::max(1,int(px*.34f));
                font=CreateFontW(classic?fallbackPx:-fallbackPx,averageWidth,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,fallback);
                if(!font)return;
                SelectObject(dc,font);
            }
            wchar_t selected[LF_FACESIZE]{};GetTextFaceW(dc,LF_FACESIZE,selected);
            SCRIPT_STRING_ANALYSIS shaping=nullptr;
            std::wstring rendered=value;
            if(missing||vietnamese)ScriptStringAnalyse(dc,value,int(wcslen(value)),0,-1,
                SSA_GLYPHS|SSA_FALLBACK|SSA_LINK,0,nullptr,nullptr,nullptr,nullptr,nullptr,&shaping);
            if(shaping)extent=*ScriptString_pSize(shaping);
            else GetTextExtentPoint32W(dc,rendered.c_str(),int(rendered.size()),&extent);
            const auto message=std::wstring(L"clock requested=")+face+L" selected="+selected+
                (shaping?L" shaping=Uniscribe":L" shaping=native-complete-face")+L" locale="+locale;
            if(diagnostic&&loggedFaces.insert(message).second)diagnostic(message);
#ifdef TLAUNCHER_NATIVE_CI
            ciFaces.push_back(selected);if(missing)++ciFallbacks;
#endif
            SelectObject(dc,previous);
            const LONG halfWidth=(std::max(1L,extent.cx)+1)/2;
            const LONG center=classic?120:defaultCanvas.right/2,top=LONG(base*scale);
            RECT rect{center-halfWidth,top,center+halfWidth,top+px+8};
            const LONG padding=classic?std::max(8,px):8;
            const auto include=[&](RECT& bounds){
                bounds.left=std::min(bounds.left,rect.left-padding);bounds.top=std::min(bounds.top,rect.top-padding);
                bounds.right=std::max(bounds.right,rect.right+padding);bounds.bottom=std::max(bounds.bottom,rect.bottom+padding);
            };
            include(defaultCanvas);
            OffsetRect(&rect,LONG(std::lround(config.lineOffsets[line*2]*scale)),
                LONG(std::lround(config.lineOffsets[line*2+1]*scale)));
            include(canvas);
            runs.push_back({std::move(rendered),font,color,rect,shaping,line});
        };
        layout(hour,straight,classic?100:70,0,config.color,0);
        if(config.date){
            layout(date,straight,classic?35:27,classic?150:86,config.color,2);
            if(classic)layout(weekday,script,85,70,config.color==RGB(185,231,245)?RGB(220,247,255):config.color,1);
        }
        const int width=std::max(1,std::min(int(screen.area.right-screen.area.left),int(canvas.right-canvas.left)));
        const int height=std::max(1,std::min(int(screen.area.bottom-screen.area.top),int(canvas.bottom-canvas.top)));
        BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),width,-height,1,32,BI_RGB,0,0,0,0};
        void* data=nullptr;
        HBITMAP bitmap=CreateDIBSection(screenDC,&info,DIB_RGB_COLORS,&data,nullptr,0);
        if(!bitmap||!data){
            if(bitmap)DeleteObject(bitmap);
            for(auto& run:runs){if(run.shaping)ScriptStringFree(&run.shaping);DeleteObject(run.font);}
            DeleteDC(dc);ReleaseDC(nullptr,screenDC);
            return;
        }
        auto old=SelectObject(dc,bitmap);
        auto* pixels=static_cast<unsigned*>(data);
        std::fill_n(pixels,size_t(width)*height,0u);
        SetBkMode(dc,TRANSPARENT);
        const size_t count=size_t(width)*height;
        const bool separate=std::any_of(runs.begin(),runs.end(),[&](const Run& run){return config.lineOpacity[run.line]!=100;});
        std::vector<unsigned> layers;
        if(separate)layers.resize(count);
        for(auto& run:runs){
            if(separate)std::fill_n(pixels,count,0u);
            RECT rect=run.rect;OffsetRect(&rect,-canvas.left,-canvas.top);
            const auto previous=SelectObject(dc,run.font);SetTextColor(dc,run.color);
            if(run.shaping){
                const SIZE extent=*ScriptString_pSize(run.shaping);
                ScriptStringOut(run.shaping,(rect.left+rect.right-extent.cx)/2,(rect.top+rect.bottom-extent.cy)/2,0,nullptr,0,0,FALSE);
                ScriptStringFree(&run.shaping);
            }else{
                DrawTextW(dc,run.text.c_str(),-1,&rect,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_NOCLIP);

            }
            SelectObject(dc,previous);DeleteObject(run.font);
            if(separate){
                GdiFlush();
                const unsigned opacity=unsigned(config.lineOpacity[run.line]);
                for(size_t i=0;i<count;++i){
                    const auto rgb=pixels[i]&0xffffff;
                    if(!rgb)continue;
                    const auto alpha=std::max({rgb&255,(rgb>>8)&255,rgb>>16});
                    const auto inverse=255-(alpha*opacity+50)/100;
                    const unsigned src=rgb|(alpha<<24), dst=layers[i];
                    unsigned out=0;
                    for(int shift=0;shift<32;shift+=8)
                        out|=((((src>>shift)&255)*opacity+50)/100+(((dst>>shift)&255)*inverse+127)/255)<<shift;
                    layers[i]=out;
                }
            }
        }
        GdiFlush();
        if(separate)std::copy(layers.begin(),layers.end(),pixels);
        else for(size_t i=0;i<count;++i){
            const unsigned rgb=pixels[i]&0xffffff;
            const unsigned alpha=std::max({rgb&255,(rgb>>8)&255,rgb>>16});
            pixels[i]=rgb|(alpha<<24);
        }
#ifdef TLAUNCHER_NATIVE_CI
        ciPixels.assign(pixels,pixels+size_t(width)*height);ciSize={width,height};
#endif
        const auto& area=screen.area;
        const LONG defaultWidth=std::min(area.right-area.left,defaultCanvas.right-defaultCanvas.left);
        canvasShift={canvas.left-defaultCanvas.left,canvas.top-defaultCanvas.top};
        POINT pos{area.left+(config.x==-1?(area.right-area.left-defaultWidth)/2:config.x)+canvasShift.x,
                  area.top+(config.y==-1?int((secondClock&&screen.primary?300:70)*scale):config.y)+canvasShift.y};
        pos.x=std::clamp(pos.x,area.left,area.right-width);
        pos.y=std::clamp(pos.y,area.top,area.bottom-height);
        SIZE size{width,height};POINT source{};
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(config.opacity*255/100),AC_SRC_ALPHA};
        UpdateLayeredWindow(hwnd,screenDC,&pos,&size,dc,&source,0,&blend,ULW_ALPHA);
        SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(nullptr,screenDC);
    }
};
} // namespace desktopclock
