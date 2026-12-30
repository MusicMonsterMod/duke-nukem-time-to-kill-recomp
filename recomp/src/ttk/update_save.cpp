#include "update_save.h"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>
#include <cstdio>

namespace ttk::update {
bool save_download(const std::filesystem::path& file,const std::string& address,std::string& why) {
    // This program's own name for the call; Windows keeps nothing else under it.
    static const GUID program={0x6a5d0c1e,0x3b7f,0x4c52,{0x9e,0x41,0x24,0xd2,0x4b,0x1d,0x07,0x58}};
    static const GUID service={0x4125dd96,0xe03a,0x4103,{0x8f,0x70,0xe0,0x59,0x7d,0x80,0x3b,0x9c}};      // CLSID_AttachmentServices
    static const GUID wanted={0x73db1241,0x1e85,0x4581,{0x8e,0x4f,0xa8,0x1e,0x1d,0x0f,0x8c,0x57}};       // IID_IAttachmentExecute
    // The download's own thread (update_install.cpp): nothing else has set it up.
    HRESULT r=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    if(FAILED(r)) {why="COM, "+std::to_string((unsigned long)r);return false;}
    IAttachmentExecute* a=nullptr;const char* where="the service";
    r=CoCreateInstance(service,nullptr,CLSCTX_INPROC_SERVER,wanted,reinterpret_cast<void**>(&a));
    if(SUCCEEDED(r)) {
        const std::wstring source(address.begin(),address.end());      // plain ASCII
        where="the program";r=a->SetClientGuid(program);
        if(SUCCEEDED(r)) {where="the path";r=a->SetLocalPath(file.c_str());}
        if(SUCCEEDED(r)) {where="the source";r=a->SetSource(source.c_str());}
        if(SUCCEEDED(r)) {where="saving";r=a->Save();}
        a->Release();
    }
    CoUninitialize();
    if(FAILED(r)) {char code[24];std::snprintf(code,sizeof code,", 0x%08lx",(unsigned long)r);why=std::string(where)+code;}
    return SUCCEEDED(r);
}
}
#else
namespace ttk::update {
bool save_download(const std::filesystem::path&,const std::string&,std::string&) {return true;}
}
#endif
