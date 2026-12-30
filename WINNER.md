# Winner CLIENT

A Minecraft Bedrock (Windows 10/11) client by Luciano, built as a GPL-3.0
derivative of [Latite Client](https://github.com/LatiteClient/Latite).
Latite's modules, plugin system and behaviour are kept as they are; Winner
CLIENT is the design layer on top of them.

## Design

Adapted from the Winner CLIENT HUD redesign showcase: near-black navy
surfaces (`#0B0F14`), rounded dark panels and cards (`#161C24` / `#1B222B`),
hairline borders, white text with muted gray secondary text, pill tabs and
toggles, and an icy sky-blue primary accent (`#8ED8F8`) with dark labels.
The tokens live in `src/client/render/WinnerTheme.h` and are applied across
the modules menu, client/module settings, color picker, HUD editor, and the
HUD modules (text modules, keystrokes, chat, compass, tab list, WAILA,
indicators). User-customised module colors still win where a module exposes
them; the design sets the defaults.

## Build

Online (no tools on your PC): push this folder, including `.github`, to a
GitHub repository, open **Actions**, run **Build Winner CLIENT**, and
download the **Winner-DLL** artifact (`Winner.dll`).

On your PC: install Visual Studio 2026 (Desktop development with C++) and
MinGW-w64 on PATH, then double-click `BUILD.bat`.

## Inject

Use any Bedrock injector, or the Winner launcher: it downloads the DLL,
launches Minecraft and injects it. Press **M** in game for the menu.

## License

GPL-3.0, see `LICENSE`. Based on Latite Client; all upstream credits and
the plugin API are retained.
