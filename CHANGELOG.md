# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project uses [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- macOS version (13 or later, Apple silicon and Intel) with the same widgets, themes and
  `mimo.ini`: menu bar icon, open at login, drag and drop, portable mode and the
  `--dados`, `--png` and `--esperar` options. Built with `build-mac.sh`.
  Widgets pause while other windows cover them.
- `Fosco` option: frosted glass behind the panel on macOS, on by default in the `vidro` theme.

## [1.0.1] - 2026-12-03

### Added
- Copyright and project link in the executable's version information and an author
  line at the top of the default `mimo.ini`.
- English README (now the default) and English configuration guide, next to the
  Portuguese versions, with requirements, uninstall steps and an FAQ.
- Contributing guide, changelog, and issue and pull request templates.

### Changed
- The build workflow installs Zig from ziglang.org with a checksum check and uses
  `actions/checkout@v7` and `actions/upload-artifact@v7` (Node.js 24).
- Release notes are taken from this changelog, and re-running a release updates its
  files instead of failing.

## [1.0.0] - 2026-12-03

First public release.

### Added
- Eleven widgets: clock, analog clock, calendar, tasks, note, system monitor,
  network monitor, countdown, quotes, shortcuts and photo frame.
- Nine built-in themes, custom themes, per-widget size, opacity and colors, and custom fonts.
- Tray icon to add, duplicate and remove widgets, change every theme at once and
  start with Windows.
- Settings in a commented `mimo.ini` that reloads automatically when edited, and a
  portable mode.
- Interface in Portuguese and English, following the Windows language.
- `--dados`, `--png` and `--esperar` command-line options for rendering widgets to images.
- Low resource use: redraws only on change, pauses while the screen is off and runs in
  Windows efficiency mode.

[Unreleased]: https://github.com/emillybudri/mimo/compare/v1.0.1...HEAD
[1.0.1]: https://github.com/emillybudri/mimo/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/emillybudri/mimo/releases/tag/v1.0.0
