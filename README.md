# HDR Toggle

Turn HDR on and off in Windows 11 from an icon next to the clock, or with a keyboard shortcut,
instead of clicking through *Settings > System > Display* every time you start a game.

![The tray menu](docs/images/menu.png)
![The settings window](docs/images/settings.png)

- Right-click the icon and choose **HDR on** or **HDR off**
- Choose which displays to switch: all of them, or only the ones you select
- Global keyboard shortcut that also works while a game is running
- Can start with Windows
- Can be used from scripts, for example `HDRToggle.exe --on`
- One small native program. No .NET, no background service, no administrator rights, no network access

## Download

Get the latest version from the [releases page](https://github.com/paulsenjanerik/hdr-toggle/releases/latest):

| File | Use it if |
| --- | --- |
| `HDRToggle-<version>-x64.msi` | You want to install it, with a Start menu shortcut and normal uninstall. |
| `HDRToggle-<version>-portable.zip` | You do not want to install anything. Extract the folder and run `HDRToggle.exe`. |

The files are not code-signed, so Windows SmartScreen may show a warning. Choose **More info** >
**Run anyway** if you trust the download. You can compare the files with `SHA256SUMS.txt`, or
[build them yourself](docs/building.md).

**Requirements:** 64-bit Windows 11 and a display that supports HDR.

## Getting started

1. Start HDR Toggle. The settings window opens the first time.
2. Choose your displays and, if you like, a keyboard shortcut. Select **OK**.
3. Windows 11 hides new icons behind the **^** arrow next to the clock. Drag the HDR icon from there
   onto the taskbar to keep it visible.

The [user guide](docs/user-guide.md) describes every setting, the command-line options and
troubleshooting.

> Windows also has a built-in shortcut, <kbd>Win</kbd>+<kbd>Alt</kbd>+<kbd>B</kbd>, that turns HDR on
> and off. HDR Toggle adds the tray icon, a choice of displays, a shortcut you decide yourself, and
> command-line options.

## Contributing

Bug reports and pull requests are welcome. See [building](docs/building.md) for how to build, test and
release.

## License

[MIT](LICENSE)
