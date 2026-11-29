# Random Screen Saver NG

**A lightweight screen saver launcher for Windows 11 that brings your favourite screen savers together.**

Choose the screen savers you want to use, arrange a playback list, and let Random Screen Saver NG pick one at random or work through them in order. It runs both 32-bit and 64-bit Windows screen savers from one native 64-bit application.

Written in C++ with the Win32 API, it needs no .NET, WebView, or separately installed Visual C++ runtime. No third-party screen savers are bundled.

## Features

- **Your own playback list:** add individual savers, add all, remove all, and change their order.
- **Random or ordered playback:** avoid immediate random repeats, or continue through the list between sessions.
- **Optional timed switching:** change savers at a chosen interval, subject to Windows password-protection settings.
- **Configure and preview:** open a saver's settings, try an embedded preview, or run it full screen.
- **Friendly names:** show the names published by the savers, with architecture tags and full paths available to distinguish them.
- **Duplicate detection:** identical copies appear once, including copies in System32 and SysWOW64. Different builds remain separate.
- **Additional folders:** find savers installed outside the usual Windows locations.
- **Light, dark, or follow Windows:** native theming powered by [darkmodelib](https://github.com/ozone10/darkmodelib).
- **Native installer:** an Inno Setup wizard that follows the Windows light/dark appearance.

## Requirements

- Windows 11 on an x64 PC.
- At least one compatible Windows `.scr` screen saver to play.
- Administrator access to install or uninstall the application.

The launcher is 64-bit; the savers it launches can be either 32-bit or 64-bit. Compatibility, graphics requirements, and multi-monitor rendering also depend on each individual saver.

## Installation

1. Run the x64 Setup executable supplied with a release, or [build it yourself](#building-from-source).
2. Open **Configure Random Screen Saver NG** from the Start menu.
3. Add savers to your playback list, choose your options, and click **Save**.
4. Open Windows **Screen Saver Settings** and select **Random Screen Saver NG**.
5. Set your idle timeout and preferred lock-on-resume option in Windows.

The installer makes the launcher available in the Windows screen saver list. It does not automatically select it or change your timeout or security settings.

To remove it, use Windows' installed-apps list or the Start menu uninstall shortcut. Your third-party savers and saved configuration are preserved.

## Using the launcher

Use **About**, next to **Help**, to view the version, copyright, license, dependency credit, and GitHub link. The application and installer share a monitor-and-shuffle icon.

Select a saver in either list to see its full path. Use **Add**, **Remove**, **Add all**, **Remove all**, **Move up**, and **Move down** to organise playback. **Configure** opens the selected saver's own settings; **Preview** and **Full screen** let you try it before saving.

If a saver is missing, add its folder using **Browse**, or enter one folder per line under **Additional folders**, then click **Refresh**. Subfolders are not scanned. Click **Save** to keep changes, or **Cancel** to discard them.

With timed switching off, one saver runs until you return or the saver exits. With it on, the launcher rotates at the chosen interval. **Full-screen timed switching is suspended while Windows password protection is enabled, or when its state cannot be read.** Keep your preferred security settings; Windows remains responsible for locking on resume.

Some older savers do not support embedded preview or configuration. The selected appearance applies to the launcher, while each saver controls its own appearance. An empty or unusable playback list displays a black screen.

For command-line options, configuration locations, discovery rules, and troubleshooting, see the [technical notes](docs/technical-notes.md).

## Building from source

Install these tools:

- **Visual Studio 2022** with **Desktop development with C++**, the MSVC v143 build tools, and a Windows SDK.
- **Inno Setup 7** to build the installer.
- Visual Studio's **C++ testing tools** to run the unit tests.

From a PowerShell window in the repository root:

```powershell
# Build the screen saver, installer, and corresponding source archive
powershell -ExecutionPolicy Bypass -File .\build.ps1

# Build the screen saver and distribution files without the installer
powershell -ExecutionPolicy Bypass -File .\build.ps1 -SkipInstaller
```

Outputs are written to `dist/`. The scripts currently use the default Visual Studio 2022 **Community** and **Inno Setup 7** installation paths; adjust them if your tools are installed elsewhere.

You can also open `RandomScreenSaverNG.vcxproj` in Visual Studio and build **Release / x64**. The darkmodelib source is included in `third_party/`; no separate checkout is required.

## Tests

Run the unit tests and native integration checks from the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File .\test.ps1
```

The Microsoft C++ unit tests cover duplicate detection, display names, settings, folder parsing, and list operations. Integration checks also exercise Windows' built-in 32-bit and 64-bit savers and process cleanup. Test results are saved to `build/test-results/unit-tests.trx`.

To use Visual Studio's Test Explorer, open `RandomScreenSaverNG.Tests.vcxproj`. See the [test details](docs/technical-notes.md#testing) for prerequisites and data locations.

## License and acknowledgements

**© 2026 MorpheusUK. All Rights Reserved.**

Random Screen Saver NG is licensed under the **GNU General Public License, version 3 only** (`GPL-3.0-only`). You may use, modify, and redistribute it under the terms of the [license](LICENSE). Binary distributions include the license and complete corresponding source archive.

Dark mode support uses **darkmodelib**, © 2025–2026 ozone10, provided under [MPL-2.0](third_party/darkmodelib/LICENSE.md) with [MIT-licensed portions](third_party/darkmodelib/LICENSE-MIT.md). Its source and notices are retained. Third-party screen savers remain subject to their own licenses.

## Warranty and liability

This software is provided **without warranty**, to the extent permitted by applicable law, including without implied warranties of merchantability or fitness for a particular purpose. You assume the risk of using it. Except where applicable law requires otherwise or a written agreement provides otherwise, the copyright holders and other parties are not liable for damages arising from its use or inability to be used. See sections 15 and 16 of the [GPL v3 license](LICENSE) for the full terms.


