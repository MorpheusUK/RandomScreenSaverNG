// SPDX-License-Identifier: GPL-3.0-only
// © 2026 MorpheusUK. All Rights Reserved.
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <filesystem>
#include <algorithm>
#include <random>
#include <string>
#include <vector>
#include <cwctype>
#include <array>
#include "Darkmodelib.h"
#include "resource.h"

namespace fs = std::filesystem;
using std::wstring;
constexpr wchar_t AppName[] = L"Random Screen Saver NG";
constexpr wchar_t Website[] = L"https://github.com/MorpheusUK/RandomScreenSaverNG";
HINSTANCE instance;
fs::path executable, settings;
struct Config { std::vector<wstring> selected, folders; int theme=0, minutes=15; bool random=true, timed=false; } config;
struct Saver { wstring path, label; };
std::vector<Saver> available;
int activeList=IDC_AVAILABLE;
std::mt19937 rng(std::random_device{}());

wstring lower(wstring s) { for(auto& c:s) c=static_cast<wchar_t>(towlower(c)); return s; }
bool same(const wstring& a,const wstring& b) { return lower(a)==lower(b); }
wstring normalize(const wstring& p) { std::error_code ec; auto q=fs::weakly_canonical(p,ec); return ec?p:q.wstring(); }
bool contains(const std::vector<wstring>& v,const wstring& p) { return std::any_of(v.begin(),v.end(),[&](const auto& s){return same(s,p);}); }
// Compare bytes, rather than names or architecture: different builds stay distinct.
// If either file cannot be read, keep both entries rather than guessing.
bool sameContents(const wstring& a,const wstring& b) {
 struct File {
  HANDLE handle;
  explicit File(const wstring& path):handle(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr)){}
  ~File(){if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);}
 } first(a),second(b);
 if(first.handle==INVALID_HANDLE_VALUE||second.handle==INVALID_HANDLE_VALUE)return false;
 LARGE_INTEGER firstSize{},secondSize{};
 if(!GetFileSizeEx(first.handle,&firstSize)||!GetFileSizeEx(second.handle,&secondSize)||firstSize.QuadPart!=secondSize.QuadPart)return false;
 std::array<BYTE,32768> left{},right{};
 LONGLONG remaining=firstSize.QuadPart;
 while(remaining>0){DWORD count=static_cast<DWORD>(std::min<LONGLONG>(remaining,left.size())),readLeft=0,readRight=0;
  if(!ReadFile(first.handle,left.data(),count,&readLeft,nullptr)||!ReadFile(second.handle,right.data(),count,&readRight,nullptr)||readLeft!=count||readRight!=count||!std::equal(left.begin(),left.begin()+count,right.begin()))return false;
  remaining-=count;
 }
 return true;
}
void deduplicatePaths(std::vector<wstring>& paths) {
 std::vector<wstring> unique;
 for(const auto& path:paths)if(!std::any_of(unique.begin(),unique.end(),[&](const auto& prior){return same(prior,path)||sameContents(prior,path);}))unique.push_back(path);
 paths=std::move(unique);
}
wstring regString(HKEY root,const wchar_t* key,const wchar_t* name, REGSAM view=0) {
 HKEY h{}; if(RegOpenKeyExW(root,key,0,KEY_QUERY_VALUE|view,&h)!=ERROR_SUCCESS) return {};
 DWORD bytes=0,type=0; wstring s;
 if(RegQueryValueExW(h,name,nullptr,&type,nullptr,&bytes)==ERROR_SUCCESS && bytes<65536 && (type==REG_SZ||type==REG_EXPAND_SZ)) {
  s.resize(bytes/sizeof(wchar_t)+1); RegQueryValueExW(h,name,nullptr,nullptr,reinterpret_cast<BYTE*>(s.data()),&bytes); s.resize(wcsnlen(s.c_str(),s.size()));
  if(type==REG_EXPAND_SZ) { wchar_t b[32768]{}; if(ExpandEnvironmentStringsW(s.c_str(),b,32768)<=32768) s=b; }
 } RegCloseKey(h); return s;
}
int readInt(const wchar_t* key,int fallback) { return static_cast<int>(GetPrivateProfileIntW(L"Options",key,fallback,settings.c_str())); }
std::vector<wstring> readPaths(const wchar_t* section) {
 std::vector<wstring> out; wchar_t b[32768];
 for(int i=0;i<2048;++i) { auto key=std::to_wstring(i); GetPrivateProfileStringW(section,key.c_str(),L"",b,32768,settings.c_str()); if(!*b) break; auto p=normalize(b); if(!contains(out,p)) out.push_back(p); }
 return out;
}
void load() { config.theme=std::clamp(readInt(L"Theme",0),0,2); config.random=readInt(L"Random",1)!=0; config.timed=readInt(L"Timed",0)!=0; config.minutes=std::clamp(readInt(L"Minutes",15),1,1440); config.selected=readPaths(L"Selected"); deduplicatePaths(config.selected); config.folders=readPaths(L"Folders"); }
bool save() {
 std::error_code ec; fs::create_directories(settings.parent_path(),ec); if(ec) return false;
 auto temp=settings; temp+=L".tmp";
 HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE) return false;
 wstring data=L"\xFEFF[Options]\r\nTheme="+std::to_wstring(config.theme)+L"\r\nRandom="+std::to_wstring(config.random)+L"\r\nTimed="+std::to_wstring(config.timed)+L"\r\nMinutes="+std::to_wstring(config.minutes)+L"\r\n";
 for(auto section:{L"Selected",L"Folders"}) { data+=L"["+wstring(section)+L"]\r\n"; const auto& paths=wstring(section)==L"Selected"?config.selected:config.folders; for(size_t i=0;i<paths.size();++i) data+=std::to_wstring(i)+L"="+paths[i]+L"\r\n"; }
 DWORD written=0; DWORD bytes=static_cast<DWORD>(data.size()*sizeof(wchar_t)); bool ok=WriteFile(file,data.data(),bytes,&written,nullptr)&&written==bytes; if(ok) ok=FlushFileBuffers(file)!=FALSE; CloseHandle(file);
 return ok&&MoveFileExW(temp.c_str(),settings.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
WORD machine(const wstring& path) {
 HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr); if(h==INVALID_HANDLE_VALUE) return 0;
 IMAGE_DOS_HEADER dos{}; DWORD n=0; WORD result=0; LARGE_INTEGER size{}; GetFileSizeEx(h,&size);
 if(ReadFile(h,&dos,sizeof dos,&n,nullptr)&&n==sizeof dos&&dos.e_magic==IMAGE_DOS_SIGNATURE&&dos.e_lfanew>0&&dos.e_lfanew<size.QuadPart-24) {
  LARGE_INTEGER offset{}; offset.QuadPart=dos.e_lfanew; SetFilePointerEx(h,offset,nullptr,FILE_BEGIN); DWORD sig=0; IMAGE_FILE_HEADER head{};
  if(ReadFile(h,&sig,4,&n,nullptr)&&sig==IMAGE_NT_SIGNATURE&&ReadFile(h,&head,sizeof head,&n,nullptr)&&n==sizeof head&&(head.Characteristics&IMAGE_FILE_EXECUTABLE_IMAGE)&&!(head.Characteristics&IMAGE_FILE_DLL)) result=head.Machine;
 } CloseHandle(h); return result;
}
bool eligible(const wstring& path) {
 if(same(normalize(path),executable.wstring())||same(fs::path(path).filename().wstring(),L"RandomScreenSaverNG.scr")) return false;
 if(lower(fs::path(path).extension().wstring())!=L".scr") return false;
 WORD m=machine(path); return m==IMAGE_FILE_MACHINE_I386||m==IMAGE_FILE_MACHINE_AMD64;
}
wstring displayName(const wstring& path) {
 // Windows screen savers publish their display name as string resource 1.
 // Map resources only: never run a saver's code or load its dependent DLLs.
 HMODULE resources=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_AS_DATAFILE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
 if(resources){LPCWSTR name=nullptr;int length=LoadStringW(resources,1,reinterpret_cast<LPWSTR>(&name),0);wstring result;if(length>0&&name)result.assign(name,length);FreeLibrary(resources);if(!result.empty())return result;}
 return fs::path(path).stem().wstring();
}
wstring label(const wstring& path) {
 WORD m=machine(path); return displayName(path)+(m==IMAGE_FILE_MACHINE_I386?L"  [32-bit]":m==IMAGE_FILE_MACHINE_AMD64?L"  [64-bit]":L"  [unavailable]");
}
void discover() {
 deduplicatePaths(config.selected);
 available.clear(); std::vector<wstring> seen;
 auto add=[&](wstring p) { if(p.empty())return; if(p.size()>1&&p.front()==L'"'&&p.back()==L'"') p=p.substr(1,p.size()-2); p=normalize(p); if(contains(seen,p)||!eligible(p))return;seen.push_back(p);if(std::any_of(available.begin(),available.end(),[&](const auto& saver){return sameContents(saver.path,p);}))return; available.push_back({p,label(p)}); };
 // Retain the user's chosen installation path when another folder has a copy.
 for(const auto& path:config.selected)add(path);
 wchar_t win[MAX_PATH]{}; GetWindowsDirectoryW(win,MAX_PATH);
 std::vector<wstring> dirs={wstring(win)+L"\\System32",wstring(win)+L"\\SysWOW64",win,executable.parent_path().wstring()}; dirs.insert(dirs.end(),config.folders.begin(),config.folders.end());
 for(const auto& dir:dirs) { std::error_code ec; fs::directory_iterator it(dir,fs::directory_options::skip_permission_denied,ec),end; for(;!ec&&it!=end;it.increment(ec)) if(lower(it->path().extension().wstring())==L".scr") add(it->path().wstring()); }
 for(auto root:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}) for(REGSAM view:{KEY_WOW64_64KEY,KEY_WOW64_32KEY}) {
  add(regString(root,L"Control Panel\\Desktop",L"SCRNSAVE.EXE",view));
  add(regString(root,L"Software\\Policies\\Microsoft\\Windows\\Control Panel\\Desktop",L"SCRNSAVE.EXE",view));
  HKEY h{}; if(RegOpenKeyExW(root,L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths",0,KEY_READ|view,&h)==ERROR_SUCCESS) {
   wchar_t name[512]; for(DWORD i=0;;++i) {DWORD len=512; auto rc=RegEnumKeyExW(h,i,name,&len,nullptr,nullptr,nullptr,nullptr); if(rc==ERROR_NO_MORE_ITEMS) break; if(rc==ERROR_SUCCESS&&lower(fs::path(name).extension().wstring())==L".scr") add(regString(h,name,nullptr)); } RegCloseKey(h);
  }
 }
 std::sort(available.begin(),available.end(),[](const auto& a,const auto& b){return lower(a.label)<lower(b.label);});
}

