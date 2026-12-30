# Winner. Client — Launcher

The desktop launcher for **Winner. Client**, a Minecraft Bedrock (Windows 10/11) client.
Dark-glass UI, server rail, and one big **Launch** button that does everything for you.

## How Launch works

Clicking **Launch** in the app:

1. **Downloads the Winner. DLL** from the
   [Winner-Client nightly release](https://github.com/ImNotLuciano/Winner-Client/releases/tag/nightly)
   into the app's data folder. It's cached, and a quick version check (ETag) means
   repeat launches don't re-download unless there's a newer build. If you're offline
   and a DLL is already cached, that copy is used.
2. **Starts Minecraft** if it isn't already running (via the installed
   `Microsoft.MinecraftUWP` app, with the `minecraft://` protocol as fallback),
   then waits up to 60 seconds for the game process.
3. **Loads the DLL into Minecraft** using the bundled `injector.exe` helper
   (plain `LoadLibrary` injection — no anti-cheat bypass tricks).
4. Reports each step in the launcher UI: downloading → launching → waiting →
   injecting → done, or a plain-language error if something fails.

In a plain browser (no Electron), the same UI falls back to the simulated
prototype flow, so the interface can be previewed anywhere.

## Building

Requirements: Node.js 20+, and on Windows the Visual Studio C++ tools (`cl.exe`)
to compile the injector.

```powershell
npm install
npm run build:injector   # compiles injector\injector.cpp -> build\injector.exe
npm start                # run the launcher in dev mode
npm run dist             # build the NSIS installer into dist\
```

CI: `.github/workflows/build-launcher.yml` builds the installer on
`windows-latest` (manual dispatch, or push a `launcher-v*` tag to also attach
the installer to a GitHub release).

## Notes

- **Antivirus:** DLL injection is exactly the kind of thing antivirus software
  flags. Only use builds from this project's own releases, and if your antivirus
  blocks the injector, allow Winner. Client rather than turning protection off.
- **Server rules:** some servers restrict clients or certain modules. Check the
  rules of the server you play on; use at your own risk.
- **Game updates** can break the DLL until it's updated for the new Minecraft build.

## Credits & license

The in-game DLL is **Winner. Client**, a fork of
[Latite Client](https://github.com/LatiteClient/Latite), licensed under
**GPL-3.0**; the launcher downloads it from the Winner-Client releases rather
than bundling a copy. All original credits remain with the Latite team and
contributors. This launcher is likewise GPL-3.0.

Winner. Client is not affiliated with Mojang or Microsoft.
