<p align="right"><strong>English</strong> · <a href="./README.pt-BR.md">Português</a></p>

<p align="center"><img src="docs/icone.png" width="96" alt=""></p>

<h1 align="center">Mimo</h1>

<p align="center">Pretty, lightweight widgets for the Windows and macOS desktop.<br>
One small file, no installer and nothing running in the background.</p>

<p align="center">
  <a href="https://github.com/emillybudri/mimo/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/emillybudri/mimo?color=e0607e" /></a>
  <a href="https://github.com/emillybudri/mimo/actions/workflows/build.yml"><img alt="Build" src="https://github.com/emillybudri/mimo/actions/workflows/build.yml/badge.svg" /></a>
  <a href="./LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-8b5cf6" /></a>
  <img alt="Windows 10 and 11, 64-bit" src="https://img.shields.io/badge/Windows-10%20%C2%B7%2011-0ea5e9" />
  <img alt="macOS 13 or later" src="https://img.shields.io/badge/macOS-13%2B-64748b" />
</p>

<p align="center">
  <a href="#widgets">Widgets</a> ·
  <a href="#getting-started">Getting started</a> ·
  <a href="#customize">Customize</a> ·
  <a href="#truly-lightweight">Lightweight</a> ·
  <a href="#build-from-source">Build</a> ·
  <a href="#faq">FAQ</a> ·
  <a href="#contributing">Contributing</a>
</p>

<p align="center"><img src="docs/capturas/vitrine.png" alt="Clock, calendar, tasks, analog clock, network, system, note, countdown, quotes and shortcuts on a pink and lilac background"></p>

## Widgets

| Widget | What it does |
|---|---|
| **Clock** | Large time, stacked or on one line, with optional date, seconds and 12-hour format |
| **Analog clock** | A clock face, with optional second hand and numbers |
| **Calendar** | The month with today highlighted; arrows to browse, click the title to go back to today |
| **Tasks** | A to-do list: click the circle to complete, the text to edit, drag to reorder |
| **Note** | A sticky note on the screen, with a title and free text |
| **System** | CPU, memory, disk and battery usage as bars |
| **Network** | Download and upload speed with a graph of the last minute |
| **Countdown** | How many days are left until a date (or have passed since) |
| **Quotes** | One quote a day, on an interval or on every click, from a file of your own |
| **Shortcuts** | Programs, folders, files and websites with their real icons; drag things in |
| **Photo** | A frame for the photo you pick or drag onto it |

Every widget can have its own theme, size and opacity, all from the right-click menu.

<p align="center"><img src="docs/capturas/temas.png" alt="The same clock in the nine themes: rosa, papel, menta, lavanda, noite, grafite, oceano, vidro and transparente"></p>

## Getting started

