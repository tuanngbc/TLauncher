#pragma once
#include "app_organization.h"
#include <map>

namespace filemanager {
inline std::wstring settings(){return std::wstring(tlauncher::registry())+L"\\FileManager";}
inline std::wstring quote(const std::wstring& value){
    std::wstring out=L"\"";size_t slashes=0;
    for(wchar_t c:value){if(c==L'\\'){++slashes;continue;}if(c==L'\"')out.append(slashes*2+1,L'\\');else out.append(slashes,L'\\');slashes=0;out+=c;}
    out.append(slashes*2,L'\\');return out+L"\"";
}
inline std::filesystem::path directory(){
    wchar_t path[32768]{};GetModuleFileNameW(nullptr,path,32768);return std::filesystem::path(path).parent_path()/L"file-manager";
}
inline std::filesystem::path executable(){
    static const std::filesystem::path cached=[]()->std::filesystem::path{
    auto root=directory();std::ifstream file(root/L"entry.txt");std::string entry;std::getline(file,entry);
    if(!entry.empty()&&entry.back()=='\r')entry.pop_back();
    auto relative=std::filesystem::path(entry);
    if(entry.empty()||relative.is_absolute()||relative.has_root_name())return {};
    for(const auto& component:relative)if(component==L".."||component==L".")return {};
    const auto full=root/relative;
    if(GetFileAttributesW(full.c_str())==INVALID_FILE_ATTRIBUTES||_wcsicmp(relative.filename().c_str(),L"rustyfiles.exe"))return {};
    return full;
    }();return cached;
}
inline bool available(){return !executable().empty();}
inline bool enabled(){return appcatalog::read(settings(),L"UseCompanion")==L"1";}
inline void enable(bool value){appcatalog::write(settings(),L"UseCompanion",value?L"1":L"0");}
inline bool open(const std::wstring& folder=L"",bool force=false){
    if(!force&&!enabled())return false;const auto exe=executable();if(exe.empty())return false;
    // Isolate companion preferences too. It never inherits another installation's
    // experimental desktop/Dock settings, nor starts with the TDesk shell.
    const auto config=std::filesystem::path(tlauncher::profile())/L"companions"/L"rustyfiles";
    std::error_code ec;std::filesystem::create_directories(config,ec);if(ec)return false;
    const auto preferences=config/L"settings.toml";
    if(!std::filesystem::exists(preferences)){
        // RustyFiles defaults to staying in its tray after its last window closes.
        // This companion is deliberately a file browser, not another background shell.
        std::ofstream prefs(preferences);prefs<<"dock_enabled = false\nrun_in_background = false\nbackground_offered = true\nhyperdrive_enabled = false\ncatch_explorer_windows = false\n";if(!prefs)return false;
    }
    std::map<std::wstring,std::wstring> env;
    if(auto block=GetEnvironmentStringsW()){
        for(auto p=block;*p;p+=wcslen(p)+1){std::wstring item=p;const auto equals=item.find(L'=',item[0]==L'='?1:0);if(equals!=std::wstring::npos)env[item.substr(0,equals)]=item.substr(equals+1);}
        FreeEnvironmentStringsW(block);
    }
    for(auto i=env.begin();i!=env.end();)if(!_wcsicmp(i->first.c_str(),L"RUSTYFILES_CONFIG_DIR"))i=env.erase(i);else ++i;
    env[L"RUSTYFILES_CONFIG_DIR"]=config.wstring();std::vector<wchar_t> environment;
    for(const auto& [key,value]:env){auto item=key+L"="+value;environment.insert(environment.end(),item.begin(),item.end());environment.push_back(0);}environment.push_back(0);
    std::wstring command=quote(exe.wstring());if(!folder.empty())command+=L" "+quote(folder);
    STARTUPINFOW startup{sizeof(startup)};PROCESS_INFORMATION process{};
    if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,environment.data(),exe.parent_path().c_str(),&startup,&process))return false;
    CloseHandle(process.hThread);CloseHandle(process.hProcess);return true;
}
inline bool setText(const std::wstring& path,const wchar_t* name,const std::wstring& value){
    HKEY key=nullptr;if(RegCreateKeyExW(HKEY_CURRENT_USER,path.c_str(),0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr)!=ERROR_SUCCESS)return false;
    const auto result=RegSetValueExW(key,name,0,REG_SZ,(const BYTE*)value.c_str(),DWORD((value.size()+1)*sizeof(wchar_t)));RegCloseKey(key);return result==ERROR_SUCCESS;
}
inline std::wstring rawDefault(const std::wstring& path){
    DWORD bytes=0;const DWORD flags=RRF_RT_REG_SZ|RRF_RT_REG_EXPAND_SZ|RRF_NOEXPAND;
    if(RegGetValueW(HKEY_CURRENT_USER,path.c_str(),L"",flags,nullptr,nullptr,&bytes)!=ERROR_SUCCESS||bytes>65536)return {};
    std::wstring result(bytes/2,L'\0');if(RegGetValueW(HKEY_CURRENT_USER,path.c_str(),L"",flags,nullptr,result.data(),&bytes)!=ERROR_SUCCESS)return {};
    while(!result.empty()&&!result.back())result.pop_back();return result;
}
inline bool isDefault(const std::wstring& classes=L"Software\\Classes"){
    return appcatalog::read(classes+L"\\Directory\\shell",L"")==L"TDesk.FileManager"&&appcatalog::read(classes+L"\\Folder\\shell",L"")==L"TDesk.FileManager";
}
inline std::wstring command(){
    wchar_t self[32768]{};GetModuleFileNameW(nullptr,self,32768);auto result=quote(self);
    if(tlauncher::trial())result+=L" --trial-dir "+quote(tlauncher::profile());
    return result+L" --file-manager \"%1\"";
}
inline bool setDefault(bool value,const std::wstring& classes=L"Software\\Classes"){
    const auto backup=settings()+L"\\DefaultBackup";const auto verb=L"TDesk.FileManager";
    const auto expected=command();const auto previousCommand=appcatalog::read(backup,L"Command");
    if(value&&isDefault(classes))return previousCommand==expected;
    if(value){
        // Backup once, before changing either association. Reject foreign ownership.
        for(auto kind:{L"Directory",L"Folder"}){
            const auto base=classes+L"\\"+kind+L"\\shell";
            const auto existing=appcatalog::read(base+L"\\"+verb+L"\\command",L"");
            if(!existing.empty()&&existing!=expected)return false;
            HKEY key=nullptr;DWORD type=0,bytes=0;bool had=false;
            if(RegOpenKeyExW(HKEY_CURRENT_USER,base.c_str(),0,KEY_READ,&key)==ERROR_SUCCESS){had=RegQueryValueExW(key,L"",nullptr,&type,nullptr,&bytes)==ERROR_SUCCESS;RegCloseKey(key);}
            if(had&&type!=REG_SZ&&type!=REG_EXPAND_SZ)return false;
            appcatalog::write(backup,kind,rawDefault(base));
            appcatalog::write(backup,(std::wstring(kind)+L"Had").c_str(),had?L"1":L"0");
            appcatalog::write(backup,(std::wstring(kind)+L"Type").c_str(),std::to_wstring(type));
        }
        appcatalog::write(backup,L"Command",expected);
        appcatalog::write(backup,L"Classes",classes);
        for(auto kind:{L"Directory",L"Folder"}){
            const auto base=classes+L"\\"+kind+L"\\shell";
            if(!setText(base+L"\\"+verb,L"",L"TDesk — RustyFiles")||!setText(base+L"\\"+verb+L"\\command",L"",expected)||!setText(base,L"",verb)){setDefault(false,classes);return false;}
        }
        enable(true);
    }else{
        if(previousCommand.empty())return true;
        for(auto kind:{L"Directory",L"Folder"}){
            const auto base=classes+L"\\"+kind+L"\\shell";
            if(appcatalog::read(base+L"\\"+verb+L"\\command",L"")!=previousCommand)continue;
            if(appcatalog::read(base,L"")==verb){
                HKEY key=nullptr;if(RegOpenKeyExW(HKEY_CURRENT_USER,base.c_str(),0,KEY_SET_VALUE,&key)!=ERROR_SUCCESS)return false;
                if(appcatalog::read(backup,(std::wstring(kind)+L"Had").c_str())==L"1"){
                    const auto old=appcatalog::read(backup,kind);const auto type=DWORD(_wtoi(appcatalog::read(backup,(std::wstring(kind)+L"Type").c_str()).c_str()));
                    RegSetValueExW(key,L"",0,type,(const BYTE*)old.c_str(),DWORD((old.size()+1)*sizeof(wchar_t)));
                }else RegDeleteValueW(key,L"");RegCloseKey(key);
            }
            RegDeleteTreeW(HKEY_CURRENT_USER,(base+L"\\"+verb).c_str());
        }
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);return true;
}
inline void restoreTrialDefault(){if(tlauncher::trial())setDefault(false);}
}
