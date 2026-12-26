# Contributing

Thank you for helping make Mimo nicer. Issues and pull requests are welcome in
English or Portuguese.

## Repository layout

```
src/                      the app (C++17, Win32, Direct2D, DirectWrite)
├─ main.cpp               windows, menus, tray, positions and settings reload
├─ app.h                  shared types: Widget, Canvas, Theme, Ini
├─ canvas.cpp · theme.cpp drawing, fonts and themes
├─ editor.cpp · util.cpp  in-place editing, text, dates, files and the .ini reader
├─ widgets/               one file per widget, shared by Windows and macOS
└─ mac/                   the macOS app (AppKit, Core Graphics, Core Text); win.h has the Windows names the widgets use
res/                      icon (mimo.ico) and version information (mimo.rc, Info.plist)
docs/                     configuration guide (EN and PT) and screenshots
exemplos/vitrine.ini      the settings used for the README screenshots
tools/                    medir.ps1 (measurements), vitrine.py (showcase), icone.py (icon)
.github/workflows/        build, check and release
```

## Good first contributions

- **A theme**: add it to `src/theme.cpp`, then list it in both configuration guides
  (`docs/CONFIGURATION.md` and `docs/CONFIGURACAO.md`).
- **A widget option**: read it in the widget's `Load()`, offer it in its menu when it
  makes sense, and document it in both guides.
- **A new widget**: a class that inherits from `Widget`, implements `Size()` and `Draw()`
  and is added to the list in `src/widgets.cpp`, with a Portuguese and an English name.
- **Translations and docs**: every user-facing string goes through `T(L"português", L"English")`,
  and the READMEs and guides exist in both languages.

## Ground rules

1. **Stay light.** No new dependencies, no background threads that spin, no network access.
   Widgets only wake up when their content changes. Check with `tools\medir.ps1` when in doubt.
2. **Both languages.** Every menu item, default title and message has a Portuguese and an
   English text; every documentation change goes to both versions.
3. **Settings stay compatible.** Existing `mimo.ini` keys keep working; add aliases instead of
   renaming keys.
4. **Keep the notices.** The header line of each source file, the first line of the default
   `mimo.ini` and the copyright in `res/mimo.rc` stay, as the [MIT License](LICENSE) requires.

## Build and check

You need [Zig](https://ziglang.org/download/) 0.17 (`winget install zig.zig`).

```
.\build.cmd
mkdir teste
copy exemplos\vitrine.ini teste\mimo.ini
dist\mimo.exe --dados teste --png teste\png --esperar 3
```

The last command renders every widget of `exemplos\vitrine.ini` to PNG files in `teste\png`
and quits, without showing anything (the CI runs the same check with the default widgets).
On the Mac, build with `sh build-mac.sh` and run `dist/Mimo.app/Contents/MacOS/mimo` with the same options.
Menus and windows live in both `src/main.cpp` and `src/mac/main.mm`: a new entry goes in the two. If you only
have one of the systems, say so in the pull request; the CI builds both.

If you changed something visual, attach before and after images to the pull request.
To regenerate the README showcase, use `python tools\vitrine.py teste\png docs\capturas\vitrine.png`
(needs Pillow). The `teste` folder is ignored by git.

## Commit messages

Use [Conventional Commits](https://www.conventionalcommits.org), in English:

```
feat: add a moon phase widget
fix: keep the calendar on today after waking from sleep
docs: document the Sombra option
ci: update the release workflow
chore: regenerate the screenshots
```

Common types: `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`.
Add a line to [CHANGELOG.md](CHANGELOG.md) under *Unreleased* for anything users notice.

## Releases

1. Move the *Unreleased* entries in `CHANGELOG.md` to a new version section.
2. Update the version in `res/mimo.rc` (`FILEVERSION`, `PRODUCTVERSION` and both strings); the macOS build reads it from there.
3. Commit, then tag `vX.Y.Z` and push the tag. The workflow builds `mimo.exe` and `Mimo.app`, checks them and
   publishes the release with the notes from the changelog.

## Code of conduct

Be kind, assume good intent, and keep feedback about the work. Harassment of any
kind is not tolerated. Report problems to the maintainer through a private
GitHub message or a [security advisory](https://github.com/emillybudri/mimo/security/advisories/new).
