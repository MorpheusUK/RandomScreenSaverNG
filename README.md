# Random Screen Saver NG

© 2026 MorpheusUK. All Rights Reserved.

Licensed under the GNU General Public License, version 3 only (SPDX: GPL-3.0-only). You may redistribute and modify this program under that license. This program is provided without warranty, including the implied warranties of merchantability or fitness for a particular purpose. See [LICENSE](LICENSE) for the full terms.

A native x64 C++/Win32 screen saver launcher for Windows 11. Runs x86 and x64 .scr files as separate processes. No .NET, WebView or separately installed C++ runtime is required.

Screen saver lists use the published display name from string resource 1, with the filename as a fallback if that resource is absent. Names are read as resources without executing the saver, for both x86 and x64 files. Architecture tags and the full-path display remain available.

## Build
Open RandomScreenSaverNG.vcxproj in Visual Studio 2022 (Desktop development with C++ / Windows SDK), select Release / x64, or run:

    powershell -ExecutionPolicy Bypass -File .\build.ps1

The script builds dist\RandomScreenSaverNG.scr and the Inno Setup 7 installer in dist. Pass -SkipInstaller to build only the saver. A source snapshot of darkmodelib from I:\darkmodelib is included in third_party; it is compiled unchanged and statically linked. The installer uses WizardStyle=modern dynamic.

## Install and use
Run the x64 Setup executable. It installs the launcher to Program Files and a self-contained copy in the native Windows System32 folder so Windows Screen Saver Settings discovers it. Installation requires administrator rights. The installer does not select a saver or change lock/password/timeout settings automatically.

Open Configure Random Screen Saver NG from Start. Add savers to your playback list, choose appearance and playback options, then Save. Select Random Screen Saver NG in Windows Screen Saver Settings and choose your idle timeout and lock-on-resume preference there.

Use Add all to append every available saver without duplicates and Remove all to clear the playback list. Existing entries keep their order when adding all. Cancel discards bulk edits as well as individual changes.

Discovery scans .scr files in Windows, native System32, SysWOW64, the launcher's folder, registry current/policy saver paths and .scr App Paths entries in both registry views. Windows has no universal registry catalog of all savers; add any other install folders in the additional-folders box (one per line). Scans are nonrecursive. Refresh applies folder edits; Save persists them. The launcher excludes itself, deduplicates paths and byte-identical file contents, and accepts only x86/x64 executable PE .scr files. Architecture tags and the path display distinguish duplicate names. Selected files remain listed as unavailable if moved or removed. Identical copies (including copies in System32 and SysWOW64) appear once; different builds remain separate. Existing playback lists collapse identical copies while preserving the first selected path and playback order. These changes persist when you Save.

Configure opens the selected saver's own settings. Preview opens an embedded preview window; Full screen starts that saver directly. Some third-party savers do not implement /p preview or /c configuration. Their rendering, monitor coverage and compatibility are controlled by the saver itself.

Random playback avoids immediate repeats, including across sessions. List order remembers the last successfully launched saver and continues at the next entry. Without timed switching, a saver runs until input or its own exit. Timed switching rotates through the list. For conservative compatibility with Windows secure screen saver behaviour, full-screen timed switching is suspended when Windows password protection is enabled (or its state cannot be read). Do not disable your desired security settings merely to enable rotation. The launcher never changes them.

Input ends full-screen playback. A black background covers the virtual desktop while children start or when no selected saver is usable. If a child exits, the launcher also exits. Invalid or unlaunchable entries are skipped during launch. Child processes and descendants are contained in kill-on-close jobs and cleaned up when preview or playback ends. Savers that require elevation or breakaway processes may not work.

Settings are per user at %LOCALAPPDATA%\RandomScreenSaverNG\settings.ini; Cancel discards edits. Playback position is in HKCU\Software\RandomScreenSaverNG\LastSaver. Uninstall preserves user configuration and third-party savers. Light, Dark and Follow Windows affect the configuration UI, not the launched saver.

## Command line
- No argument, /c, /c:HWND: configuration.
- /s: full screen.
- /p HWND or /p:HWND: embedded Windows preview.
- /a: legacy password-change request, returns without changing Windows security.

## Dependencies and licensing
The application is licensed under GPL v3. The distribution includes LICENSE.txt and RandomScreenSaverNG-1.0.3-source.zip containing the complete corresponding source, dependency source and build/installation scripts. Distribute the corresponding source archive together with binary releases.

darkmodelib, copyright (c) 2025-2026 ozone10, is included unmodified under MPL-2.0 with MIT portions. See third_party/darkmodelib/LICENSE.md and LICENSE-MIT.md; both notices are distributed with binaries. Corresponding library source is in third_party/darkmodelib. Distribute that source alongside binary releases to satisfy MPL source availability obligations. This project includes no third-party screen savers.

Release binaries are unsigned. Code signing and tests against your installed third-party savers are needed before broad distribution.

## Verification
Run `powershell -ExecutionPolicy Bypass -File .\test.ps1` to build the application, run the Microsoft C++ unit test framework suite, and run the native integration checks. Visual Studio's C++ testing tools are required. The 14 independent unit tests cover multi-chunk content comparison, same-size different files, missing/locked files, duplicate order, unavailable paths, Unicode settings and saved-list migration, invalid persisted options, folder parsing, failed launches, display-name resources and fallback names, and bulk selection. Unit tests use temporary data under build/unit-state and do not launch third-party savers. Results are written to build/test-results/unit-tests.trx. Open RandomScreenSaverNG.Tests.vcxproj in Visual Studio to use Test Explorer; tests are built into a separate DLL and add no runtime dependencies to the application.

Run .\test.ps1 for native integration checks: x64 PE output, self exclusion, invalid-file filtering, Unicode settings round-trip, Windows x86 and x64 child launching and job cleanup, discovery, content deduplication, saved-list migration, and bulk-list operations. The tests store their settings under build/test-state and do not change your Windows screen saver settings. Windows' built-in System32 and SysWOW64 scrnsave.scr files are required for these checks.




