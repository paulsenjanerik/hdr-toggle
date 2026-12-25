<div align="center">

<img src="docs/images/icon.png" width="88" alt="">

# HDR Toggle

**Turn HDR on and off in Windows 11 from an icon next to the clock, or with a keyboard shortcut.**

[![Build](https://github.com/paulsenjanerik/hdr-toggle/actions/workflows/build.yml/badge.svg)](https://github.com/paulsenjanerik/hdr-toggle/actions/workflows/build.yml)
![Windows 11](https://img.shields.io/badge/Windows-11-0078D4)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

[**Download**](https://github.com/paulsenjanerik/hdr-toggle/releases/latest) · [User guide](docs/user-guide.md) · [Building](docs/building.md) · [Changelog](CHANGELOG.md)

<img src="docs/images/screenshot.png" width="820" alt="The tray menu with HDR on and HDR off, and the settings window">

</div>

## Features

- **Two clicks:** right-click the icon and choose **HDR on** or **HDR off**
- **Your displays:** switch all HDR displays, or only the ones you select
- **Keyboard shortcut:** choose your own, and use it from any program
- **Starts with Windows**, if you want it to
- **Command line:** works with scripts, a Stream Deck or a game launcher
- **Small and native:** one exe under 1 MB. No .NET, no administrator rights, no network access

## Download

Get the [latest release](https://github.com/paulsenjanerik/hdr-toggle/releases/latest). You need 64-bit
Windows 11 and a display that supports HDR.

| File | |
| --- | --- |
| `HDRToggle-<version>-x64.msi` | **Installer.** Adds a Start menu shortcut and can be uninstalled as usual. |
| `HDRToggle-<version>-portable.zip` | **Portable.** Extract it and run `HDRToggle.exe`. Settings stay in the same folder. |

> [!NOTE]
> The files are not code-signed, so Windows SmartScreen may warn you. Choose **More info** > **Run
> anyway** if you trust the download. `SHA256SUMS.txt` has the checksums.

## Getting started

1. Start HDR Toggle. The settings window opens the first time.
2. Choose your displays and, if you like, a keyboard shortcut. Then select **OK**.
3. Windows hides new icons behind the **^** arrow next to the clock. Drag the HDR icon onto the taskbar
   to keep it visible.

## Command line

```powershell
HDRToggle.exe --on       # Turn HDR on
HDRToggle.exe --off      # Turn HDR off
HDRToggle.exe --toggle   # Switch to the opposite state
```

These use the displays chosen in the settings. The [user guide](docs/user-guide.md#command-line) has all
the options and an example that turns HDR on only while a game is running.

## Common questions

**Why are HDR on and HDR off gray?**
Windows does not report HDR support for the chosen displays. Check that HDR is turned on in the
display's own menu, and that the cable supports it.

**Why does the screen go black for a moment?**
The display is changing mode. The same happens when you use Windows Settings.

**Doesn't Windows have a shortcut for this?**
Yes, <kbd>Win</kbd>+<kbd>Alt</kbd>+<kbd>B</kbd>. HDR Toggle adds the tray icon, a choice of displays,
a shortcut you decide yourself, and the command line.

More help is in the [user guide](docs/user-guide.md#troubleshooting).

## Contributing

Bug reports and pull requests are welcome. `./scripts/build.ps1` builds, tests and packages everything;
see [building](docs/building.md) for what you need.

## License

[MIT](LICENSE)
