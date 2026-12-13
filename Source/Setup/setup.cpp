#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <bcrypt.h>
#include <memory>
#pragma comment(lib,"bcrypt.lib")

#include "drums.h"
using Text = std::wstring;
const BYTE* dataBytes = nullptr;
DWORD byteCount = 0;

bool payload(HMODULE module) {
    HRSRC item = FindResourceW(module, MAKEINTRESOURCEW(100), RT_RCDATA);
    if (!item) return false;
    byteCount = SizeofResource(module, item);
    dataBytes = static_cast<const BYTE*>(LockResource(LoadResource(module, item)));
    return dataBytes && byteCount > 128 && dataBytes[0]=='M' && dataBytes[1]=='Z';
}

struct File {
    HANDLE h;
    explicit File(HANDLE f) : h(f) {}
    File(const File&) = delete;
    ~File(){ if(valid()) CloseHandle(h); }
    bool valid() const { return h != INVALID_HANDLE_VALUE; }
    bool matches() const {
        BY_HANDLE_FILE_INFORMATION meta{};
        if (!GetFileInformationByHandle(h,&meta) ||
            (meta.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
            meta.nFileSizeHigh || meta.nFileSizeLow != byteCount ||
            !SetFilePointerEx(h,{},nullptr,FILE_BEGIN)) return false;
        BYTE chunk[16384];
        for (DWORD start=0;start<byteCount;) {
            DWORD n=std::min<DWORD>(sizeof(chunk),byteCount-start),got=0;
            if (!ReadFile(h,chunk,n,&got,nullptr) || got!=n || memcmp(chunk,dataBytes+start,n)) return false;
            start+=got;
        }
        return true;
    }
    bool previousBuild() const {
        // Accept only the two previously distributed modules.
        static const BYTE known[32]={0x27,0x2f,0x9f,0xb7,0x33,0x64,0x53,0x57,0xbd,0xf7,0xe5,0x35,0xf7,0x47,0xee,0xae,0xf2,0x0e,0x1f,0x1a,0xd1,0x6c,0x51,0x52,0x33,0x5a,0x2a,0xff,0x00,0xc7,0xac,0x94};
        static const BYTE known11[32]={0x22,0x26,0xdd,0x9c,0xa9,0xc2,0xef,0x9a,0x37,0x6c,0x39,0x84,0xdf,0x86,0x38,0x12,0xb6,0xd1,0x36,0xc3,0x89,0xd6,0xd8,0xd,0xcc,0x88,0xb8,0x91,0x26,0x19,0x35,0xd4};
        BY_HANDLE_FILE_INFORMATION m{};
        if (!GetFileInformationByHandle(h,&m) || m.nFileSizeHigh || (m.nFileSizeLow!=268800 && m.nFileSizeLow!=309248) ||
            (m.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
            !SetFilePointerEx(h,{},nullptr,FILE_BEGIN)) return false;
        std::unique_ptr<BYTE[]> b(new(std::nothrow) BYTE[m.nFileSizeLow]);
        DWORD n=0;BYTE digest[32]{};
        if (!b || !ReadFile(h,b.get(),m.nFileSizeLow,&n,nullptr)||n!=m.nFileSizeLow)return false;
        BCRYPT_ALG_HANDLE alg=nullptr;
        if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
        auto result=BCryptHash(alg,nullptr,0,b.get(),n,digest,sizeof(digest));
        BCryptCloseAlgorithmProvider(alg,0);
        return result>=0&&(!memcmp(digest,known,sizeof(known))||!memcmp(digest,known11,sizeof(known11)));
    }
    bool dispose() const {
        FILE_DISPOSITION_INFO info{TRUE};
        return SetFileInformationByHandle(h,FileDispositionInfo,&info,sizeof(info))!=FALSE;
    }
};

enum class Status { absent, present, conflict, upgrade };
struct Bundle {
    Text vst,root,contents,platform,file;
    explicit Bundle(const Text& base):vst(base+L"\\VST3"),root(vst+L"\\Tine.vst3"),
        contents(root+L"\\Contents"),platform(contents+L"\\x86_64-win"),file(platform+L"\\Tine.vst3") {}
    static DWORD folder(const Text& path,bool create) {
        DWORD att=GetFileAttributesW(path.c_str());
        if (att==INVALID_FILE_ATTRIBUTES) {
            DWORD error=GetLastError();
            if (!create || (error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)) return error;
            if (!CreateDirectoryW(path.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return GetLastError();
            att=GetFileAttributesW(path.c_str());
        }
        if (att==INVALID_FILE_ATTRIBUTES) return GetLastError();
        if (!(att & FILE_ATTRIBUTE_DIRECTORY) || (att & FILE_ATTRIBUTE_REPARSE_POINT)) return ERROR_DIRECTORY;
        return ERROR_SUCCESS;
    }
    Status inspect() const {
        for (const Text* path : {&vst,&root,&contents,&platform}) {
            DWORD err=folder(*path,false);
            if(err==ERROR_FILE_NOT_FOUND||err==ERROR_PATH_NOT_FOUND) return Status::absent;
            if(err) return Status::conflict;
        }
        File f(CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        if(!f.valid()) return GetLastError()==ERROR_FILE_NOT_FOUND ? Status::absent : Status::conflict;
        return f.matches()?Status::present:f.previousBuild()?Status::upgrade:Status::conflict;
    }
    DWORD install(bool upgrade=false) const {
        for (const Text* path : {&vst,&root,&contents,&platform}) {
            DWORD err=folder(*path,true);
            if(err) return err;
        }
        if(upgrade&&inspect()!=Status::upgrade)return ERROR_REVISION_MISMATCH;
        Text dest=upgrade?file+L".upgrade-"+std::to_wstring(GetCurrentProcessId()):file;
        {
        File f(CreateFileW(dest.c_str(),GENERIC_READ|GENERIC_WRITE|DELETE,0,nullptr,
                           CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(!f.valid()) return GetLastError();
        DWORD n=0;
        if (!WriteFile(f.h,dataBytes,byteCount,&n,nullptr)||n!=byteCount||
            !FlushFileBuffers(f.h)||!f.matches()) {
            f.dispose();
            return ERROR_WRITE_FAULT;
        }
        }
        if(upgrade){
            DWORD error=ERROR_REVISION_MISMATCH;
            if(inspect()==Status::upgrade){
                if(MoveFileExW(dest.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
                    return ERROR_SUCCESS;
                error=GetLastError();
            }
            DeleteFileW(dest.c_str());
            return error;
        }
        return ERROR_SUCCESS;
    }
    DWORD remove() const {
        for (const Text* path : {&vst,&root,&contents,&platform}) {
            DWORD err=folder(*path,false);
            if(err) return err;
        }
        {
            File f(CreateFileW(file.c_str(),GENERIC_READ|DELETE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
            if(!f.valid()) return GetLastError();
            if(!f.matches()) return ERROR_REVISION_MISMATCH;
            if(!f.dispose()) return GetLastError();
        }
        // RemoveDirectory only removes empty folders. Leave all other files alone.
        for (const Text* path : {&platform,&contents,&root}) {
            if(!RemoveDirectoryW(path->c_str())) break;
        }
        return ERROR_SUCCESS;
    }
};

#ifndef TINE_TEST
DWORD elevated(HWND parent,bool remove,bool upgrade) {
    wchar_t path[32768]{};
    DWORD length=GetModuleFileNameW(nullptr,path,32768);
    if(!length||length>=32768) return ERROR_BAD_PATHNAME;
    SHELLEXECUTEINFOW run{sizeof(run)};
    run.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_NOASYNC|SEE_MASK_FLAG_NO_UI;
    run.hwnd=parent;
    run.lpVerb=L"runas";
    run.lpFile=path;
    run.lpParameters=remove?L"--remove":upgrade?L"--upgrade":L"--install";
    run.nShow=SW_HIDE;
    if(!ShellExecuteExW(&run)) return GetLastError();
    DWORD result=ERROR_GEN_FAILURE;
    if(run.hProcess) {
        while(WaitForSingleObject(run.hProcess,33)==WAIT_TIMEOUT){
            RedrawWindow(GetDlgItem(parent,206),nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
        }
        GetExitCodeProcess(run.hProcess,&result);
        CloseHandle(run.hProcess);
    }
    return result;
}
#endif

constexpr COLORREF black=RGB(19,20,21),white=RGB(233,233,229),grey=RGB(174,177,179);
struct Window {
    DrumArt art;
    ULONGLONG origin=GetTickCount64();
    bool motion=true;
    Bundle& bundle;
    Status state;
    bool done=false,busy=false;
    HBRUSH bg=CreateSolidBrush(black);
    HFONT brand=nullptr,title=nullptr,captionFont=nullptr;
    explicit Window(Bundle& b):bundle(b),state(b.inspect()){}
    ~Window(){DeleteObject(brand);DeleteObject(title);DeleteObject(captionFont);DeleteObject(bg);}
    static HFONT font(HWND win,int size,int weight,const wchar_t* family) {
        HDC dc=GetDC(win);
        int height=-MulDiv(size,GetDeviceCaps(dc,LOGPIXELSY),72);
        ReleaseDC(win,dc);
        return CreateFontW(height,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,family);
    }
    void show(HWND w,const wchar_t* heading,const wchar_t* body,const wchar_t* button) {
        SetDlgItemTextW(w,203,heading);
        SetDlgItemTextW(w,204,body);
        SetDlgItemTextW(w,205,bundle.root.c_str());
        SetDlgItemTextW(w,IDOK,button);
        if(done) ShowWindow(GetDlgItem(w,IDCANCEL),SW_HIDE);
        InvalidateRect(w,nullptr,TRUE);
    }
    void init(HWND w) {
        BOOL enabled=TRUE;
        if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0))motion=enabled!=FALSE;
        if(motion)SetTimer(w,42,33,nullptr);
        brand=font(w,21,FW_BOLD,L"Bahnschrift");
        title=font(w,15,FW_SEMIBOLD,L"Bahnschrift");
        captionFont=font(w,9,FW_NORMAL,L"Segoe UI");
        for(int id:{201,202,203,204,205})
            SendDlgItemMessageW(w,id,WM_SETFONT,(WPARAM)(id==201?brand:id==203?title:captionFont),FALSE);
        if(state==Status::absent) {
            show(w,L"Install Tine",L"Close your audio software before installing.",L"Install");
        } else if(state==Status::upgrade) {
            show(w,L"Update Tine to 1.2",L"Close your audio software first. Per-hit edits from the old Kit page no longer apply.",L"Update");
        } else if(state==Status::present) {
            show(w,L"Tine is already installed",L"This version matches the installed plug-in. Close setup to keep it, or choose Remove to uninstall it.",L"Remove");
        } else {
            done=true;
            show(w,L"Check the installed copy",L"Setup found a different build or could not read the installation folder. No files were changed. Close your audio host and check this path.",L"Close");
        }
        SetFocus(GetDlgItem(w,state==Status::present?IDCANCEL:IDOK));
    }
#ifndef TINE_TEST
    void run(HWND w) {
        if(done){EndDialog(w,0);return;}
        const bool remove=state==Status::present;
        if(remove && MessageBoxW(w,L"Remove this version of Tine from the system VST3 folder?",L"Remove Tine",
                                 MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
        busy=true;
        DWORD err=elevated(w,remove,state==Status::upgrade);
        busy=false;
        if(err==ERROR_CANCELLED) return;
        if(err || (!remove&&bundle.inspect()!=Status::present)) {
            Text issue=err==ERROR_SHARING_VIOLATION||err==ERROR_ACCESS_DENIED?
                L"Close all plug-in hosts, then try again. Check that you have permission to change the system VST3 folder.":
                L"Setup could not verify the change. Check the installation folder for a different copy of Tine.";
            issue+=L"\n\nWindows error "+std::to_wstring(err?err:ERROR_INVALID_DATA);
            MessageBoxW(w,issue.c_str(),L"Tine Setup",MB_OK|MB_ICONERROR);
            return;
        }
        done=true;
        if(remove) show(w,L"Tine was removed",L"Reopen your audio host to refresh its plug-in list. Your projects and samples are unchanged.",L"Done");
        else show(w,L"Tine is installed",L"Rescan your VST3 plug-ins to start using Tine.",L"Done");
        SetFocus(GetDlgItem(w,IDOK));
    }
#endif
    static INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM a,LPARAM b) {
        Window* self=(Window*)GetWindowLongPtrW(w,DWLP_USER);
        if(msg==WM_INITDIALOG) {
            self=(Window*)b;
            SetWindowLongPtrW(w,DWLP_USER,(LONG_PTR)self);
            self->init(w);
            return FALSE;
        }
        if(!self) return FALSE;
        switch(msg) {
        case WM_TIMER:
            if(a==42&&!IsIconic(w))InvalidateRect(GetDlgItem(w,206),nullptr,FALSE);
            return TRUE;
        case WM_DESTROY:KillTimer(w,42);break;
        case WM_CLOSE: if(!self->busy) EndDialog(w,0);return TRUE;
        case WM_COMMAND:
            if(self->busy) return TRUE;
            if(LOWORD(a)==IDCANCEL){EndDialog(w,0);return TRUE;}
#ifndef TINE_TEST
            if(LOWORD(a)==IDOK){self->run(w);return TRUE;}
#endif
            break;
        case WM_CTLCOLORDLG:return (INT_PTR)self->bg;
        case WM_CTLCOLORSTATIC:{
            int id=GetDlgCtrlID((HWND)b);
            SetTextColor((HDC)a,id==202||id==205?grey:white);
            SetBkColor((HDC)a,black);
            return (INT_PTR)self->bg;
        }
        case WM_DRAWITEM:{
            auto it=(DRAWITEMSTRUCT*)b;
            if(it->CtlID==206){
                self->art.draw(it->hDC,it->rcItem,self->motion?(GetTickCount64()-self->origin)*.001:0.);
                return TRUE;
            }
            if(it->CtlType!=ODT_BUTTON)return FALSE;
            bool primary=it->CtlID==IDOK;
            COLORREF fill=primary?white:RGB(49,51,52);
            if(it->itemState&ODS_SELECTED)fill=primary?grey:RGB(75,76,78);
            HBRUSH brush=CreateSolidBrush(fill);
            FillRect(it->hDC,&it->rcItem,brush);DeleteObject(brush);
            SetTextColor(it->hDC,primary?black:white);SetBkMode(it->hDC,TRANSPARENT);
            wchar_t text[60]={};GetWindowTextW(it->hwndItem,text,60);
            auto old=SelectObject(it->hDC,(HFONT)SendMessageW(w,WM_GETFONT,0,0));
            DrawTextW(it->hDC,text,-1,&it->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            SelectObject(it->hDC,old);
            if((it->itemState&ODS_FOCUS)&&!(it->itemState&ODS_NOFOCUSRECT)){
                RECT r=it->rcItem;InflateRect(&r,-4,-4);DrawFocusRect(it->hDC,&r);
            }
            return TRUE;
        }
        }
        return FALSE;
    }
};

#ifdef TINE_TEST
#include "test.h"
#else
int WINAPI wWinMain(HINSTANCE module,HINSTANCE,LPWSTR cmd,int) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetProcessDPIAware();
    if(!payload(module)) return ERROR_INVALID_DATA;
    PWSTR folder=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFilesCommon,KF_FLAG_DEFAULT,nullptr,&folder))) {
        MessageBoxW(nullptr,L"Windows could not locate the Common Files folder.",L"Tine Setup",MB_ICONERROR);
        return ERROR_PATH_NOT_FOUND;
    }
    Bundle bundle(folder);
    CoTaskMemFree(folder);
    if(!wcscmp(cmd,L"--upgrade"))return bundle.install(true);
    if(!wcscmp(cmd,L"--install")) return bundle.install();
    if(!wcscmp(cmd,L"--remove")) return bundle.remove();
    if(*cmd) return ERROR_INVALID_PARAMETER;
    Window window(bundle);
    return int(DialogBoxParamW(module,MAKEINTRESOURCEW(200),nullptr,Window::dialog,(LPARAM)&window));
}
#endif