// Each launched saver gets a job. Closing it also cleans up descendant processes.
struct Child {
 HANDLE process{},job{}; DWORD error{};
 Child()=default; Child(const Child&)=delete; Child& operator=(const Child&)=delete;
 ~Child(){stop();}
 void stop() { if(job){TerminateJobObject(job,0); CloseHandle(job);job=nullptr;} if(process){WaitForSingleObject(process,2000);CloseHandle(process);process=nullptr;} }
 bool running() const {return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT;}
 bool start(const wstring& path,const wstring& args) {
  stop(); error=0; if(!eligible(path)){error=ERROR_BAD_EXE_FORMAT;return false;}
  job=CreateJobObjectW(nullptr,nullptr); if(!job){error=GetLastError();return false;}
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{}; limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if(!SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof limits)){error=GetLastError();stop();return false;}
  wstring command=L"\""+path+L"\" "+args; STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{};
  if(!CreateProcessW(path.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_SUSPENDED,nullptr,fs::path(path).parent_path().c_str(),&si,&pi)){error=GetLastError();stop();return false;}
  process=pi.hProcess;
  if(!AssignProcessToJobObject(job,process)){error=GetLastError();TerminateProcess(process,1);CloseHandle(pi.hThread);stop();return false;}
  if(ResumeThread(pi.hThread)==static_cast<DWORD>(-1)){error=GetLastError();CloseHandle(pi.hThread);stop();return false;} CloseHandle(pi.hThread); return true;
 }
};
void showError(HWND h,DWORD code) { wchar_t* message=nullptr; FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,code,0,reinterpret_cast<wchar_t*>(&message),0,nullptr); wstring s=L"Unable to launch or save.\n\n"; s+=message?message:L"Unknown error"; dmlib::darkMessageBoxW(h,s.c_str(),AppName,MB_OK|MB_ICONERROR); LocalFree(message); }
void theme(HWND h) {
 if(config.theme==0) dmlib::setDarkModeConfigEx(dmlib::isDarkModeReg()?1:0); else dmlib::setDarkModeConfigEx(config.theme==2?1:0);
 dmlib::setDefaultColors(true);
 dmlib::setDarkWndSafe(h); dmlib::setWindowEraseBgSubclass(h); RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_FRAME);
}
wstring text(HWND h,int id) { HWND c=GetDlgItem(h,id); int n=GetWindowTextLengthW(c); wstring s(n+1,L'\0'); GetWindowTextW(c,s.data(),n+1);s.resize(n);return s; }
void setAppIcons(HWND h) {
 UINT dpi=GetDpiForWindow(h);
 for(auto type:{ICON_SMALL,ICON_BIG}){int size=GetSystemMetricsForDpi(type==ICON_SMALL?SM_CXSMICON:SM_CXICON,dpi);auto icon=LoadImageW(instance,MAKEINTRESOURCEW(IDI_APP),IMAGE_ICON,size,size,LR_SHARED);SendMessageW(h,WM_SETICON,type,reinterpret_cast<LPARAM>(icon));}
}
struct AboutDialog {
 HFONT heading{},version{},body{};
 ~AboutDialog(){if(heading)DeleteObject(heading);if(version)DeleteObject(version);if(body)DeleteObject(body);}
 void format(HWND h){
  UINT dpi=GetDpiForWindow(h);
  auto scale=[&](int value){return MulDiv(value,dpi,96);};
  RECT window{0,0,scale(520),scale(470)};AdjustWindowRectExForDpi(&window,static_cast<DWORD>(GetWindowLongPtrW(h,GWL_STYLE)),FALSE,static_cast<DWORD>(GetWindowLongPtrW(h,GWL_EXSTYLE)),dpi);
  SetWindowPos(h,nullptr,0,0,window.right-window.left,window.bottom-window.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
  auto normal=CreateFontW(-scale(14),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(normal),FALSE);for(HWND child=GetWindow(h,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT))SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(normal),TRUE);
  if(body)DeleteObject(body);body=normal;
  auto place=[&](int id,int x,int y,int width,int height){SetWindowPos(GetDlgItem(h,id),nullptr,scale(x),scale(y),scale(width),scale(height),SWP_NOZORDER|SWP_NOACTIVATE);};
  // Match the established mRSS About layout in logical pixels, at every DPI.
  place(IDC_ABOUTTITLE,18,20,484,34);place(IDC_ABOUTICON,228,68,64,64);place(IDC_ABOUTVERSION,18,146,484,24);
  place(IDC_ABOUTCOPYRIGHT,18,188,484,22);place(IDC_WEBSITELABEL,18,220,70,24);place(IDC_WEBSITE,94,220,408,24);
  place(IDC_ABOUTLICENSE,18,264,484,40);place(IDC_ABOUTWARRANTY,18,313,484,40);place(IDC_ABOUTCREDITS,18,364,484,40);place(IDOK,212,428,96,28);
  auto title=CreateFontW(-MulDiv(24,dpi,96),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  auto bold=CreateFontW(-MulDiv(14,dpi,96),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  SendDlgItemMessageW(h,IDC_ABOUTTITLE,WM_SETFONT,reinterpret_cast<WPARAM>(title),TRUE);SendDlgItemMessageW(h,IDC_ABOUTVERSION,WM_SETFONT,reinterpret_cast<WPARAM>(bold),TRUE);
  if(heading)DeleteObject(heading);if(version)DeleteObject(version);heading=title;version=bold;
  int size=MulDiv(64,dpi,96);auto icon=LoadImageW(instance,MAKEINTRESOURCEW(IDI_APP),IMAGE_ICON,size,size,LR_SHARED);
  RECT client{},image{};GetClientRect(h,&client);GetWindowRect(GetDlgItem(h,IDC_ABOUTICON),&image);MapWindowPoints(nullptr,h,reinterpret_cast<POINT*>(&image),2);
  SetWindowPos(GetDlgItem(h,IDC_ABOUTICON),nullptr,(client.right-size)/2,image.top,size,size,SWP_NOZORDER|SWP_NOACTIVATE);SendDlgItemMessageW(h,IDC_ABOUTICON,STM_SETIMAGE,IMAGE_ICON,reinterpret_cast<LPARAM>(icon));setAppIcons(h);
  SIZE ideal{};SendDlgItemMessageW(h,IDC_WEBSITE,LM_GETIDEALSIZE,client.right,reinterpret_cast<LPARAM>(&ideal));RECT link{};GetWindowRect(GetDlgItem(h,IDC_WEBSITE),&link);MapWindowPoints(nullptr,h,reinterpret_cast<POINT*>(&link),2);
  if(ideal.cx>0){
   auto label=GetDlgItem(h,IDC_WEBSITELABEL);auto dc=GetDC(label);auto font=reinterpret_cast<HFONT>(SendMessageW(label,WM_GETFONT,0,0));auto previous=SelectObject(dc,font);SIZE labelSize{};GetTextExtentPoint32W(dc,L"Website:",8,&labelSize);SelectObject(dc,previous);ReleaseDC(label,dc);
   int gap=MulDiv(6,dpi,96),height=std::max(static_cast<int>(ideal.cy),static_cast<int>(link.bottom-link.top));
   int width=std::min(static_cast<int>(ideal.cx)+MulDiv(4,dpi,96),static_cast<int>(client.right)-MulDiv(24,dpi,96)-static_cast<int>(labelSize.cx)-gap);int left=(client.right-labelSize.cx-gap-width)/2;
   SetWindowPos(label,nullptr,left,link.top,labelSize.cx,height,SWP_NOZORDER|SWP_NOACTIVATE);SetWindowPos(GetDlgItem(h,IDC_WEBSITE),nullptr,left+labelSize.cx+gap,link.top,width,height,SWP_NOZORDER|SWP_NOACTIVATE);
  }
 }
};
INT_PTR CALLBACK AboutProc(HWND h,UINT msg,WPARAM w,LPARAM l) {
 auto state=reinterpret_cast<AboutDialog*>(GetWindowLongPtrW(h,DWLP_USER));
 if(msg==WM_INITDIALOG){state=reinterpret_cast<AboutDialog*>(l);SetWindowLongPtrW(h,DWLP_USER,l);state->format(h);theme(h);return TRUE;}
 if(msg==WM_SETTINGCHANGE){theme(h);return TRUE;}
 if(msg==WM_DPICHANGED&&state){auto rect=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);state->format(h);return TRUE;}
 if(msg==WM_NOTIFY){auto notice=reinterpret_cast<NMHDR*>(l);if(notice&&notice->idFrom==IDC_WEBSITE&&(notice->code==NM_CLICK||notice->code==NM_RETURN)){if(reinterpret_cast<INT_PTR>(ShellExecuteW(h,L"open",Website,nullptr,nullptr,SW_SHOWNORMAL))<=32)dmlib::darkMessageBoxW(h,L"Could not open the GitHub page in your default browser.",AppName,MB_OK|MB_ICONERROR);return TRUE;}}
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&(LOWORD(w)==IDOK||LOWORD(w)==IDCANCEL))){EndDialog(h,0);return TRUE;}return FALSE;
}
std::vector<wstring> lines(const wstring& s) { std::vector<wstring> v; size_t start=0; while(start<s.size()){ auto end=s.find_first_of(L"\r\n",start);auto p=s.substr(start,end==wstring::npos?s.size()-start:end-start); auto first=p.find_first_not_of(L" \t");if(first!=wstring::npos){p=p.substr(first,p.find_last_not_of(L" \t")-first+1);if(!contains(v,p))v.push_back(p);}if(end==wstring::npos)break;start=end+1;}return v; }
void populate(HWND h,int selected=-1) {
 SendDlgItemMessageW(h,IDC_AVAILABLE,LB_RESETCONTENT,0,0); SendDlgItemMessageW(h,IDC_SELECTED,LB_RESETCONTENT,0,0);
 for(size_t i=0;i<available.size();++i) if(!contains(config.selected,available[i].path)){auto row=SendDlgItemMessageW(h,IDC_AVAILABLE,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(available[i].label.c_str()));SendDlgItemMessageW(h,IDC_AVAILABLE,LB_SETITEMDATA,row,i);}
 for(const auto& p:config.selected){auto s=label(p);SendDlgItemMessageW(h,IDC_SELECTED,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));}
 SendDlgItemMessageW(h,IDC_SELECTED,LB_SETCURSEL,selected,0);
 SendDlgItemMessageW(h,IDC_AVAILABLE,LB_SETHORIZONTALEXTENT,650,0);SendDlgItemMessageW(h,IDC_SELECTED,LB_SETHORIZONTALEXTENT,650,0);
}
wstring chosen(HWND h) {
 int row=static_cast<int>(SendDlgItemMessageW(h,activeList,LB_GETCURSEL,0,0));if(row<0)return {};
 if(activeList==IDC_SELECTED)return row<static_cast<int>(config.selected.size())?config.selected[row]:L"";
 auto index=SendDlgItemMessageW(h,IDC_AVAILABLE,LB_GETITEMDATA,row,0);return index>=0&&index<static_cast<LRESULT>(available.size())?available[index].path:L"";
}
struct Preview {wstring path; bool full; Child child;};
INT_PTR CALLBACK PreviewProc(HWND h,UINT msg,WPARAM w,LPARAM l) {
 auto p=reinterpret_cast<Preview*>(GetWindowLongPtrW(h,DWLP_USER));
 if(msg==WM_APP&&p&&p->full){ShowWindow(h,SW_HIDE);return TRUE;}
 if(msg==WM_INITDIALOG){p=reinterpret_cast<Preview*>(l);SetWindowLongPtrW(h,DWLP_USER,l);theme(h);auto args=p->full?L"/s":L"/p "+std::to_wstring(reinterpret_cast<UINT_PTR>(GetDlgItem(h,IDC_SURFACE)));if(!p->child.start(p->path,args)){showError(h,p->child.error);EndDialog(h,0);}else{if(p->full)PostMessageW(h,WM_APP,0,0);SetTimer(h,1,150,nullptr);}return TRUE;}
 if(msg==WM_SETTINGCHANGE){theme(h);return TRUE;}
 if(msg==WM_TIMER&&p&&!p->child.running()){p->child.stop();if(p->full)EndDialog(h,0);KillTimer(h,1);return TRUE;}
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)){if(p)p->child.stop();EndDialog(h,0);return TRUE;}return FALSE;
}
Child configureChild;
INT_PTR CALLBACK ConfigProc(HWND h,UINT msg,WPARAM w,LPARAM) {
 switch(msg) {
 case WM_INITDIALOG: {
  setAppIcons(h);
  for(auto s:{L"Random (no immediate repeat)",L"List order"})SendDlgItemMessageW(h,IDC_ORDER,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));
  for(auto s:{L"Follow Windows",L"Light",L"Dark"})SendDlgItemMessageW(h,IDC_THEME,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));
  SendDlgItemMessageW(h,IDC_ORDER,CB_SETCURSEL,config.random?0:1,0);SendDlgItemMessageW(h,IDC_THEME,CB_SETCURSEL,config.theme,0);
  CheckDlgButton(h,IDC_TIMED,config.timed?BST_CHECKED:BST_UNCHECKED);SetDlgItemInt(h,IDC_MINUTES,config.minutes,FALSE);EnableWindow(GetDlgItem(h,IDC_MINUTES),config.timed);
  wstring folders;for(auto& f:config.folders)folders+=f+L"\r\n";SetDlgItemTextW(h,IDC_FOLDERS,folders.c_str());discover();populate(h);theme(h);SetTimer(h,1,250,nullptr);return TRUE;
 }
 case WM_SETTINGCHANGE: theme(h);return TRUE;
 case WM_TIMER: if(configureChild.process&&!configureChild.running()){configureChild.stop();EnableWindow(GetDlgItem(h,IDC_SETTINGS),TRUE);}return TRUE;
 case WM_CLOSE: configureChild.stop();EndDialog(h,IDCANCEL);return TRUE;
 case WM_COMMAND: {
  int id=LOWORD(w),event=HIWORD(w);
  if((id==IDC_AVAILABLE||id==IDC_SELECTED)&&(event==LBN_SELCHANGE||event==LBN_DBLCLK)){activeList=id;auto p=chosen(h);SetDlgItemTextW(h,IDC_STATUS,p.c_str());if(event!=LBN_DBLCLK)return TRUE;id=id==IDC_AVAILABLE?IDC_ADD:IDC_REMOVE;}
  switch(id){
  case IDC_APPABOUT:{AboutDialog dialog;DialogBoxParamW(instance,MAKEINTRESOURCEW(IDD_ABOUT),h,AboutProc,reinterpret_cast<LPARAM>(&dialog));break;}
  case IDC_ADDALL:{for(const auto& saver:available)if(!contains(config.selected,saver.path))config.selected.push_back(saver.path);populate(h,config.selected.empty()?-1:0);activeList=IDC_SELECTED;break;}
  case IDC_REMOVEALL:config.selected.clear();populate(h);SetDlgItemTextW(h,IDC_STATUS,L"Playback list cleared. Add screen savers before saving, or leave empty for a black screen.");break;
  case IDC_ADD:{activeList=IDC_AVAILABLE;auto p=chosen(h);if(!p.empty()&&!contains(config.selected,p)){config.selected.push_back(p);populate(h,static_cast<int>(config.selected.size()-1));activeList=IDC_SELECTED;}break;}
  case IDC_REMOVE:{int row=static_cast<int>(SendDlgItemMessageW(h,IDC_SELECTED,LB_GETCURSEL,0,0));if(row>=0){config.selected.erase(config.selected.begin()+row);populate(h,std::min(row,static_cast<int>(config.selected.size())-1));}break;}
  case IDC_UP:case IDC_DOWN:{int row=static_cast<int>(SendDlgItemMessageW(h,IDC_SELECTED,LB_GETCURSEL,0,0));int dest=row+(id==IDC_UP?-1:1);if(row>=0&&dest>=0&&dest<static_cast<int>(config.selected.size())){std::swap(config.selected[row],config.selected[dest]);populate(h,dest);}break;}
  case IDC_REFRESH: config.folders=lines(text(h,IDC_FOLDERS));discover();populate(h);break;
  case IDC_BROWSE:{IFileOpenDialog* dialog=nullptr;if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog)))){DWORD opts=0;dialog->GetOptions(&opts);dialog->SetOptions(opts|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);if(SUCCEEDED(dialog->Show(h))){IShellItem* item=nullptr;if(SUCCEEDED(dialog->GetResult(&item))){PWSTR path=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))){auto s=text(h,IDC_FOLDERS);if(!s.empty())s+=L"\r\n";s+=path;SetDlgItemTextW(h,IDC_FOLDERS,s.c_str());CoTaskMemFree(path);config.folders=lines(s);discover();populate(h);}item->Release();}}dialog->Release();}break;}
  case IDC_SETTINGS:case IDC_PREVIEW:case IDC_FULLSCREEN:{auto path=chosen(h);if(path.empty()){dmlib::darkMessageBoxW(h,L"Select a screen saver first.",AppName,MB_OK);break;}if(id==IDC_SETTINGS){if(!configureChild.start(path,L"/c:"+std::to_wstring(reinterpret_cast<UINT_PTR>(h))))showError(h,configureChild.error);else EnableWindow(GetDlgItem(h,IDC_SETTINGS),FALSE);}else{Preview p{path,id==IDC_FULLSCREEN};DialogBoxParamW(instance,MAKEINTRESOURCEW(IDD_PREVIEW),h,PreviewProc,reinterpret_cast<LPARAM>(&p));}break;}
  case IDC_THEME: if(event==CBN_SELCHANGE){config.theme=static_cast<int>(SendDlgItemMessageW(h,IDC_THEME,CB_GETCURSEL,0,0));theme(h);}break;
  case IDC_TIMED: EnableWindow(GetDlgItem(h,IDC_MINUTES),IsDlgButtonChecked(h,IDC_TIMED)==BST_CHECKED);break;
  case IDC_APPHELP:dmlib::darkMessageBoxW(h,L"Add savers to your playback list, then Save. Select Random Screen Saver NG in Windows Screen Saver Settings.\n\nDiscovery scans Windows, System32, SysWOW64, this program's folder, registered current/App Paths savers and your additional folders (not subfolders). Both x86 and x64 savers are supported. Full paths distinguish duplicate names.\n\nWithout timed switching, one saver runs until you return. List order remembers the next saver between sessions; random avoids immediate repeats. Timed switching is suspended when Windows password protection is enabled. Empty or invalid lists show a black screen.\n\nWindows manages lock on resume; this app never changes your security settings. Third-party savers control their own rendering and multi-monitor behaviour. Configure launches the saver's own settings. Close preview to stop it.",AppName,MB_OK);break;
  case IDOK:{BOOL valid=FALSE;UINT minutes=GetDlgItemInt(h,IDC_MINUTES,&valid,FALSE);bool timed=IsDlgButtonChecked(h,IDC_TIMED)==BST_CHECKED;if(timed&&(!valid||minutes<1||minutes>1440)){dmlib::darkMessageBoxW(h,L"Enter a switch time between 1 and 1440 minutes.",AppName,MB_OK|MB_ICONINFORMATION);SetFocus(GetDlgItem(h,IDC_MINUTES));break;}config.timed=timed;if(valid&&minutes>=1&&minutes<=1440)config.minutes=minutes;config.random=SendDlgItemMessageW(h,IDC_ORDER,CB_GETCURSEL,0,0)==0;config.folders=lines(text(h,IDC_FOLDERS));if(!save()){showError(h,GetLastError());break;}configureChild.stop();EndDialog(h,IDOK);break;}
  case IDCANCEL:configureChild.stop();EndDialog(h,IDCANCEL);break;
  } return TRUE;
 }
 }return FALSE;
}

