# User guide

## The tray icon

| Action | Result |
| --- | --- |
| Right-click | Opens the menu: **HDR on**, **HDR off**, **Settings** and **Exit** |
| Left-click | Opens the same menu, or turns HDR on/off if you choose that in the settings |
| Hover | Shows whether HDR is on or off for each chosen display |

A dot in the menu marks the current state. There is no dot if HDR is on for some of the chosen displays
and off for others.

The icon is white text without a background. On a light taskbar it gets a black background so it stays
readable.

## Settings

Open them from the menu, or by starting HDR Toggle again while it is running.

![The settings window](images/settings.png)

### Displays

- **All displays that support HDR** also covers displays you connect later.
- **Only these displays** switches only the ones you tick. A display that is not connected right now
  keeps its place in your selection.

The list shows whether HDR is on, off or not supported. This is what Windows reports, so a display with
HDR turned off in its own on-screen menu is shown as *Not supported*.

### Keyboard shortcut

Click the field and press the keys you want, for example <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>H</kbd>.
**Clear** removes the shortcut.

- Letters, digits and other typing keys need Ctrl, Alt or Win. Function keys, Pause and Scroll Lock can
  be used alone.
- If HDR is on for some of the chosen displays and off for others, the shortcut turns it on for all of
  them. Press it again to turn it off.
- On keyboards with <kbd>AltGr</kbd>, that key counts as Ctrl+Alt. Avoid Ctrl+Alt together with a key you
  type symbols with, such as <kbd>AltGr</kbd>+<kbd>2</kbd> for @ on a Norwegian keyboard.

### Start with Windows

Starts HDR Toggle when you sign in. You also find it under *Settings > Apps > Startup*. If you use the
portable version and move the folder, start the program once from the new place to update the entry.

## Command line

Useful for shortcuts, scripts, a Stream Deck or a game launcher.

| Option | Result |
| --- | --- |
| `--on` | Turns HDR on and exits |
| `--off` | Turns HDR off and exits |
| `--toggle` | Switches to the opposite state and exits |
| `--exit` | Closes the running tray icon |
| `--background` | Starts the tray icon without opening a window |

These use the displays chosen in the settings, and the tray icon does not have to be running. The exit
code is 0 on success, 1 if HDR could not be switched and 2 for an unknown option.

A batch file that turns HDR on only while a game is running:

```bat
start /wait "" "%LOCALAPPDATA%\Programs\HDR Toggle\HDRToggle.exe" --on
start /wait "" "C:\Games\MyGame\game.exe"
start /wait "" "%LOCALAPPDATA%\Programs\HDR Toggle\HDRToggle.exe" --off
```

## Where things are stored

| | Installed | Portable |
| --- | --- | --- |
| Program | `%LOCALAPPDATA%\Programs\HDR Toggle` | The folder you extracted |
| Settings | `%APPDATA%\HDR Toggle\settings.ini` | `settings.ini` in the same folder |

The file `portable.txt` is what makes the program portable. Keep it next to `HDRToggle.exe`.

## Updating and uninstalling

- **Installed:** run the new MSI to update. Settings are kept. Uninstall from *Settings > Apps >
  Installed apps*. Your settings file is left behind, so delete `%APPDATA%\HDR Toggle` if you want it
  gone.
- **Portable:** exit the program and extract the new version over the old one. To remove it, turn off
  **Start with Windows**, exit and delete the folder.

## Troubleshooting

**I cannot see the icon.** Look behind the **^** arrow next to the clock and drag the icon onto the
taskbar.

**HDR on and HDR off are gray.** Windows does not report HDR support for any of the chosen displays.
Check that HDR is enabled in the display's own menu, that the cable and port support it, and that
*Settings > System > Display > HDR* offers the switch.

**The shortcut does not work.** Another program may use it. HDR Toggle tells you when that happens.
Choose a different one.

**The screen goes black for a moment.** That is normal. The display is changing mode, just as when you
use Windows Settings.