**Requirements:** Windows 10 or 11, 64-bit, or [macOS 13 or later](#on-the-mac). Nothing else to install.

1. Download `mimo.exe` from the [latest release](https://github.com/emillybudri/mimo/releases/latest).
2. Open it. A clock, a calendar and a task list appear in the corner of the screen, and an icon shows up in the tray (next to the Windows clock).
3. **Right-click** a widget to change its theme, size, opacity and options. The tray icon adds new widgets, changes the theme of all of them and turns on **Start with Windows**.
4. To drag widgets around, turn on **Move widgets**; turn it off when you are done.

Widgets live on the desktop, behind your windows, as part of the wallpaper. They do not show up in the taskbar or in Alt+Tab. The interface follows your Windows language (English or Portuguese).

> [!NOTE]
> The executable is not code-signed, so the first time you open it Windows SmartScreen may say it "protected your PC". Click **More info → Run anyway**. The build is reproducible from this repository by the [build workflow](.github/workflows/build.yml).

### On the Mac

For Apple silicon and Intel Macs. The widgets, themes and `mimo.ini` are the same; this is what changes:

1. Download `Mimo-macOS.zip` from the [latest release](https://github.com/emillybudri/mimo/releases/latest), open it and move **Mimo** to the **Applications** folder.
2. Open it. The icon shows up in the menu bar, with the same menu as the Windows tray icon. **Open at login** takes the place of **Start with Windows**.
3. Your data is in `~/Library/Application Support/Mimo`. For portable mode, put `mimo.ini` next to `Mimo.app`.

> [!NOTE]
> The app is not notarized by Apple, so macOS blocks it the first time. Go to **System Settings → Privacy & Security** and click **Open Anyway**.

To uninstall, turn off **Open at login**, choose **Quit** and move `Mimo.app` to the Trash, along with the data folder if you want.

### Where your data lives

Everything is stored in `%APPDATA%\Mimo`: `mimo.ini` with positions and options, plus one text file for each task list, note and quote list. They are plain files you can open, copy and back up.

**Portable mode:** put a `mimo.ini` (it can be empty) next to `mimo.exe` and the data is kept in that folder instead. Handy for a USB drive or for keeping everything in a synced folder.

### Uninstall

Turn off **Start with Windows** in the tray menu, choose **Quit**, then delete `mimo.exe` and, if you want to remove your data too, the `%APPDATA%\Mimo` folder. Mimo writes nothing else to your system.

## Customize

`mimo.ini` is edited by the app itself, but you can also edit it by hand (**Edit settings** in the menu): Mimo notices when you save it and reloads on its own. You can create themes with your own colors, change the font, set the size and width of each widget and more. Every option is listed in the [configuration guide](docs/CONFIGURATION.md), and there is a complete example in [exemplos/vitrine.ini](exemplos/vitrine.ini).

Setting names are in Portuguese (`Tema`, `Largura`, `Titulo`…) whatever the interface language; the guide explains each one. `Idioma=en` in `[Geral]` forces the English interface.

Custom fonts: put `.ttf` or `.otf` files in a `fontes` folder next to the program or the settings file, and use the font name in `Fonte=`.

## Truly lightweight

Measured with `tools\medir.ps1` for 5 minutes, with clock, calendar, tasks and system open, on a laptop with an Intel Core i5-13420H and Windows 11:

| Measure | Result |
|---|---|
| Size of `mimo.exe` | 401 KB |
| Time to start | 441 ms |
| Memory in use (average) | 10.6 MB |
| Private memory | 8.4 MB |
| CPU per hour | 9.4 s |
| Average CPU | 0.022 % |
| Threads | 8 |
| GDI objects | 25 |

Why it uses so little:

- **It only redraws when something changes.** The clock wakes up once a minute, aligned to the turn of the minute; the calendar, once a day, at midnight. There is no loop spinning all the time.
- **It stops when the screen is off.** With the monitor off, no widget updates.
- **Windows efficiency mode** (EcoQoS): the process asks to run on the low-power cores.
- **Software rendering straight into the window**, with no GPU, no embedded browser and no scripting language.
- **A single process, with no service, no updater and no internet access.**

To measure on your computer: `powershell -File tools\medir.ps1 -Minutos 5`.

## Build from source

All you need is [Zig](https://ziglang.org/download/) 0.17 (`winget install zig.zig`), which ships the C++ compiler and the Windows libraries.

```
.\build.cmd
```

Or, in Git Bash or WSL, `sh build.sh`. The program is written to `dist\mimo.exe`.

To see the widgets without opening the app (useful for testing themes):

```
dist\mimo.exe --dados exemplos\pasta --png capturas --esperar 3
```

`--dados` (or `--data`) uses another data folder, `--png` saves each widget as an image and quits, and `--esperar` (or `--wait`) gives the monitors a few seconds to collect samples.

### On the Mac

You need the Xcode command line tools (`xcode-select --install`).

```
sh build-mac.sh
```

The app is written to `dist/Mimo.app`. The options above work too: `dist/Mimo.app/Contents/MacOS/mimo --dados folder --png captures`.

### Code layout

```
src/
  main.cpp       windows, menus, tray, positions and settings reload
  app.h          shared types: Widget, Canvas, Theme, Ini
  canvas.cpp     drawing with Direct2D and DirectWrite, custom fonts
  theme.cpp      built-in and custom themes
  editor.cpp     in-place text box, clipboard, file picker
  util.cpp       text, dates, files and the .ini reader that keeps comments
  widgets/       one file per widget
  mac/           the macOS version of main, canvas, editor and the system calls
res/             icon and version information
tools/           measurement, showcase and icon generation
```

A new widget is a class that inherits from `Widget`, implements `Size()` and `Draw()` and is added to the list in `widgets.cpp`. Widgets are shared by both systems: `mac/win.h` has the Windows names they use.

## FAQ

<details>
<summary><strong>Does it slow down my computer or drain the battery?</strong></summary>

No. Widgets sleep until their content changes, stop while the screen is off and run in Windows efficiency mode. See the measurements above.
</details>

<details>
<summary><strong>Does it connect to the internet?</strong></summary>

No. Mimo never makes network requests. The network widget only reads your adapters' counters, and **About Mimo** just opens this page in your browser.
</details>

<details>
<summary><strong>How do I move a widget?</strong></summary>

Turn on **Move widgets** in the tray or right-click menu, drag the widgets, then turn it off so you don't move them by accident.
</details>

<details>
<summary><strong>Can I have several clocks or task lists?</strong></summary>

Yes. Use **Add widget** or **Duplicate** as many times as you like. Each one keeps its own options and file.
</details>

<details>
<summary><strong>Does it work with multiple monitors?</strong></summary>

Yes. Widgets can be placed on any monitor; their position is saved in `mimo.ini` as screen coordinates.
</details>

## Contributing

Bug reports, ideas, new themes and new widgets are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) to get started, and see [CHANGELOG.md](CHANGELOG.md) for what changed in each version.

## License

Created by [Emilly Budri](https://github.com/emillybudri). Released under the [MIT License](LICENSE): use, modify and share it freely, keeping the copyright notice.
