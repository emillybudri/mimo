<p align="right"><strong>English</strong> · <a href="./CONFIGURACAO.md">Português</a></p>

# Configuration

Almost everything can be set from the right-click menu of a widget or from the tray icon. This guide is for going further by editing `mimo.ini` by hand (**Edit settings** in the menu). When you save the file, Mimo reloads on its own.

The file lives in `%APPDATA%\Mimo\mimo.ini`, or next to `mimo.exe` in portable mode (on the Mac, `~/Library/Application Support/Mimo/mimo.ini` or next to `Mimo.app`). It is a plain UTF-8 `.ini` file: sections in brackets, one option per line, and `;` or `#` at the start of a line for comments (Mimo keeps them when it saves).

Setting names and most values are in Portuguese, whatever the interface language. Where a value also has an English spelling, the tables below say so.

Yes/no values accept `1`, `sim`, `true`, `yes` or `on` to turn something on, and anything else to turn it off.

## General

```ini
[Geral]
Tema=rosa
Idioma=auto
Travado=1
Bandeja=1
Fonte=Segoe UI
```

| Option | What it does | Default |
|---|---|---|
| `Tema` | Theme of every widget that has not picked its own | `rosa` |
| `Idioma` | Interface language: `auto` (the system one), `pt` or `en` | `auto` |
| `Travado` | `0` lets you drag widgets around the screen | `1` |
| `Bandeja` | `0` hides the tray icon | `1` |
| `Fonte` | Font of every widget | `Segoe UI` (the system font on the Mac) |

## Widgets

