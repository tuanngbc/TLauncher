#pragma once
#include "tlauncher_identity.h"
#include <uiautomationclient.h>
#include <vector>
#include <string>
#include <algorithm>

// Read-only Windows tray discovery. No registry promotion changes, process
// injection, forced termination, or application relaunch pretending to be a click.
namespace traybridge {
template<class T> struct Ptr {
    T* value=nullptr;
    ~Ptr(){if(value)value->Release();}
    T** out(){return &value;}
    T* operator->()const{return value;}
};
struct Item {std::wstring name;std::vector<int> runtime;};
inline std::wstring text(BSTR value){std::wstring out=value?value:L"";if(value)SysFreeString(value);return out;}
inline std::wstring label(std::wstring value){
    auto end=value.find_first_of(L"\r\n");if(end!=std::wstring::npos)value.resize(end);
    for(auto& c:value)c=(wchar_t)towlower(c);
    while(!value.empty()&&iswspace(value.back()))value.pop_back();return value;
}
inline std::vector<HWND> roots(){
    std::vector<HWND> result;
    for(auto cls:{L"Shell_TrayWnd",L"TopLevelWindowForOverflowXamlIsland",L"NotifyIconOverflowWindow"})
        if(HWND h=FindWindowW(cls,nullptr))result.push_back(h);
    return result;
}
inline bool automation(Ptr<IUIAutomation>& result){
    if(FAILED(CoCreateInstance(__uuidof(CUIAutomation8),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(result.out()))))return false;
    Ptr<IUIAutomation2> limits;
    if(SUCCEEDED(result->QueryInterface(IID_PPV_ARGS(limits.out())))){
        limits->put_ConnectionTimeout(1000);limits->put_TransactionTimeout(1000);
    }
    return true;
}
inline std::vector<Item> enumerate(){
    Ptr<IUIAutomation> ui;if(!automation(ui))return {};
    VARIANT type{};type.vt=VT_I4;type.lVal=UIA_ButtonControlTypeId;
    Ptr<IUIAutomationCondition> condition;
    if(FAILED(ui->CreatePropertyCondition(UIA_ControlTypePropertyId,type,condition.out())))return {};
    std::vector<Item> result;const auto deadline=GetTickCount64()+4000;
    for(HWND h:roots()){
        Ptr<IUIAutomationElement> root;Ptr<IUIAutomationElementArray> entries;
        if(FAILED(ui->ElementFromHandle(h,root.out()))||FAILED(root->FindAll(TreeScope_Subtree,condition.value,entries.out())))continue;
        int count=0;entries->get_Length(&count);
        for(int i=0;i<std::min(count,128)&&GetTickCount64()<deadline;++i){
            Ptr<IUIAutomationElement> entry;if(FAILED(entries->GetElement(i,entry.out())))continue;
            BSTR s=nullptr;entry->get_CurrentClassName(&s);auto cls=text(s);s=nullptr;
            entry->get_CurrentAutomationId(&s);auto id=text(s);s=nullptr;
            // Restrict the taskbar tree to actual notification buttons. Overflow
            // roots already contain only notifications (and their scroll controls).
            const bool overflow=h!=FindWindowW(L"Shell_TrayWnd",nullptr);
            if(!overflow&&cls.find(L"NotifyIcon")==std::wstring::npos&&id.find(L"NotifyItem")==std::wstring::npos)continue;
            entry->get_CurrentName(&s);Item item;item.name=text(s);
            if(item.name.empty())continue;
            SAFEARRAY* runtime=nullptr;
            if(SUCCEEDED(entry->GetRuntimeId(&runtime))&&runtime){
                LONG first=0,last=-1;SafeArrayGetLBound(runtime,1,&first);SafeArrayGetUBound(runtime,1,&last);
                if(last>=first&&last-first<64)for(LONG n=first;n<=last;++n){int value=0;SafeArrayGetElement(runtime,&n,&value);item.runtime.push_back(value);}
                SafeArrayDestroy(runtime);
            }
            if(!item.runtime.empty()&&std::none_of(result.begin(),result.end(),[&](const Item& old){return old.runtime==item.runtime;}))result.push_back(std::move(item));
        }
    }
    return result;
}
inline std::vector<int> match(const std::vector<Item>& items,const std::wstring& tooltip){
    const auto wanted=label(tooltip);if(wanted.empty())return {};
    const Item* selected=nullptr;
    for(const auto& item:items)if(label(item.name)==wanted){if(selected)return {};selected=&item;}
    if(!selected&&wanted.size()>=4)for(const auto& item:items){const auto candidate=label(item.name);if(candidate.starts_with(wanted)){if(selected)return {};selected=&item;}}
    return selected?selected->runtime:std::vector<int>{};
}
inline bool invoke(const std::vector<int>& runtime,bool context){
    if(runtime.empty()||runtime.size()>64)return false;
    Ptr<IUIAutomation> ui;if(!automation(ui))return false;
    VARIANT value{};value.vt=VT_ARRAY|VT_I4;value.parray=SafeArrayCreateVector(VT_I4,0,ULONG(runtime.size()));
    if(!value.parray)return false;
    for(LONG i=0;i<LONG(runtime.size());++i){int n=runtime[i];SafeArrayPutElement(value.parray,&i,&n);}
    Ptr<IUIAutomationCondition> condition;const auto hr=ui->CreatePropertyCondition(UIA_RuntimeIdPropertyId,value,condition.out());VariantClear(&value);
    if(FAILED(hr))return false;
    for(HWND h:roots()){
        Ptr<IUIAutomationElement> root,entry;
        if(FAILED(ui->ElementFromHandle(h,root.out()))||FAILED(root->FindFirst(TreeScope_Subtree,condition.value,entry.out()))||!entry.value)continue;
        if(context){
            Ptr<IUIAutomationElement3> menu;if(FAILED(entry->QueryInterface(IID_PPV_ARGS(menu.out()))))return false;
            if(SUCCEEDED(menu->ShowContextMenu()))return true;
            // Some XAML overflow providers require their own HWND visible.
            // Restore that HWND's previous visibility, never unhide the taskbar.
            if(h==FindWindowW(L"Shell_TrayWnd",nullptr)||IsWindowVisible(h))return false;
            ShowWindow(h,SW_SHOWNOACTIVATE);const auto result=menu->ShowContextMenu();ShowWindow(h,SW_HIDE);return SUCCEEDED(result);
        }
        Ptr<IUIAutomationInvokePattern> click;
        return SUCCEEDED(entry->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(click.out())))&&SUCCEEDED(click->Invoke());
    }
    return false;
}
}
