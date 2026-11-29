// SPDX-License-Identifier: GPL-3.0-only
// © 2026 MorpheusUK. All Rights Reserved.
#include "../src/main.cpp"
#include <CppUnitTest.h>
#include <fstream>
using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace RandomScreenSaverNGTests {
TEST_CLASS(RegressionTests) {
 fs::path directory;
 wstring file(const wchar_t* name,const std::string& contents) {
  auto path=directory/name;std::ofstream stream(path,std::ios::binary);stream.write(contents.data(),static_cast<std::streamsize>(contents.size()));stream.close();
  Assert::IsTrue(stream.good(),L"Could not write test data");return path.wstring();
 }
public:
 TEST_METHOD_INITIALIZE(Initialize) {
  HMODULE module{};GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&lower),&module);
  wchar_t path[32768]{};GetModuleFileNameW(module,path,32768);
  instance=module;
  auto root=fs::path(path).parent_path().parent_path().parent_path();
  static unsigned sequence=0;directory=root/L"build"/L"unit-state"/(std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(++sequence));
  fs::create_directories(directory);settings=directory/L"settings.ini";executable=root/L"dist"/L"RandomScreenSaverNG.scr";config={};available.clear();activeList=IDC_AVAILABLE;
 }
 TEST_METHOD_CLEANUP(Cleanup) {
  // Only flat, per-test data files are created here; never delete recursively.
  std::error_code ec;for(const auto& entry:fs::directory_iterator(directory))fs::remove(entry.path(),ec);fs::remove(directory,ec);
  config={};available.clear();
 }
 TEST_METHOD(IdenticalRenamedFilesMatchAcrossReadChunks) {
  auto bytes=std::string(100000,'A');auto a=file(L"first.dat",bytes),b=file(L"renamed.dat",bytes);Assert::IsTrue(sameContents(a,b));
 }
 TEST_METHOD(AboutDialogIncludesBrandingLinkAndThemedAppearance) {
  struct Activation {
   HANDLE context=INVALID_HANDLE_VALUE;ULONG_PTR cookie{};
   ~Activation(){if(cookie)DeactivateActCtx(0,cookie);if(context!=INVALID_HANDLE_VALUE)ReleaseActCtx(context);}
  } activation;
  auto manifest=(executable.parent_path().parent_path()/L"src"/L"app.manifest").wstring();ACTCTXW context{sizeof context};context.lpSource=manifest.c_str();activation.context=CreateActCtxW(&context);
  Assert::IsTrue(activation.context!=INVALID_HANDLE_VALUE);Assert::IsTrue(ActivateActCtx(activation.context,&activation.cookie)!=FALSE);
  INITCOMMONCONTROLSEX controls{sizeof controls,ICC_STANDARD_CLASSES|ICC_LINK_CLASS};InitCommonControlsEx(&controls);
  dmlib::initDarkMode();config.theme=2;AboutDialog state;
  HWND about=CreateDialogParamW(instance,MAKEINTRESOURCEW(IDD_ABOUT),nullptr,AboutProc,reinterpret_cast<LPARAM>(&state));
  Assert::IsTrue(about!=nullptr,L"About dialog resource must load");
  auto title=text(about,IDC_ABOUTTITLE),version=text(about,IDC_ABOUTVERSION),website=text(about,IDC_WEBSITE);
  auto websiteLabel=text(about,IDC_WEBSITELABEL);wchar_t labelClass[32]{};GetClassNameW(GetDlgItem(about,IDC_WEBSITELABEL),labelClass,32);
  bool normalLabelFont=SendDlgItemMessageW(about,IDC_WEBSITELABEL,WM_GETFONT,0,0)==SendDlgItemMessageW(about,IDC_ABOUTCOPYRIGHT,WM_GETFONT,0,0);
  bool icon=SendMessageW(about,WM_GETICON,ICON_SMALL,0)!=0&&SendDlgItemMessageW(about,IDC_ABOUTICON,STM_GETIMAGE,IMAGE_ICON,0)!=0;
  bool dark=dmlib::isThemeDark();config.theme=1;SendMessageW(about,WM_SETTINGCHANGE,0,0);bool light=!dmlib::isThemeDark();
  DestroyWindow(about);
  Assert::AreEqual(wstring(AppName),title);Assert::IsTrue(version.rfind(L"Version ",0)==0);Assert::IsTrue(website.find(Website)!=wstring::npos);Assert::IsTrue(icon);Assert::IsTrue(dark);Assert::IsTrue(light);
  Assert::AreEqual(wstring(L"Website:"),websiteLabel);Assert::AreEqual(wstring(L"Static"),wstring(labelClass));Assert::IsTrue(normalLabelFont,L"Website label must match surrounding body text");Assert::IsTrue(website.find(L"Website:")==wstring::npos);
 }
 TEST_METHOD(DisplayNameUsesPublishedResourceRatherThanFilename) {
  auto renamed=directory/L"unrelated-filename.dat";fs::copy_file(executable,renamed);
  Assert::AreEqual(wstring(L"Random Screen Saver NG"),displayName(renamed.wstring()));
  Assert::AreEqual(wstring(L"Random Screen Saver NG  [64-bit]"),label(renamed.wstring()));
 }
 TEST_METHOD(DisplayNameFallsBackForMissingOrInvalidResources) {
  auto invalid=file(L"Friendly fallback.dat","Not a PE resource file");
  Assert::AreEqual(wstring(L"Friendly fallback"),displayName(invalid));
  Assert::AreEqual(wstring(L"Missing saver"),displayName((directory/L"Missing saver.scr").wstring()));
 }
 TEST_METHOD(SameSizeWithDifferentLastByteRemainsDistinct) {
  auto bytes=std::string(100000,'A');auto a=file(L"first.dat",bytes);bytes.back()='B';auto b=file(L"second.dat",bytes);Assert::IsFalse(sameContents(a,b));
 }
 TEST_METHOD(DifferentSizesRemainDistinct) { auto a=file(L"first.dat","abc"),b=file(L"second.dat","abcd");Assert::IsFalse(sameContents(a,b)); }
 TEST_METHOD(MissingFilesAreNotAssumedIdentical) { Assert::IsFalse(sameContents((directory/L"missing.dat").wstring(),(directory/L"also-missing.dat").wstring())); }
 TEST_METHOD(LockedFileIsNotMerged) {
  auto a=file(L"first.dat","same"),b=file(L"second.dat","same");
  HANDLE lock=CreateFileW(a.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr);Assert::IsTrue(lock!=INVALID_HANDLE_VALUE);
  bool match=sameContents(a,b);CloseHandle(lock);Assert::IsFalse(match);
 }
 TEST_METHOD(DeduplicationKeepsFirstPathAndDistinctBuildOrder) {
  auto a=file(L"first.dat","same"),b=file(L"copy.dat","same"),c=file(L"other.dat","diff");std::vector<wstring> paths={b,c,a,b};deduplicatePaths(paths);
  Assert::IsTrue(paths==std::vector<wstring>({b,c}));
 }
 TEST_METHOD(UnavailableSelectedPathsArePreserved) {
  std::vector<wstring> paths={(directory/L"missing.dat").wstring(),(directory/L"other.dat").wstring()};auto expected=paths;deduplicatePaths(paths);Assert::IsTrue(paths==expected);
 }
 TEST_METHOD(UnicodeSettingsRoundTripAndSavedDuplicatesCollapse) {
  auto a=file(L"saver-\u03a9.dat","same"),b=file(L"duplicate.dat","same"),c=file(L"different.dat","diff");
  config.selected={a,b,c};config.folders={(directory/L"folder \u03a9").wstring()};config.theme=2;config.minutes=1440;config.timed=true;config.random=false;auto expected=config;
  Assert::IsTrue(save());config={};load();Assert::IsTrue(config.selected==std::vector<wstring>({a,c}));Assert::IsTrue(config.folders==expected.folders);Assert::AreEqual(2,config.theme);Assert::AreEqual(1440,config.minutes);Assert::IsTrue(config.timed);Assert::IsFalse(config.random);
 }
 TEST_METHOD(InvalidPersistedOptionsAreClamped) {
  Assert::IsTrue(WritePrivateProfileStringW(L"Options",L"Theme",L"99",settings.c_str())!=FALSE);Assert::IsTrue(WritePrivateProfileStringW(L"Options",L"Minutes",L"99999",settings.c_str())!=FALSE);
  load();Assert::AreEqual(2,config.theme);Assert::AreEqual(1440,config.minutes);
  WritePrivateProfileStringW(L"Options",L"Minutes",L"0",settings.c_str());load();Assert::AreEqual(1,config.minutes);
 }
 TEST_METHOD(FolderLinesIgnoreBlankLinesWhitespaceAndCaseDuplicates) {
  auto result=lines(L"  C:\\Savers  \r\n\r\nc:\\savers\n\tD:\\More\t\n");Assert::IsTrue(result==std::vector<wstring>({L"C:\\Savers",L"D:\\More"}));
 }
 TEST_METHOD(InvalidSaverLaunchFailsWithoutLeakedHandles) {
  Child child;Assert::IsFalse(child.start((directory/L"missing.scr").wstring(),L"/s"));Assert::IsTrue(child.process==nullptr&&child.job==nullptr);Assert::AreEqual(static_cast<DWORD>(ERROR_BAD_EXE_FORMAT),child.error);
 }
 TEST_METHOD(BulkOperationsPreserveOrderAndAvoidDuplicates) {
  auto a=file(L"first.dat","first"),b=file(L"second.dat","second");available={{a,L"First"},{b,L"Second"}};config.selected={b};
  ConfigProc(nullptr,WM_COMMAND,MAKEWPARAM(IDC_ADDALL,BN_CLICKED),0);Assert::IsTrue(config.selected==std::vector<wstring>({b,a}));
  ConfigProc(nullptr,WM_COMMAND,MAKEWPARAM(IDC_ADDALL,BN_CLICKED),0);Assert::AreEqual(size_t{2},config.selected.size());
  ConfigProc(nullptr,WM_COMMAND,MAKEWPARAM(IDC_REMOVEALL,BN_CLICKED),0);Assert::IsTrue(config.selected.empty());
 }
};
}