Each widget is a section. The section name is up to you (Mimo uses it to name the widget's text files), and the type goes in `Tipo`:

```ini
[kitchen]
Tipo=tasks
Titulo=Groceries
Tema=menta
X=1500
Y=80
```

Options every widget accepts:

| Option | What it does | Default |
|---|---|---|
| `Tipo` | The widget type (table below) | required |
| `X`, `Y` | Position on the screen, in pixels (points on the Mac), from the top left | next to the others |
| `Tema` | Theme for this widget only | the one in `[Geral]` |
| `Escala` | Size as a percentage, from 40 to 400 | `100` |
| `Opacidade` | Opacity as a percentage, from 10 to 100 | `100` |
| `Fundo`, `Superficie`, `Texto`, `Suave`, `Destaque` | Overrides one theme color for this widget only | from the theme |
| `Raio` | Corner radius, in pixels | from the theme |
| `Fonte` | Font for this widget only | the general one |
| `Sombra` | Shadow behind the text, good on themes without a panel | from the theme |
| `Fosco` | On the Mac, frosts the wallpaper behind the panel; shows best with a translucent `Fundo` | on in `vidro`, off in the others |

| `Tipo` | Also accepts | Widget |
|---|---|---|
| `relogio` | `clock` | Clock |
| `analogico` | `analog` | Analog clock |
| `calendario` | `calendar` | Calendar |
| `tarefas` | `tasks` | Tasks |
| `nota` | `note` | Note |
| `sistema` | `system` | System |
| `rede` | `network` | Network |
| `contagem` | `countdown` | Countdown |
| `frases` | `quotes` | Quotes |
| `atalhos` | `launcher` | Shortcuts |
| `foto` | `picture` | Photo |

### Clock

| Option | What it does | Default |
|---|---|---|
| `Estilo` | `empilhado` (hours on top, minutes below) or `linha` (one line) | `empilhado` |
| `Formato` | `24` or `12` | `24` |
| `Segundos` | Shows seconds (wakes up once a second) | `0` |
| `Data` | Shows the date below | `1` |

### Analog clock

| Option | What it does | Default |
|---|---|---|
| `Segundos` | Second hand | `0` |
| `Numeros` | Hour numbers on the face | `0` |

### Calendar

No options. The first day of the week and the month names follow the system.

### Tasks

| Option | What it does | Default |
|---|---|---|
| `Titulo` | Name of the list | `Tasks` (`Tarefas` in Portuguese) |
| `Largura` | Width in pixels, from 220 to 900 | `340` |

Tasks are stored in `<section>.tarefas.txt`, one per line: `0` or `1` (done), a TAB and the text.

On the widget: click **+** to add, the circle to complete, the text to edit and **×** to delete. Drag a task to reorder it. While editing, **Enter** saves, **Tab** moves to the next one and **Esc** cancels.

### Note

| Option | What it does | Default |
|---|---|---|
| `Titulo` | Title of the note | `Note` (`Nota` in Portuguese) |
| `Largura` | Width in pixels, from 200 to 900 | `300` |
| `Altura` | Minimum height; the note grows with the text | `150` |

The text is stored in `<section>.nota.txt`. While editing, **Ctrl+Enter** (or **⌘Enter** on the Mac) saves and **Esc** cancels.

### System

| Option | What it does | Default |
|---|---|---|
| `Itens` | Which bars to show, comma-separated: `cpu`, `memoria` (or `memory`, `ram`), `disco` (or `disk`), `bateria` (or `battery`) | all |
| `Disco` | Which drive to measure; on the Mac, a folder such as `/Volumes/Backup` | `C:` (`/` on the Mac) |
| `Intervalo` | Seconds between readings, from 1 to 60 | `2` |

The battery only shows up on computers that have one.

### Network

| Option | What it does | Default |
|---|---|---|
| `Intervalo` | Seconds between readings, from 1 to 60 | `1` |

Adds up every active network adapter.

### Countdown

| Option | What it does | Default |
|---|---|---|
| `Titulo` | Name of the event | `Vacation` (`Férias` in Portuguese) |
| `Data` | `2027-01-15` or `15/01/2027` (day/month/year) | none |
| `Hora` | `18:30`, to count hours and minutes on the last day | none |

Click the title or the date to change them.

### Quotes

| Option | What it does | Default |
|---|---|---|
| `Intervalo` | `0` changes once a day; a number changes every that many minutes; `-1` only changes on click | `0` |
| `Largura` | Width in pixels, from 200 to 900 | `340` |

Quotes are stored in `<section>.frases.txt`, one per line. To show the author, end the line with ` — Name`. Lines starting with `#` are ignored. Click the widget to see the next one.

### Shortcuts

| Option | What it does | Default |
|---|---|---|
| `Colunas` | Shortcuts per row, from 1 to 8 | `4` |
| `Atalho1` to `Atalho24` | `Name|target`: a program, folder, file or web address | none |

```ini
[work]
Tipo=launcher
Atalho1=Budget|C:\Users\Me\Documents\budget.xlsx
Atalho2=Downloads|C:\Users\Me\Downloads
Atalho3=Calendar|https://calendar.google.com
```

On the Mac, targets look like `/Applications/Safari.app` or `~/Downloads`.

You can also drag files and folders onto the widget, or use the right-click menu.

### Photo

| Option | What it does | Default |
|---|---|---|
| `Imagem` | Path to the photo (JPG, PNG, BMP, GIF, WebP, HEIC or TIFF) | none |
| `Largura` | Width in pixels | `260` |
| `Altura` | Height in pixels; `0` follows the photo's proportions | `0` |
| `Ajuste` | `preencher` (fill) crops to fill the frame; `conter` (contain) shows the whole photo | `preencher` |

Drag an image onto the frame to change it.

## Themes

The built-in themes are `rosa` (pink), `papel` (paper), `menta` (mint), `lavanda` (lavender), `noite` (night), `grafite` (graphite), `oceano` (ocean), `vidro` (glass) and `transparente` (transparent).

To create your own, add a `[tema:name]` section based on one of them and change only what you want:

```ini
[tema:peach]
Base=papel
Fundo=#FFE8D6F0
Superficie=#FFF6EE
Texto=#5B3A29
Suave=#A07D68
Destaque=#E07A3F
Raio=18
Fonte=Georgia

[Geral]
Tema=peach
```

The new theme shows up in the menus next to the built-in ones.

| Color | Where it shows |
|---|---|
| `Fundo` (background) | The widget panel |
| `Superficie` (surface) | Inner areas: fields, bar tracks, lines |
| `Texto` (text) | The main text |
| `Suave` (muted) | Secondary text, dates, captions |
| `Destaque` (accent) | Clock minutes, today's date, buttons, bars |

Colors accept `#RGB`, `#RRGGBB`, `#RRGGBBAA` (the last two digits are the opacity) or `r,g,b` and `r,g,b,a` from 0 to 255.

## Fonts

Mimo can use any font installed on the system. To use a font without installing it, put the `.ttf` or `.otf` files in a `fontes` folder next to `mimo.exe` (or `Mimo.app`) or `mimo.ini` and write the family name in `Fonte=`.

## Command line

| Option | What it does |
|---|---|
| `--dados <folder>` | Uses another data folder (you can keep several sets of widgets) |
| `--png <folder>` | Saves each widget as a PNG image and quits, without showing anything |
| `--esperar <seconds>` | With `--png`, waits before saving so the monitors can collect samples |

`--data` and `--wait` work too. On the Mac, the program is `Mimo.app/Contents/MacOS/mimo`.
