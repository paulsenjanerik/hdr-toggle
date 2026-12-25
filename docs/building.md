# Building

## What you need

- Visual Studio 2022 or later, or its Build Tools, with **Desktop development with C++** and Windows SDK
  10.0.26100 or later. This includes CMake.
- The [.NET SDK](https://dotnet.microsoft.com/download) 8 or later, only for the MSI. It runs
  [WiX](https://wixtoolset.org/), which the script downloads. The program itself does not use .NET.

## Build, test and package

```powershell
./scripts/build.ps1            # Everything
./scripts/build.ps1 -SkipMsi   # Without the MSI, so the .NET SDK is not needed
```

The zip, the MSI and their checksums end up in `dist\`. The exe is `build\Release\HDRToggle.exe`.

## Layout

| Path | Contents |
| --- | --- |
| `src/main.cpp` | Tray icon, menu, shortcut and command line |
| `src/settings_dialog.cpp` | The settings window |
| `src/hdr.cpp` | Finds displays and switches HDR |
| `src/settings.cpp`, `src/hotkey.cpp`, `src/autostart.cpp` | Settings file, shortcuts and the startup entry |
| `installer/` | WiX source for the MSI and files for the zip |
| `tests/` | Tests for the logic that does not depend on connected monitors |
| `tools/make_icons.py` | Draws the icons in `res/` and the installer images |

## How HDR is switched

`src/hdr.cpp` uses the documented display configuration API in Windows, `DisplayConfigSetDeviceInfo`:

- Windows 11 24H2 and later: `DISPLAYCONFIG_DEVICE_INFO_SET_HDR_STATE`
- Older versions: `DISPLAYCONFIG_DEVICE_INFO_SET_ADVANCED_COLOR_STATE`

The newer call is preferred because the older one does not tell HDR apart from automatic color
management.

## Making a release

1. Change the version number in `CMakeLists.txt` and describe the changes in `CHANGELOG.md`.
2. Commit, then push a tag with the same number:

   ```powershell
   git tag v1.0.1
   git push origin v1.0.1
   ```

GitHub Actions builds, tests and publishes the zip and the MSI as a release.
