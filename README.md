<p align="center"><img src="Resources/faderhaus-icon-256.png" width="128" alt="Faderhaus logo"></p>

# Faderhaus

**[Download Faderhaus for Windows](https://github.com/Faderhaus-vst/faderhaus/releases/latest/download/Faderhaus.exe)** —
start it once and it installs itself to `%LOCALAPPDATA%\Programs\Faderhaus` with a Start menu entry
(no admin rights; "Run without installing" keeps it portable). Uninstall via Windows *Apps & Features*.

**[Download Faderhaus for Linux](https://github.com/Faderhaus-vst/faderhaus/releases/latest/download/Faderhaus-Linux.tar.gz)** (64-bit, glibc 2.35 or newer:
Ubuntu 22.04, Debian 12, Fedora 36 and later) — unpack it and start `Faderhaus`; it installs itself to
`~/.local/opt/Faderhaus` with a start menu entry, no root needed.

**[Download Faderhaus for macOS (Beta)](https://github.com/Faderhaus-vst/faderhaus/releases/latest/download/Faderhaus-Mac.zip)** (macOS 11 or newer,
Apple silicon and Intel) — unpack it and open `Faderhaus`. See [macOS (Beta)](#macos-beta) for the first start.

Portable versions keep their settings in the folder next to the program:
[Windows](https://github.com/Faderhaus-vst/faderhaus/releases/latest/download/Faderhaus-Windows-Portable.zip) ·
[Linux](https://github.com/Faderhaus-vst/faderhaus/releases/latest/download/Faderhaus-Linux-Portable.tar.gz)

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/Z6C22C3YPM)

The app for every Faderhaus plugin and app: shows the installed and latest version, installs, updates,
uninstalls, and launches apps and standalone versions. Everything is free and open source.

Every product has its own repo in the [`Faderhaus-vst`](https://github.com/Faderhaus-vst) organization
(the FH plugins as `fh-…`, plus `vocal-chain`, `audio-splitter`, `microwave`, `shufflefx`, `critter-band`).
The app itself lives here, in `Faderhaus-vst/faderhaus`: source code (AGPLv3), releases and the data the app reads
(`catalog.json`, `versions.json`, `news.json`, `previews/`).

It installs without admin rights wherever possible:

- VST3 plugins to `C:\Program Files\Common Files\VST3\Faderhaus` (scanned by every DAW; the folder can be changed in the settings)
- Apps/standalones to `%LOCALAPPDATA%\Programs\<Name>\`
- On Linux: plugins to `~/.vst3/Faderhaus`, apps to `~/.local/opt/<Name>`, settings in `~/.config/Faderhaus`

Existing installations are detected; the version is read directly from the files.

- On macOS: plugins to `~/Library/Audio/Plug-Ins/VST3/Faderhaus`, Audio Units to `~/Library/Audio/Plug-Ins/Components`, apps to `/Applications` or `~/Applications`,
  settings in `~/Library/Application Support/Faderhaus`

## Preset Packs and Sound Map

- **Preset Packs** shows the presets of your instruments: add an instrument with its name and preset folder, drop in presets, folders or
  ZIP files, and the app sorts them into Bass, Keys, Pads and more. Supported are FH presets (`.pbpreset`), Serum 2, Vital and `.vstpreset`
  for listening; other formats are sorted and can be dragged into the plugin. Existing files stay where they are.
- The picture of an instrument can be your own, or the app opens the VST3 briefly in the background and takes one.
- **Sound Map** puts all sounds from Sample Packs and all presets on one map, similar ones next to each other. Click to listen, drag into your DAW.
- To play presets the app loads the VST3 in a separate process, so a plugin crash does not affect the app.

## macOS (Beta)

The Mac versions are new and have only been tested automatically on Apple silicon and Intel Macs, not yet in a DAW.
Please report problems in the [issues](https://github.com/Faderhaus-vst/faderhaus/issues).

- **First start:** the app is not notarized by Apple, so macOS blocks it once. Open it, close the message, then go to
  *System Settings › Privacy & Security* and click *Open Anyway*. The same applies to every file you download in the browser;
  what the Faderhaus app installs should open without this step.
- **VST3 and Audio Units:** since version 2.2.3 the app installs both. Logic Pro and GarageBand use the Audio Units, other DAWs
  usually the VST3 plugins. Settings › *Plugin formats* turns either one off. The Audio Units pass Apple's validation tool, but have
  not been tested in Logic Pro or GarageBand yet. FH Master is VST3 only for now.
- **Plugins with MIDI input** (such as FH Tune and FH Vocoder) appear twice in Logic Pro: as a normal effect, and as *(MIDI)* under
  *AU MIDI-controlled Effects* in the instrument slot, with the audio coming in through the side chain.
- **Vocal Chain and Audio Splitter** need the free virtual audio device
  [BlackHole](https://existential.audio/blackhole/) (16 channels for Vocal Chain, 2 channels for Audio Splitter).
- Source and build scripts of the Mac versions: [`Faderhaus-vst/mac-build`](https://github.com/Faderhaus-vst/mac-build).

*Deutsch:* Die Mac-Versionen sind neu und bisher nur automatisch getestet, noch nicht in einer DAW. Beim ersten Start blockiert macOS
die App einmal: öffnen, Meldung schließen, dann unter *Systemeinstellungen › Datenschutz & Sicherheit* auf *Dennoch öffnen* klicken.
Ab Version 2.2.3 installiert die App die Plugins als VST3 und als Audio Unit für Logic Pro und GarageBand (FH Master vorerst nur als VST3).
Die Audio Units bestehen Apples Prüfprogramm, sind aber noch nicht in Logic Pro oder GarageBand getestet. Vocal Chain und Audio Splitter brauchen das kostenlose
[BlackHole](https://existential.audio/blackhole/) (16 Kanäle für Vocal Chain, 2 Kanäle für Audio Splitter).

## Catalog, versions, downloads

The app needs **no token and no account**: it reads `catalog.json`, `versions.json` and `news.json` as
raw files from `Faderhaus-vst/faderhaus` and downloads release files directly from GitHub. There are no other servers
and no telemetry. This is controlled by the CMake option `FADERHAUS_PUBLIC_SOURCE` (default `ON`); details in
[`docs/go-live.md`](docs/go-live.md) (German). After every release: `tools/update-index.ps1`.

## Language

Faderhaus is available in English and German. The default is "Like Windows": German Windows → German, otherwise English.
Under *Language* in the settings it can be fixed to English or German; the switch takes effect immediately
(the window content is rebuilt; if an installation is running, afterwards).

- Texts live in the source as `L ("Deutsch", "English")` (`Source/Lang.h`).
- Catalog: `name_en` / `description_en` next to `name` / `description` (if missing, the German text is used).
  Products keep referring to categories by their German name or their `key`.
- *Plugin language* writes `%APPDATA%\Faderhaus\settings.json` with `{"pluginLanguage": "en" | "de"}`;
  all FH plugins read this file (if it is missing, English applies).
- Testing without changing the system: `--syslang de|en` (pretends Windows is set that way), `--lang system|en|de`
  (this launch only), for snapshots `--switchlang en` (switches without restart after 6 s).
  Self-test: `Faderhaus.exe --langtest <folder>` → `<folder>\langtest.txt`.

## Adding new plugins

The product list is [`catalog.json`](catalog.json) in this repo. The app loads it on every start,
so a new plugin needs **no new app version**, only an entry in `catalog.json`
(pushed to `main`). The built-in copy is only a fallback.

For the app to install a plugin, its release must contain these files:

| Part | Release file | Contents |
|---|---|---|
| `vst3` | `<Name>.vst3.zip` | the bundle `<Name>.vst3/` |
| `standalone` | `<Name>-Standalone.zip` | `<Name>.exe` |
| `app` | `<Name>.exe` or a `.zip` containing the `.exe` | |

The Linux files sit in the same release with `-Linux` before the ending: `<Name>-Linux.vst3.zip`,
`<Name>-Standalone-Linux.zip` and `<Name>-Linux.zip` for apps. Without them the app shows "Not on Linux yet".
The macOS files follow the same rule with `-Mac`: `<Name>-Mac.vst3.zip`, `<Name>-Standalone-Mac.zip` and `<Name>-Mac.zip`.
The Audio Unit is `<Name>-Mac.component.zip` with the bundle `<Name>.component/`; a release without it is offered as VST3 only.

## Updates

- Products: the card shows "Update"; at the top there is "Update all" when several are pending.
  If a plugin is currently loaded in a host, the app stops with a notice instead of installing halfway.
- The app itself: notice at the top → *Update* → downloads, replaces the .exe and restarts
  (release asset `Faderhaus.exe`).
- Checked on start, every 6 hours and via the circular arrow.

## Building

```bash
git clone --recurse-submodules https://github.com/Faderhaus-vst/faderhaus.git
```

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

```bash
cmake --build build --config Release
```

Linux: see [`linux/README.md`](linux/README.md).

Installation self-test (offline, installs into a test folder):
`Faderhaus.exe --selftest --out <folder> --vst3 <X.vst3.zip> --standalone <X-Standalone.zip> --app <App.exe> [--hummingbird <CritterBand-Standalone.zip>]`
Programs (standalone/app as zip): everything next to the `.exe` in the zip (DLLs, `.pri`) goes into the program folder
and is removed on uninstall (e.g. Critter Band with `Windows.Devices.Midi2.dll`).

## Support / Unterstützen

Faderhaus is and will stay free and open source. If you like it, you can support it on
**[Ko-fi](https://ko-fi.com/faderhaus)**. Support is voluntary and unlocks nothing: no features, no early access,
no priority support; everything stays the same for everyone. In the app: the *Donate* button at the top and
Settings › Faderhaus › *Support the project*, plain links that open Ko-fi in your browser, with no tracking.
At most every two weeks a small, dismissible note asks once; it can be turned off in the settings.
Details: [docs/support.md](docs/support.md).

*Deutsch:* Faderhaus ist und bleibt kostenlos und Open Source. Wer mag, kann es auf
**[Ko-fi](https://ko-fi.com/faderhaus)** unterstützen. Das ist freiwillig und schaltet nichts frei: keine Funktionen,
kein früherer Zugang, kein bevorzugter Support. In der App: der Knopf *Spenden* oben und Einstellungen › Faderhaus ›
*Projekt unterstützen*, einfache Links, die Ko-fi im Browser öffnen, ohne Tracking. Höchstens alle zwei Wochen fragt
ein kleiner Hinweis einmal nach; er lässt sich in den Einstellungen abschalten.

## License

Own code: GNU AGPLv3. Built with JUCE (AGPLv3) and the VST3 SDK (MIT); font Source Sans 3 (SIL Open Font
License 1.1). The full list is in the app under Settings › Licenses. VST is a trademark of
Steinberg Media Technologies GmbH.

---

**Deutsch:** Faderhaus ist eine kostenlose Open-Source-App für Windows, Linux und macOS (Beta), die alle Faderhaus-Plugins und -Apps mit einem
Klick installiert, aktualisiert und ordnet. Download über die [Releases](https://github.com/Faderhaus-vst/faderhaus/releases).
Dieses Repository enthält den Quellcode der App (AGPLv3), die Releases und die Daten, die sie liest.
