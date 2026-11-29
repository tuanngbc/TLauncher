#pragma once
#include "tlauncher_identity.h"
#include <taskschd.h>
#include <sddl.h>
#include <oleauto.h>
#include <memory>
#include <vector>
#include <utility>

namespace tdeskstartup {
template<class T> struct Release {void operator()(T* p)const{if(p)p->Release();}};
template<class T> using Com=std::unique_ptr<T,Release<T>>;
struct Text { BSTR value;explicit Text(const std::wstring&s):value(SysAllocString(s.c_str())){}~Text(){SysFreeString(value);} };
inline std::wstring sid() {
    HANDLE token=nullptr;
    if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return {};
    DWORD bytes=0;
    GetTokenInformation(token,TokenUser,nullptr,0,&bytes);
    std::vector<BYTE> buffer(bytes);
    const bool ok=bytes&&GetTokenInformation(token,TokenUser,buffer.data(),bytes,&bytes);
    CloseHandle(token);
    if(!ok)return {};
    LPWSTR value=nullptr;
    if(!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer.data())->User.Sid,&value))return {};
    std::wstring result(value);LocalFree(value);return result;
}
inline std::wstring xmlEscape(std::wstring s){
    for(const auto& p: {std::pair{L"&",L"&amp;"},std::pair{L"<",L"&lt;"},std::pair{L">",L"&gt;"}}){
        size_t pos=0;while((pos=s.find(p.first,pos))!=std::wstring::npos){s.replace(pos,wcslen(p.first),p.second);pos+=wcslen(p.second);}
    }
    return s;
}
inline std::wstring executable() {
    wchar_t file[32768]{};const DWORD n=GetModuleFileNameW(nullptr,file,32768);
    return n&&n<32768?std::wstring(file,n):std::wstring();
}
inline Com<ITaskFolder> root(){
    ITaskService* raw=nullptr;
    if(FAILED(CoCreateInstance(CLSID_TaskScheduler,nullptr,CLSCTX_INPROC_SERVER,IID_ITaskService,reinterpret_cast<void**>(&raw))))return {};
    Com<ITaskService> service(raw);
    VARIANT empty{};VariantInit(&empty);
    if(FAILED(service->Connect(empty,empty,empty,empty)))return {};
    ITaskFolder* folder=nullptr;Text path(L"\\");
    if(FAILED(service->GetFolder(path.value,&folder)))return {};
    return Com<ITaskFolder>(folder);
}
inline bool enabled(){
    if(tlauncher::trial())return false;
    const auto user=sid();auto folder=root();if(user.empty()||!folder)return false;
    Text name(L"TDesk-Logon-"+user);IRegisteredTask* raw=nullptr;
    if(FAILED(folder->GetTask(name.value,&raw)))return false;
    Com<IRegisteredTask> task(raw);VARIANT_BOOL on=VARIANT_FALSE;
    return SUCCEEDED(task->get_Enabled(&on))&&on==VARIANT_TRUE;
}
inline bool configure(bool enable){
    if(tlauncher::trial())return false;
    const auto user=sid();auto folder=root();if(user.empty()||!folder)return false;
    Text name(L"TDesk-Logon-"+user);
    if(!enable){const auto hr=folder->DeleteTask(name.value,0);return SUCCEEDED(hr)||hr==HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);}
    // Do not create competing sign-in entries; the old version must be
    // disabled deliberately during the approved upgrade.
    Text oldName(L"TLauncher-Logon-"+user);
    IRegisteredTask* oldRaw=nullptr;
    if(SUCCEEDED(folder->GetTask(oldName.value,&oldRaw))){
        Com<IRegisteredTask> old(oldRaw);VARIANT_BOOL on=VARIANT_FALSE;
        if(FAILED(old->get_Enabled(&on))||on==VARIANT_TRUE)return false;
    }
    for(const auto entry:{L"tuanpc-desk",L"DesklandRs",L"TLauncher"}){
        constexpr auto run=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
        DWORD bytes=0;
        if(RegGetValueW(HKEY_CURRENT_USER,run,entry,RRF_RT_REG_SZ,nullptr,nullptr,&bytes)==ERROR_SUCCESS){
            constexpr auto approved=L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
            BYTE state[12]{};DWORD size=sizeof(state);
            if(RegGetValueW(HKEY_CURRENT_USER,approved,entry,RRF_RT_REG_BINARY,nullptr,state,&size)!=ERROR_SUCCESS||!(state[0]&1))return false;
        }
    }
    const auto exe=executable();if(exe.empty())return false;
    const auto work=std::filesystem::path(exe).parent_path().wstring();
    Text xml(L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
        L"<RegistrationInfo><Description>Start TDesk at sign-in for this user.</Description></RegistrationInfo>"
        L"<Triggers><LogonTrigger><Enabled>true</Enabled><UserId>"+user+L"</UserId></LogonTrigger></Triggers>"
        L"<Principals><Principal id=\"User\"><UserId>"+user+L"</UserId><LogonType>InteractiveToken</LogonType><RunLevel>LeastPrivilege</RunLevel></Principal></Principals>"
        L"<Settings><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>"
        L"<StopIfGoingOnBatteries>false</StopIfGoingOnBatteries><ExecutionTimeLimit>PT0S</ExecutionTimeLimit><Priority>4</Priority></Settings>"
        L"<Actions Context=\"User\"><Exec><Command>"+xmlEscape(exe)+L"</Command><WorkingDirectory>"+xmlEscape(work)+L"</WorkingDirectory></Exec></Actions></Task>");
    Text sidText(user);VARIANT account{},empty{};VariantInit(&empty);VariantInit(&account);account.vt=VT_BSTR;account.bstrVal=sidText.value;
    IRegisteredTask* task=nullptr;
    const auto hr=folder->RegisterTask(name.value,xml.value,TASK_CREATE_OR_UPDATE,account,empty,TASK_LOGON_INTERACTIVE_TOKEN,empty,&task);
    if(task)task->Release();
    return SUCCEEDED(hr);
}
}