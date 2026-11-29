# Technical notes

This guide supplements the [README](../README.md) with implementation details and troubleshooting information.

## Installation layout

The installer places the application and supporting files in Program Files. It also installs a self-contained copy of `RandomScreenSaverNG.scr` in the native Windows System32 folder so Windows Screen Saver Settings can discover it.

The installer requires administrator rights and uses Inno Setup 7 with `WizardStyle=modern dynamic`. Post-install options can open configuration and Windows Screen Saver Settings. Installation does not select the active saver or change the idle timeout or password-protection settings.

Uninstall preserves per-user configuration and third-party savers. It removes the current user's selected-saver registry entry if that entry points to this application's installed copy.

## Discovery and display names

Discovery scans `.scr` files in:

- The Windows directory, native System32, and SysWOW64.
- The launcher's own folder.
- Additional folders entered in configuration.
- Current and policy-configured saver registry paths, and `.scr` entries in App Paths, in both registry views.

There is no universal registry catalog of every installed screen saver. Additional folders cover installations that these locations do not expose. Folder scans are nonrecursive.

Only x86 and x64 executable PE `.scr` files are accepted. The launcher excludes itself and deduplicates paths and byte-identical file contents. Different builds remain separate. Saved playback lists keep the first selected copy and its position when identical copies are collapsed; saving persists the cleaned list. Unreadable files are not assumed to be duplicates. Missing selected files remain listed as unavailable.

Friendly names come from string resource 1, falling back to the filename stem when that resource is absent. Files are mapped as resources without executing the saver's code or loading its dependent DLLs. Architecture tags and the path display distinguish different installations with the same name.

## Playback and process handling

Random playback avoids immediate repeats, including between sessions. List-order playback remembers the last successfully launched saver and advances to the next entry.

Input ends full-screen playback. A black background covers the virtual desktop during startup, or when no selected saver is usable. Invalid or unlaunchable entries are skipped during launch. If a launched saver exits, the launcher exits too.

Each launched saver runs in a separate process contained in a kill-on-close job. Closing preview or ending playback terminates the child and its descendants. Savers requiring elevation or breakaway processes may not work with this arrangement.

Timed switching is suspended in full-screen mode while Windows password protection is enabled or its state cannot be read. Windows controls lock on resume. The launcher does not change these security settings.

## Configuration storage

| Data | Location |
| --- | --- |
| Per-user settings | `%LOCALAPPDATA%\RandomScreenSaverNG\settings.ini` |
| Last successfully launched saver | `HKCU\Software\RandomScreenSaverNG\LastSaver` |

Settings are written using a temporary file followed by replacement. Cancel discards configuration edits. Uninstall leaves these settings available for a later reinstall.

## Command line

| Arguments | Behaviour |
| --- | --- |
| None, `/c`, or `/c:HWND` | Open configuration, optionally owned by the supplied window. |
| `/s` | Run full screen. |
| `/p HWND` or `/p:HWND` | Run an embedded preview inside the supplied window. |
| `/a` | Return from a legacy password-change request without changing Windows security. |

## Troubleshooting

**A saver is not listed:** add its installation folder, then Refresh. Check that it is an x86 or x64 executable `.scr` file and that the file is readable.

**Preview is empty or configuration does not open:** some third-party savers do not implement `/p` or `/c`. Try the saver through Windows Screen Saver Settings to compare behaviour. Rendering, graphics dependencies, and multi-monitor support belong to the individual saver.

**A launch is blocked:** release binaries are unsigned. Review any Windows or antivirus notification for the exact executable, command, and timestamp involved. A launch failure alone does not identify whether the cause is antivirus intervention, a missing dependency, or a saver compatibility problem.

**Timed switching does not happen:** check the selected interval and Windows' password-protection setting. Keep your preferred protection enabled; switching is intentionally suspended in secure full-screen playback.

## Testing

`test.ps1` builds the application, runs the Microsoft C++ unit test framework suite, and runs the native integration executable. A failing build or test causes the script to fail.

The unit suite covers multi-chunk content comparison, same-size different files, missing and locked files, duplicate order, unavailable paths, Unicode settings, saved-list migration, invalid persisted options, folder parsing, failed launches, display names and fallback names, bulk selection, and the About dialog branding, icons, link, and light/dark themes. It uses data under `build/unit-state` and does not launch third-party savers.

Integration checks cover x64 output, self exclusion, invalid-file filtering, settings persistence, discovery, duplicate migration, list operations, x86/x64 child launching, and job cleanup. They require Windows' built-in `System32\scrnsave.scr` and `SysWOW64\scrnsave.scr` and use settings under `build/test-state`. They do not change the user's Windows screen saver settings.

Framework results are written to `build/test-results/unit-tests.trx`. The tests are built separately from the application and add no application runtime dependency.

## Distribution and source

`build.ps1` produces the saver, installer, license files, dependency source archive, and versioned complete source archive in `dist/`. The complete archive includes application and dependency source, project files, tests, documentation, and build/installation scripts.

Supply the corresponding source archive with binary releases. The installer includes it and the license notices. The project's GPL v3 terms and darkmodelib's existing MPL-2.0/MIT notices are retained; no third-party savers are included.

The application icon is included at `src/app.ico`. To recreate its multi-resolution frames from the vector drawing, run `tools/generate-icon.ps1`. The same icon is embedded in the application and Inno Setup installer.

