// SPDX-License-Identifier: GPL-3.0-only
// © 2026 MorpheusUK. All Rights Reserved.
#include "../src/main.cpp"
#include <iostream>
#include <stdexcept>
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int wmain() {
 try {
  executable=normalize(L"dist\\RandomScreenSaverNG.scr");
  settings=fs::absolute(L"build\\test-state\\settings.ini");
  require(machine(executable.wstring())==IMAGE_FILE_MACHINE_AMD64,"release must be x64");
  require(!eligible(executable.wstring()),"launcher must exclude itself");
  require(!eligible(L"README.md"),"non-savers must be rejected");
  require(!eligible(L"build\\missing.scr"),"missing savers must be rejected");
  wchar_t windows[MAX_PATH]{};GetWindowsDirectoryW(windows,MAX_PATH);
  auto saver32=normalize((fs::path(windows)/L"SysWOW64"/L"scrnsave.scr").wstring());
  auto saver64=normalize((fs::path(windows)/L"System32"/L"scrnsave.scr").wstring());
  require(!displayName(saver32).empty()&&!displayName(saver64).empty(),"cross-architecture resource lookup failed");
  for(auto filename:{L"reloaded.scr",L"FieldLines.scr",L"PhotoScreensaver.scr"}) {
   auto path=(fs::path(windows)/L"SysWOW64"/filename).wstring();
   if(eligible(path))std::wcout<<L"Display name: "<<filename<<L" -> "<<displayName(path)<<L"\n";
  }
  config.selected={saver32,saver64};
  config.folders={fs::absolute(L"build\\Unicode \u03a9 folder").wstring()};config.theme=2;config.minutes=1440;config.timed=true;config.random=false;
  auto expected=config;require(save(),"atomic settings write failed");config={};load();
  require(config.selected==expected.selected&&config.folders==expected.folders&&config.theme==2&&config.minutes==1440&&config.timed&&!config.random,"Unicode settings round-trip failed");
  HWND parent=CreateWindowExW(0,L"STATIC",L"Test preview parent",WS_POPUP,0,0,320,200,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  require(parent!=nullptr,"test preview parent creation failed");
  for(const auto& path:{saver32,saver64}) {
   require(eligible(path),"Windows saver PE detection failed");
   require(machine(path)==(path==saver32?IMAGE_FILE_MACHINE_I386:IMAGE_FILE_MACHINE_AMD64),"architecture detection failed");
   Child child;require(child.start(path,L"/p "+std::to_wstring(reinterpret_cast<UINT_PTR>(parent))),"Windows child launch failed");
   HANDLE duplicate{};
   require(DuplicateHandle(GetCurrentProcess(),child.process,GetCurrentProcess(),&duplicate,SYNCHRONIZE,FALSE,0)!=FALSE,"handle duplication failed");
   child.stop();require(WaitForSingleObject(duplicate,3000)==WAIT_OBJECT_0,"child survived job cleanup");CloseHandle(duplicate);
   std::wcout<<L"PASS: "<<(path==saver32?L"x86":L"x64")<<L" Windows child launch and job cleanup\n";
  }
  Child invalid;require(!invalid.start(L"build\\missing.scr",L"/s"),"missing child must fail");require(!invalid.process&&!invalid.job,"failed launch leaked handles");
  auto duplicateDir=fs::absolute(L"build\\duplicate-tests");fs::create_directories(duplicateDir);
  auto original=(duplicateDir/L"original.scr").wstring(),copy=(duplicateDir/L"renamed-copy.scr").wstring(),different=(duplicateDir/L"different.scr").wstring();
  fs::copy_file(saver32,original,fs::copy_options::overwrite_existing);fs::copy_file(saver32,copy,fs::copy_options::overwrite_existing);fs::copy_file(saver32,different,fs::copy_options::overwrite_existing);
  HANDLE changed=CreateFileW(different.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);require(changed!=INVALID_HANDLE_VALUE,"test copy could not be opened");
  LARGE_INTEGER tail{};tail.QuadPart=-1;BYTE value{};DWORD bytes=0;SetFilePointerEx(changed,tail,nullptr,FILE_END);require(ReadFile(changed,&value,1,&bytes,nullptr)&&bytes==1,"test copy read failed");value^=1;SetFilePointerEx(changed,tail,nullptr,FILE_END);require(WriteFile(changed,&value,1,&bytes,nullptr)&&bytes==1,"test copy change failed");CloseHandle(changed);
  require(sameContents(original,copy),"identical renamed copies must match");require(!sameContents(original,different),"same-size different contents must stay distinct");require(!sameContents(original,L"build\\missing.scr"),"unreadable files must not be merged");
  config.selected={copy,saver32,original,saver64,different};config.folders={duplicateDir.wstring()};require(save(),"duplicate settings write failed");load();
  require(config.selected==std::vector<wstring>({copy,saver64,different}),"saved duplicates were not collapsed in playback order");
  discover();
  require(std::count_if(available.begin(),available.end(),[&](const auto& s){return sameContents(s.path,original);})==1,"discovery exposed identical files twice");
  require(std::any_of(available.begin(),available.end(),[&](const auto& s){return same(s.path,copy);}),"selected installation path was not preserved");
  require(std::any_of(available.begin(),available.end(),[&](const auto& s){return same(s.path,different);}),"different build was hidden");
  config.selected.clear();config.folders.clear();fs::remove(original);fs::remove(copy);fs::remove(different);
  std::cout<<"PASS: content deduplication, renamed copies, different builds, saved-list migration and selected-path preservation\n";
  discover();require(!available.empty(),"Windows saver discovery failed");for(const auto& saver:available)require(!same(saver.path,executable.wstring()),"discovery included self");
  CreateWindowExW(0,L"LISTBOX",nullptr,WS_CHILD,0,0,100,100,parent,reinterpret_cast<HMENU>(IDC_AVAILABLE),GetModuleHandleW(nullptr),nullptr);
  CreateWindowExW(0,L"LISTBOX",nullptr,WS_CHILD,0,0,100,100,parent,reinterpret_cast<HMENU>(IDC_SELECTED),GetModuleHandleW(nullptr),nullptr);
  config.selected={saver32};
  ConfigProc(parent,WM_COMMAND,MAKEWPARAM(IDC_ADDALL,BN_CLICKED),0);
  auto count=config.selected.size();require(count==available.size(),"Add all did not include all discovered savers");
  require(same(config.selected.front(),saver32),"Add all changed existing playback order");
  require(SendDlgItemMessageW(parent,IDC_AVAILABLE,LB_GETCOUNT,0,0)==0,"Add all left available rows");
  ConfigProc(parent,WM_COMMAND,MAKEWPARAM(IDC_ADDALL,BN_CLICKED),0);require(config.selected.size()==count,"Add all introduced duplicates");
  ConfigProc(parent,WM_COMMAND,MAKEWPARAM(IDC_REMOVEALL,BN_CLICKED),0);require(config.selected.empty(),"Remove all did not clear playback");
  require(SendDlgItemMessageW(parent,IDC_SELECTED,LB_GETCOUNT,0,0)==0,"Remove all left selected rows");
  require(SendDlgItemMessageW(parent,IDC_AVAILABLE,LB_GETCOUNT,0,0)==static_cast<LRESULT>(available.size()),"Remove all did not restore available rows");
  DestroyWindow(parent);
  std::cout<<"PASS: Add all, repeated Add all, order preservation and Remove all\n";
  std::cout<<"PASS: x64 release, PE filtering, Unicode settings, failure cleanup and discovery\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
