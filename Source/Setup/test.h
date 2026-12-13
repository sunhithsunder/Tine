// Run by build.cmd as a normal user. Only creates a fresh sandbox in build.
#define CHECK(x) do{if(!(x)){printf("Failed at %d, Windows error %lu\n",__LINE__,GetLastError()); return 1;}}while(false)
int main() {
    auto module=GetModuleHandleW(nullptr);
    CHECK(payload(module));
    auto setup=LoadLibraryExW(L".\\Tine-Setup-1.1-x64.exe",nullptr,LOAD_LIBRARY_AS_DATAFILE);
    CHECK(setup);
    auto res=FindResourceW(setup,MAKEINTRESOURCEW(100),RT_RCDATA);
    CHECK(res&&SizeofResource(setup,res)==byteCount);
    CHECK(!memcmp(dataBytes,LockResource(LoadResource(setup,res)),byteCount));
    FreeLibrary(setup);
    File reference(CreateFileW(L"..\\..\\VST3\\Tine.vst3\\Contents\\x86_64-win\\Tine.vst3",GENERIC_READ,FILE_SHARE_READ,
                              nullptr,OPEN_EXISTING,0,nullptr));
    CHECK(reference.valid()&&reference.matches());
    printf("Embedded VST3 matches the distributed build (%lu bytes).\n",byteCount);
    Text base=L".\\Setup test "+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    CHECK(CreateDirectoryW(base.c_str(),nullptr));
    Bundle bundle(base);
    CHECK(bundle.inspect()==Status::absent);
    for(int n=0;n<3;++n){
        Window ui(bundle);
        CHECK(ui.state==(n==0?Status::absent:n==1?Status::present:Status::conflict));
        HWND w=CreateDialogParamW(module,MAKEINTRESOURCEW(200),nullptr,Window::dialog,(LPARAM)&ui);
        CHECK(w);
        wchar_t label[32]{};
        GetDlgItemTextW(w,IDOK,label,32);
        CHECK(!wcscmp(label,n==0?L"Install":n==1?L"Remove":L"Close"));
        DestroyWindow(w);
        if(n==0){
            CHECK(bundle.install()==ERROR_SUCCESS);
            CHECK(bundle.inspect()==Status::present);
            CHECK(bundle.install()!=ERROR_SUCCESS);
            CHECK(bundle.inspect()==Status::present);
            puts("Clean install and duplicate protection passed.");
        } else if(n==1) {
            {
                File locked(CreateFileW(bundle.file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr));
                CHECK(locked.valid()&&bundle.remove()!=ERROR_SUCCESS);
            }
            CHECK(bundle.inspect()==Status::present);
            CHECK(bundle.remove()==ERROR_SUCCESS);
            CHECK(bundle.inspect()==Status::absent);
            CHECK(bundle.install()==ERROR_SUCCESS);
            File changed(CreateFileW(bundle.file.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr));
            DWORD nwrite=0;
            CHECK(changed.valid()&&WriteFile(changed.h,"NO",2,&nwrite,nullptr)&&nwrite==2);
            puts("Locked file protection, removal and reinstall passed.");
        } else {
            CHECK(bundle.install()!=ERROR_SUCCESS);
            CHECK(bundle.remove()==ERROR_REVISION_MISMATCH);
            CHECK(bundle.install(true)==ERROR_REVISION_MISMATCH);
            CHECK(bundle.inspect()==Status::conflict);
            CHECK(DeleteFileW(bundle.file.c_str()));
            CHECK(bundle.install()==ERROR_SUCCESS);
            Text extra=bundle.platform+L"\\keep.txt";
            {
                File other(CreateFileW(extra.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,0,nullptr));
                CHECK(other.valid());
            }
            CHECK(bundle.remove()==ERROR_SUCCESS);
            CHECK(DeleteFileW(extra.c_str()));
            CHECK(RemoveDirectoryW(bundle.platform.c_str()));
            CHECK(RemoveDirectoryW(bundle.contents.c_str()));
            CHECK(RemoveDirectoryW(bundle.root.c_str()));
            puts("Different build and unrelated file preservation passed.");
        }
    }
    // Supply the original module as build\Tine-v1.vst3 to exercise migration.
    if(GetFileAttributesW(L"Tine-v1.vst3")!=INVALID_FILE_ATTRIBUTES){
        CHECK(bundle.install()==0);
        CHECK(CopyFileW(L"Tine-v1.vst3",bundle.file.c_str(),FALSE));
        CHECK(bundle.inspect()==Status::upgrade);
        CHECK(bundle.install(true)==0);
        CHECK(bundle.inspect()==Status::present);
        CHECK(bundle.install(true)==ERROR_REVISION_MISMATCH);
        CHECK(bundle.remove()==0);
        puts("Exact 1.0 -> 1.1 upgrade, verification and removal passed.");
    }
    CHECK(RemoveDirectoryW(bundle.vst.c_str()));
    CHECK(RemoveDirectoryW(base.c_str()));
    puts("Installer dialogs passed for clean, matching and conflicting installs.");
    return 0;
}