LRESULT CALLBACK BlackProc(HWND h,UINT m,WPARAM w,LPARAM l) {if(m==WM_CLOSE){DestroyWindow(h);return 0;}if(m==WM_SETCURSOR){SetCursor(nullptr);return TRUE;}return DefWindowProcW(h,m,w,l);}
bool secure() {BOOL value=TRUE;return !SystemParametersInfoW(SPI_GETSCREENSAVESECURE,0,&value,0)||value;}
int run(HWND parent) {
 bool preview=parent!=nullptr;if(preview&&!IsWindow(parent))return 1;
 WNDCLASSW wc{};wc.lpfnWndProc=BlackProc;wc.hInstance=instance;wc.lpszClassName=L"RSSNGBlack";wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));RegisterClassW(&wc);
 RECT r{};if(preview)GetClientRect(parent,&r);else r={GetSystemMetrics(SM_XVIRTUALSCREEN),GetSystemMetrics(SM_YVIRTUALSCREEN),0,0};
 int width=preview?r.right:GetSystemMetrics(SM_CXVIRTUALSCREEN),height=preview?r.bottom:GetSystemMetrics(SM_CYVIRTUALSCREEN);
 HWND black=CreateWindowExW(preview?0:WS_EX_TOPMOST|WS_EX_TOOLWINDOW,wc.lpszClassName,L"",(preview?WS_CHILD:WS_POPUP)|WS_VISIBLE,r.left,r.top,width,height,parent,nullptr,instance,nullptr);if(!black)return 1;
 LASTINPUTINFO input{sizeof input};GetLastInputInfo(&input);DWORD initialInput=input.dwTime;
 std::vector<wstring> paths;for(auto& p:config.selected)if(eligible(p))paths.push_back(p);
 auto last=regString(HKEY_CURRENT_USER,L"Software\\RandomScreenSaverNG",L"LastSaver");
 size_t index=0;
 if(!paths.empty()){if(config.random){std::shuffle(paths.begin(),paths.end(),rng);if(paths.size()>1&&same(paths[0],last))std::swap(paths[0],paths[1]);}else {auto it=std::find_if(paths.begin(),paths.end(),[&](const auto& p){return same(p,last);});if(it!=paths.end())index=(static_cast<size_t>(it-paths.begin())+1)%paths.size();}}
 Child child;auto launch=[&](){for(size_t tries=0;tries<paths.size();++tries){auto path=paths[index];auto arg=preview?L"/p "+std::to_wstring(reinterpret_cast<UINT_PTR>(black)):L"/s";if(child.start(path,arg)){if(!preview){HKEY key{};if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\RandomScreenSaverNG",0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr)==ERROR_SUCCESS){RegSetValueExW(key,L"LastSaver",0,REG_SZ,reinterpret_cast<const BYTE*>(path.c_str()),static_cast<DWORD>((path.size()+1)*2));RegCloseKey(key);}}return true;} index=(index+1)%paths.size();}return false;};
 launch();ULONGLONG started=GetTickCount64();bool running=true;
 while(running&&IsWindow(black)) {
  MsgWaitForMultipleObjectsEx(0,nullptr,100,QS_ALLINPUT,MWMO_INPUTAVAILABLE);MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)running=false;TranslateMessage(&msg);DispatchMessageW(&msg);}
  if(preview){if(!IsWindow(parent))break;RECT now{};GetClientRect(parent,&now);MoveWindow(black,0,0,now.right,now.bottom,TRUE);}else{GetLastInputInfo(&input);if(input.dwTime!=initialInput)break;}
  if(child.process&&!child.running())break;
  if(config.timed&&paths.size()>1&&(preview||!secure())&&GetTickCount64()-started>=static_cast<ULONGLONG>(config.minutes)*60000){child.stop();index=(index+1)%paths.size();if(config.random&&index==0){auto previous=paths.back();std::shuffle(paths.begin(),paths.end(),rng);if(same(paths[0],previous))std::swap(paths[0],paths[1]);}launch();started=GetTickCount64();}
 }
 child.stop();if(IsWindow(black))DestroyWindow(black);return 0;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int) {
 instance=h;SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX);wchar_t path[32768]{};GetModuleFileNameW(nullptr,path,32768);executable=normalize(path);
 PWSTR local=nullptr;if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local))){settings=fs::path(local)/L"RandomScreenSaverNG"/L"settings.ini";CoTaskMemFree(local);}else return 1;
 load();int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);wstring arg=argc>1?lower(argv[1]):L"/c";HWND parent=nullptr;
 if(arg.size()>2&&arg[2]==L':')parent=reinterpret_cast<HWND>(static_cast<UINT_PTR>(_wcstoui64(arg.c_str()+3,nullptr,10)));else if(argc>2)parent=reinterpret_cast<HWND>(static_cast<UINT_PTR>(_wcstoui64(argv[2],nullptr,10)));LocalFree(argv);
 if(arg==L"/s"||arg==L"-s")return run(nullptr);
 if(arg.rfind(L"/p",0)==0||arg.rfind(L"-p",0)==0)return parent?run(parent):1;
 if(arg.rfind(L"/a",0)==0||arg.rfind(L"-a",0)==0)return 0;
 if(arg!=L"/c"&&arg!=L"-c"&&arg.rfind(L"/c:",0)!=0&&arg.rfind(L"-c:",0)!=0)return 1;
 auto hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);INITCOMMONCONTROLSEX controls{sizeof controls,ICC_STANDARD_CLASSES|ICC_LINK_CLASS};InitCommonControlsEx(&controls);dmlib::initDarkMode();
 WNDCLASSW host{};host.lpfnWndProc=DefWindowProcW;host.hInstance=instance;host.lpszClassName=L"RSSNGPreviewHost";host.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));RegisterClassW(&host);
 auto result=DialogBoxParamW(instance,MAKEINTRESOURCEW(IDD_CONFIG),IsWindow(parent)?parent:nullptr,ConfigProc,0);if(SUCCEEDED(hr))CoUninitialize();return result==-1?1:0;
}








