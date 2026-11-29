// TLauncher Phase 1 namespace/profile boundary. Rendering is owned by FluidWin.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>
#include <cwctype>
#include <fstream>
#include <filesystem>

namespace tlauncher {
inline std::wstring environment(const wchar_t* name) {
    DWORD n=GetEnvironmentVariableW(name,nullptr,0);
    if(!n || n>32768) return {};
    std::wstring value(n,L'\0');
    const DWORD got=GetEnvironmentVariableW(name,value.data(),n);
    if(!got || got>=n) return {};
    value.resize(got);return value;
}
struct ExecutionMode {bool isolated=false,valid=true;std::wstring path;};
inline const ExecutionMode& mode() {
    // Some subsystem objects consult profile identity before wWinMain. Resolve
    // explicit command-line and inherited state here, before any key is cached.
    static const ExecutionMode value=[] {
        ExecutionMode m;
        SetLastError(ERROR_SUCCESS);
        const DWORD length=GetEnvironmentVariableW(L"TLAUNCHER_NATIVE_TRIAL_DIR",nullptr,0);
        m.isolated=length!=0||GetLastError()!=ERROR_ENVVAR_NOT_FOUND;
        if(m.isolated){m.path=environment(L"TLAUNCHER_NATIVE_TRIAL_DIR");m.valid=!m.path.empty();}
        int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
        if(!argv){m.valid=false;return m;}
        bool explicitTrial=false;
        for(int i=1;i<argc;++i)if(!wcscmp(argv[i],L"--trial-dir")){
            if(explicitTrial||++i>=argc||!argv[i][0]||(m.isolated&&_wcsicmp(m.path.c_str(),argv[i]))) {
                m.valid=false;m.isolated=true;break;
            }
            explicitTrial=true;m.isolated=true;m.path=argv[i];
        }
        LocalFree(argv);
        if(!m.isolated){
            wchar_t local[MAX_PATH]{};
            if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local)))m.valid=false;
            else m.path=(std::filesystem::path(local)/L"TDesk"/L"Profile").wstring();
        }
        return m;
    }();
    return value;
}
inline bool trial(){return mode().isolated;}
inline const std::wstring& profile(){return mode().path;}
inline bool plainDirectory(const std::filesystem::path& p) {
    const DWORD a=GetFileAttributesW(p.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY) &&
        !(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
inline bool validateProduction(bool create) {
    if(!mode().valid||trial())return false;
    const std::filesystem::path path(profile());
    if(path.empty() || !path.is_absolute()) return false;
    const auto product=path.parent_path();
    if(GetFileAttributesW((product/L"migration-v1.pending").c_str())!=INVALID_FILE_ATTRIBUTES)return false;
    for(auto p=product.parent_path();!p.empty();) {
        if(!plainDirectory(p)) return false;
        const auto parent=p.parent_path();
        if(parent==p) break;
        p=parent;
    }
    for(const auto& p:{product,path}) {
        if(create && GetFileAttributesW(p.c_str())==INVALID_FILE_ATTRIBUTES &&
            !CreateDirectoryW(p.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
        if(!plainDirectory(p)) return false;
    }
    return true;
}
// Dock pins belong to this profile. Native TEST never writes Windows Taskbar pins.
inline std::filesystem::path dockPins() {return std::filesystem::path(profile())/L"DockPins";}
inline bool ownsDockPin(const std::wstring& file) {
    const auto dir=dockPins();const auto p=std::filesystem::path(file);
    const DWORD a=GetFileAttributesW(dir.c_str());
    return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_REPARSE_POINT)&&
        !_wcsicmp(p.parent_path().c_str(),dir.c_str())&&!_wcsicmp(p.extension().c_str(),L".lnk");
}
inline std::wstring profileName() {
    const auto& path=profile();const auto i=path.find_last_of(L"\\/");
    return i==std::wstring::npos?std::wstring():path.substr(i+1);
}
inline const wchar_t* registry() {
    static const std::wstring key=trial() ? L"Software\\TLauncher\\NativeBase\\Profiles\\"+profileName() : L"Software\\TDesk\\Profile";
    return key.c_str();
}
inline const wchar_t* settingsRegistry() {
    static const std::wstring key=std::wstring(registry())+L"\\Impostazioni";return key.c_str();
}
inline const wchar_t* bannerRegistry() {
    static const std::wstring key=std::wstring(registry())+L"\\Banner";return key.c_str();
}
inline bool validateTrial() {
    if(!mode().valid||!trial())return false;
    const auto& path=profile();const auto leaf=profileName();
    if(path.size()<4 || path.size()>220 || path[1]!=L':' || path[2]!=L'\\' ||
       path.find(L"..")!=std::wstring::npos || leaf.rfind(L"tlauncher-native-trial-",0)!=0) return false;
    for(wchar_t c:leaf) if(!((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'-')) return false;
    wchar_t full[32768];
    DWORD n=GetFullPathNameW(path.c_str(),32768,full,nullptr);
    if(!n || n>=32768 || _wcsicmp(full,path.c_str())) return false;
    for(std::filesystem::path p(path);!p.empty();) {
        const DWORD attributes=GetFileAttributesW(p.c_str());
        if(attributes==INVALID_FILE_ATTRIBUTES || (attributes&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
        auto parent=p.parent_path();if(parent==p)break;p=parent;
    }
    const auto markerPath=std::filesystem::path(path)/L".tlauncher-native-trial";
    const DWORD attributes=GetFileAttributesW(markerPath.c_str());
    if(attributes==INVALID_FILE_ATTRIBUTES ||
       (attributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))) return false;
    std::ifstream marker(markerPath,std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(marker)),std::istreambuf_iterator<char>());
    return text=="tlauncher-native isolated profile v1\n";
}
}
