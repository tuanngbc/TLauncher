#pragma once
#include "app_organization.h"
#include <map>
#include <atomic>
#include <tlhelp32.h>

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
inline std::atomic<bool> defaultShortcut{false};
inline bool hasSetting(const std::string& text,const std::string& key){
    size_t line=0;
    while(line<text.size()){
        auto pos=text.find_first_not_of(" \t",line);
        if(pos!=std::string::npos&&text.compare(pos,key.size(),key)==0){
            pos=text.find_first_not_of(" \t",pos+key.size());if(pos!=std::string::npos&&text[pos]=='=')return true;
        }
        line=text.find('\n',line);if(line==std::string::npos)break;++line;
    }
    return false;
}
inline bool companionRunning(){
    HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snapshot==INVALID_HANDLE_VALUE)return true;
    PROCESSENTRY32W entry{sizeof(entry)};bool found=false;
    if(Process32FirstW(snapshot,&entry))do{if(!_wcsicmp(entry.szExeFile,L"rustyfiles.exe")){found=true;break;}}while(Process32NextW(snapshot,&entry));
    CloseHandle(snapshot);return found;
}
inline bool preparePreferences(const std::filesystem::path& config){
    std::error_code ec;std::filesystem::create_directories(config,ec);if(ec)return false;
    const auto path=config/L"settings.toml";
    if(std::filesystem::exists(path)&&companionRunning())return true; // never race the running app's settings writer
    std::string previous;
    if(std::filesystem::exists(path)){
        if(std::filesystem::file_size(path,ec)>4*1024*1024||ec)return false;
        std::ifstream input(path,std::ios::binary);previous.assign(std::istreambuf_iterator<char>(input),{});
        if(input.bad()||previous.size()>4*1024*1024)return false;
    }
    if(previous.size()>=3&&previous.substr(0,3)=="\xef\xbb\xbf")previous.erase(0,3);
    std::string prefix;
    // Fill missing integration defaults only. Explicit owner preferences, view,
    // pins and archive options survive; no reserialization of upstream TOML.
    for(const auto& [key,value]:std::vector<std::pair<std::string,std::string>>{
        {"dock_enabled","false"},{"run_in_background","false"},{"background_offered","true"},
        {"hyperdrive_enabled","false"},{"catch_explorer_windows","false"},
        {"directlook_enabled","false"},{"quick_search","false"},{"preview_folder_size_on_request","true"}}){
        if(!hasSetting(previous,key))prefix+=key+" = "+value+"\n";
    }
    if(prefix.empty())return true;
    const auto temp=config/L"settings.tdesk-pending.toml",backup=config/L"settings.before-tdesk-light.toml";
    if(std::filesystem::exists(path)&&!std::filesystem::exists(backup)&&!CopyFileW(path.c_str(),backup.c_str(),TRUE))return false;
    {std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<prefix<<previous;out.close();if(!out)return false;}
    return MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
inline bool open(const std::wstring& folder=L"",bool force=false){
    if(!force&&!enabled())return false;const auto exe=executable();if(exe.empty())return false;
    // Isolate companion preferences too. It never inherits another installation's
    // experimental desktop/Dock settings, nor starts with the TDesk shell.
    const auto config=std::filesystem::path(tlauncher::profile())/L"companions"/L"rustyfiles";
    if(!preparePreferences(config))return false;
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
inline bool copyValue(const std::wstring& from,const std::wstring& to,const wchar_t* name){
    HKEY source=nullptr,dest=nullptr;DWORD type=0,size=0;LONG result=ERROR_FILE_NOT_FOUND;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,from.c_str(),0,KEY_QUERY_VALUE,&source)==ERROR_SUCCESS)result=RegQueryValueExW(source,name,nullptr,&type,nullptr,&size);
    std::vector<BYTE> data(size);
    if(result==ERROR_SUCCESS)result=RegQueryValueExW(source,name,nullptr,&type,data.data(),&size);
    if(source)RegCloseKey(source);
    if(result!=ERROR_SUCCESS&&result!=ERROR_FILE_NOT_FOUND)return false;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,to.c_str(),0,nullptr,0,KEY_SET_VALUE,nullptr,&dest,nullptr)!=ERROR_SUCCESS)return false;
    if(result==ERROR_FILE_NOT_FOUND){result=RegDeleteValueW(dest,name);if(result==ERROR_FILE_NOT_FOUND)result=ERROR_SUCCESS;}
    else result=RegSetValueExW(dest,name,0,type,data.data(),size);
    RegCloseKey(dest);return result==ERROR_SUCCESS;
}
inline bool setDirectOpen(bool value,const std::wstring& classes,const std::wstring& expected){
    const auto backup=settings()+L"\\DefaultBackup\\DirectOpen";
    if(value){
        for(auto kind:{L"Directory",L"Folder"}){
            const auto source=classes+L"\\"+kind+L"\\shell\\open\\command",saved=backup+L"\\"+kind;
            if(appcatalog::read(saved,L"Saved")!=L"1"){
                if(!copyValue(source,saved,L"")||!copyValue(source,saved,L"DelegateExecute"))return false;
                appcatalog::write(saved,L"Saved",L"1");
            }
            // Shell's built-in open verb otherwise delegates to Explorer's COM
            // handler before another manager gets the folder. Invoke us directly.
            if(!setText(source,L"",expected)||!setText(source,L"DelegateExecute",L""))return false;
        }
    }else{
        for(auto kind:{L"Directory",L"Folder"}){
            const auto target=classes+L"\\"+kind+L"\\shell\\open\\command",saved=backup+L"\\"+kind;
            if(appcatalog::read(saved,L"Saved")!=L"1")continue;
            if(rawDefault(target)!=expected){RegDeleteTreeW(HKEY_CURRENT_USER,saved.c_str());continue;}
            if(!copyValue(saved,target,L"")||!copyValue(saved,target,L"DelegateExecute"))return false;
            RegDeleteTreeW(HKEY_CURRENT_USER,saved.c_str());
        }
    }
    return true;
}
inline bool setDefault(bool value,const std::wstring& classes=L"Software\\Classes"){
    const auto backup=settings()+L"\\DefaultBackup";const auto verb=L"TDesk.FileManager";
    const auto expected=command();const auto previousCommand=appcatalog::read(backup,L"Command");
    if(value&&isDefault(classes)){
        // A portable upgrade changes the EXE path. Retarget only associations
        // this same profile still owns; preserve their original rollback values.
        if(previousCommand!=expected){
            if(previousCommand.empty()||appcatalog::read(backup,L"Classes")!=classes)return false;
            for(auto kind:{L"Directory",L"Folder"})if(rawDefault(classes+L"\\"+kind+L"\\shell\\"+verb+L"\\command")!=previousCommand)return false;
            return setDefault(false,classes)&&setDefault(true,classes);
        }
        const bool ok=previousCommand==expected&&setDirectOpen(true,classes,expected);
        if(ok)defaultShortcut=true;return ok;
    }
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
        if(!setDirectOpen(true,classes,expected)){setDefault(false,classes);return false;}
        enable(true);
        defaultShortcut=true;
    }else{
        if(previousCommand.empty())return true;
        if(!setDirectOpen(false,classes,previousCommand))return false;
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
        defaultShortcut=false;
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);return true;
}
inline void restoreTrialDefault(){if(tlauncher::trial())setDefault(false);}
}
