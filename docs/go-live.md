# Go-live: Faderhaus ohne Token aus `Faderhaus-vst`

> Stand 05.12.2026: Die Marke heißt **Faderhaus** (früherer Name im Code nur noch für den Umzug), die Org **Faderhaus-vst**,
> die Plugins **FH …** (vorher PB …). Das Repo der App heißt `Faderhaus-vst/faderhaus`.
> Produkt-ids im Katalog bleiben (`pb-gain` …), damit Bibliothek und Installationsstand erhalten bleiben;
> die Repos der neu gebauten Plugins heißen `fh-…`.

Bis zum Go-live lief Faderhaus aus alten privaten Repos (GitHub-API mit Token). Ein privater Build braucht dafür
`-DFADERHAUS_PRIVATE_REPO=<owner>/<repo>`; der Name steht bewusst nicht im Code.
Ab dem Go-live holt Faderhaus alles **ohne Token und ohne API** aus der Organisation
[`Faderhaus-vst`](https://github.com/Faderhaus-vst).

## Der Schalter

Eine Stelle: die CMake-Option `FADERHAUS_PUBLIC_SOURCE` in [`CMakeLists.txt`](../CMakeLists.txt).

| | `OFF` (jetzt) | `ON` (Go-live) |
|---|---|---|
| Katalog | API: `<altes App-Repo>/catalog.json` | raw: `Faderhaus-vst/faderhaus/main/catalog.json` |
| Produkt-Repo | `privateRepo` aus dem Katalog, sonst `repo` | `repo` (`Faderhaus-vst/<id>`) |
| Versionen | API `releases/latest` je Repo | eine Datei: `versions.json` |
| Downloads | API mit Token | `github.com/.../releases/download/...` |
| Neuigkeiten | Releases + Pushes (API) | Releases aus `versions.json` + `news.json` |
| Token | Einstellungen, Banner, Hilfe | gibt es nicht; ein gespeicherter wird gelöscht |
| Leiste unten | „GitHub verbunden“ | „Updates aktiv“ / „Offline – keine Updates“ |
| Selbst-Update | altes privates App-Repo | `Faderhaus-vst/faderhaus` (Eintrag `faderhaus` in `versions.json`) |

Umschalten: in `CMakeLists.txt` `OFF` → `ON`, neu konfigurieren und bauen:

```powershell
cmake -S . -B build -DFADERHAUS_PUBLIC_SOURCE=ON
```

Zum Ausprobieren ohne Umbauen (nur ein Start): `Faderhaus.exe --source public` bzw. `--source private`.
Seitenbilder mit Testdateien: `--source public --catalog catalog.json --index versions.json --news news.json --snapshot bild.png`.
Selbsttest ohne Netz: `Faderhaus.exe --sourcetest <ordner> [versions.json]` → `<ordner>\sourcetest.txt`.

## Dateien in `Faderhaus-vst/faderhaus` (Branch `main`)

- `catalog.json` – Produkte; `repo` = `Faderhaus-vst/<id>`. `privateRepo` braucht nur die Übergangszeit und kann danach weg.
- `versions.json` – erzeugt von [`tools/update-index.ps1`](../tools/update-index.ps1), nie von Hand.
- `news.json` – von Hand, optional (`date`, `title`/`title_en`, `text`/`text_en`, optional `product`, `url` nur https).
- `previews/<id>.png` – Vorschaubilder (werden höchstens einmal pro Woche neu geladen, Logos genauso aus dem Produkt-Repo).

Rohdateien kommen über `raw.githubusercontent.com` (CDN, einige Minuten Verzögerung nach einem Push) und zählen
nicht zum API-Limit von 60 Abfragen pro Stunde. Pro Start: 3 Dateien statt ~3 × 80 API-Abfragen.

## Nach jedem Release

```powershell
.\tools\update-index.ps1 -Id pb-eq -NotesDe "Neue Filterkurven" -NotesEn "New filter curves" -Commit -Push
```

Liest das neueste Release per `gh`, schreibt `versions.json`, prüft mit `Faderhaus.exe --sourcetest`, ob jedes
Produkt seine Release-Dateien findet (bricht sonst ohne Commit ab), committet und pusht.
Ohne Notizen: alte Notiz bei gleicher Version, sonst die erste Zeile des Release-Texts.

## Go-live Schritt für Schritt

1. Hörtest fertig, OK vom Besitzer.
2. `CMakeLists.txt`: `FADERHAUS_PUBLIC_SOURCE` auf `ON`, `VERSION` hoch (z.B. 2.1.0), bauen, Tests grün.
3. In `Faderhaus-vst/faderhaus` Release `vX.Y.Z` mit **`Faderhaus.exe`** (Download und Selbst-Update suchen genau diesen Namen).
4. `.\tools\update-index.ps1 -Commit` (alle Produkte), dazu `catalog.json`, `news.json`, `previews/` auf `main` von `Faderhaus-vst/faderhaus`.
5. Org-Repos öffentlich schalten. Prüfen: `https://raw.githubusercontent.com/Faderhaus-vst/faderhaus/main/versions.json` lädt im privaten Browserfenster.

## Selbst-Update

Faderhaus liest seine eigene Version aus `versions.json` (Eintrag `faderhaus`) und lädt bei „Aktualisieren“ das Asset
`Faderhaus.exe` aus dem Release (seit 2.1.2; bis 2.1.1 hieß es `PluginLauncher.exe`). Es gibt keine Brücke mehr über
das alte private App-Repo; ältere Installationen gibt es nicht.

## Umbenennung PB → FH (beim Installieren)

- Neues Bundle `FH <Name>.vst3` nach `Common Files\VST3\Faderhaus`.
- `catalog.json` → `vst3.oldBundles`: frühere Namen (`PB Gain.vst3`, `Noise Gate.vst3`, `Vocal Compressor.vst3` …).
  Liegen sie im VST3-Ordner, im früheren VST3-Unterordner oder in `Programs\Common\VST3`, gilt das Produkt als installiert
  (Update wird angeboten). Beim Installieren/Deinstallieren werden sie entfernt, ein leerer früherer Unterordner mit.
- FL Studio: unsere alten `.fst`-Kopien, die noch auf ein früheres Bundle zeigen, werden beim Einsortieren entfernt.
- Sprache der Plugins: `%APPDATA%\Faderhaus\settings.json`; die alte Datei unter dem früheren Namen wird einmal
  übernommen und, solange es sie gibt, mitgeschrieben (für noch nicht aktualisierte Plugins).
- Installierte App: Eine Installation unter einem früheren Namen zieht beim ersten Start nach `Programs\Faderhaus\Faderhaus.exe` um.
