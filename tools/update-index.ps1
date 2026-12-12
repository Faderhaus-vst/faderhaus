<#
    Versions-Index fuer Faderhaus (oeffentlicher Modus, ohne Token) neu schreiben: versions.json im oeffentlichen
    Daten-Repo Faderhaus-vst/faderhaus (lokaler Clone, Standard ..\fhpro\faderhaus-pub neben dem Launcher-Ordner). Seit 09.12.2026 liegt dort nur
    noch Download und Daten (README, catalog.json, versions.json, news.json, previews/); der Code bleibt privat.
    Gibt es den Clone nicht, wird wie frueher der Ordner dieses Repos benutzt.

    Faderhaus liest diese Datei ueber raw.githubusercontent.com statt ~80 API-Abfragen pro Start.
    Nach JEDEM lokalen Release (Plugin, App oder Faderhaus selbst) laufen lassen:

        .\tools\update-index.ps1 -Id pb-eq -NotesDe "Neue Filterkurven" -NotesEn "New filter curves" -Commit -Push

    Alle Produkte neu einlesen (z.B. beim Go-live):

        .\tools\update-index.ps1 -Commit

    Parameter
      -Id        nur diese Produkte neu einlesen (Standard: alle aus catalog.json + "faderhaus")
      -NotesDe   Notiz Deutsch  (nur zusammen mit genau einer -Id; bleibt, solange die Version gleich ist)
      -NotesEn   Notiz Englisch
                 Ohne diese Parameter kommen die Notizen aus dem Release-Text: englischer Teil, dann eine Zeile
                 "**Deutsch:** ..." (bis zum Ende) -> notes_en / notes. Ohne deutschen Teil bekommt notes den
                 englischen Text. Eine Titelzeile mit der Version am Anfang faellt weg (wie GitHub::splitNotes in der App).
      -Commit    versions.json committen (im Daten-Repo als Autor "Faderhaus <dev@faderhaus.invalid>")
      -Push      danach pushen (erst dann sehen es die installierten Faderhauss)
      -DataRepo  Ordner des Daten-Repos (Standard ..\fhpro\faderhaus-pub neben dem Launcher-Ordner)

    Braucht die GitHub-CLI (gh), angemeldet. Liest nur Releases (gh release view), aendert dort nichts.
#>
param(
    [string[]]$Id = @(),
    [string]$NotesDe = "",
    [string]$NotesEn = "",
    [switch]$Commit,
    [switch]$Push,
    [string]$DataRepo = (Join-Path $PSScriptRoot "..\..\fhpro\faderhaus-pub")
)

$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$org = "Faderhaus-vst"
# Daten (catalog.json, versions.json) im oeffentlichen Daten-Repo; ohne Clone wie frueher hier im Repo
$data = if ($DataRepo -and (Test-Path (Join-Path $DataRepo "catalog.json"))) { $DataRepo } else { $root }
Write-Host "Daten-Repo: $data"
$indexFile = Join-Path $data "versions.json"

if (($NotesDe -or $NotesEn) -and $Id.Count -ne 1) { throw "-NotesDe/-NotesEn gehen nur mit genau einer -Id." }
if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { throw "GitHub-CLI 'gh' nicht gefunden." }

# Produkte: id -> Repo (catalog.json "repo"), dazu Faderhaus selbst
$catalog = Get-Content (Join-Path $data "catalog.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$repos = [ordered]@{ "faderhaus" = "$org/faderhaus" }
foreach ($p in $catalog.products) { if (-not $p.comingSoon) { $repos[$p.id] = $p.repo } }   # "bald verfuegbar": noch kein Release

# Bestehenden Index laden (Eintraege, die nicht neu eingelesen werden, bleiben)
$entries = @{}
if (Test-Path $indexFile)
{
    $old = Get-Content $indexFile -Raw -Encoding UTF8 | ConvertFrom-Json
    foreach ($e in $old.products) { $entries[$e.id] = $e }
}

$targets = if ($Id.Count -gt 0) { $Id } else { @($repos.Keys) }

function Get-Tidy([string[]]$lines, [string]$version)
{
    $l = @($lines | ForEach-Object { $_.Trim() } | Where-Object { $_ })
    if ($l.Count -gt 0 -and $version)
    {
        $first = $l[0]
        $isTitle = $first.Length -le 80 -and -not $first.StartsWith('-') -and -not $first.StartsWith('*') -and
                   ($first -match ('(^|[^\w.])[vV]?' +[regex]::Escape($version) + '($|[^\w.])'))
        if ($isTitle) { $l = @($l | Select-Object -Skip 1) }
    }
    return ($l -join "`n").Trim()
}

# Release-Text -> @{ en; de } (Englisch, dann "**Deutsch:** ...")
function Split-Notes([string]$body, [string]$version)
{
    $en = New-Object System.Collections.Generic.List[string]
    $de = New-Object System.Collections.Generic.List[string]
    $german = $false
    foreach ($line in ("$body" -split "`r?`n"))
    {
        if (-not $german -and $line.TrimStart().StartsWith('**Deutsch:**'))
        {
            $german = $true
            $line = $line.TrimStart().Substring('**Deutsch:**'.Length).Trim()
            if (-not $line) { continue }
        }
        if ($german) { $de.Add($line) } else { $en.Add($line) }
    }
    $enText = Get-Tidy $en.ToArray() $version
    $deText = if ($german) { Get-Tidy $de.ToArray() $version } else { $enText }
    if (-not $deText) { $deText = $enText }
    return @{ en = $enText; de = $deText }
}

foreach ($productId in $targets)
{
    if (-not $repos.Contains($productId)) { throw "Unbekannte id '$productId' (nicht in catalog.json)." }
    $repo = $repos[$productId]
    if (-not $repo.StartsWith("$org/")) { Write-Warning "$productId zeigt auf $repo, nicht auf $org - uebersprungen."; continue }

    $json = & gh release view --repo $repo --json tagName,publishedAt,url,body,assets 2>$null
    if ($LASTEXITCODE -ne 0 -or -not $json)
    {
        Write-Host ("  {0,-24} kein Release" -f $productId) -ForegroundColor DarkGray
        continue
    }

    $rel = ($json -join "`n") | ConvertFrom-Json
    $version = $rel.tagName.TrimStart('v', 'V')
    $prev = $entries[$productId]

    $de = ""; $en = ""; $manual = $false
    if ($NotesDe -or $NotesEn) { $de = $NotesDe; $en = $NotesEn; $manual = $true }
    elseif ($prev -and $prev.version -eq $version -and $prev.notes_manual) { $de = "$($prev.notes)"; $en = "$($prev.notes_en)"; $manual = $true }
    else { $split = Split-Notes $rel.body $version; $de = $split.de; $en = $split.en }

    $assets = @($rel.assets | Where-Object { $_.url -like "https://github.com/*" } | ForEach-Object {
        [ordered]@{ name = $_.name; size = [int64]$_.size; url = $_.url }
    })

    $entry = [ordered]@{
        id      = $productId
        repo    = $repo
        version = $version
        tag     = $rel.tagName
        date    = ([datetime]$rel.publishedAt).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
        url     = $rel.url
        notes   = $de
    }
    if ($en) { $entry.notes_en = $en }
    if ($manual) { $entry.notes_manual = $true }
    $entry.assets = $assets

    $entries[$productId] = [pscustomobject]$entry
    Write-Host ("  {0,-24} {1,-10} {2} Datei(en)" -f $productId, $version, $assets.Count)
}

# Schreiben: sortiert, UTF-8 ohne BOM
$sorted = @($entries.Keys | Sort-Object | ForEach-Object { $entries[$_] })
$index = [ordered]@{
    format    = 1
    generated = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
    products  = $sorted
}
$text = $index | ConvertTo-Json -Depth 8
[IO.File]::WriteAllText($indexFile, $text + "`n", (New-Object Text.UTF8Encoding $false))
Write-Host "versions.json: $($sorted.Count) Eintraege."

# Pruefen, falls Faderhaus gebaut ist: findet jedes Produkt seine Dateien?
$exe = Join-Path $root "build\PluginLauncher_artefacts\Release\Faderhaus.exe"
if (Test-Path $exe)
{
    $out = Join-Path $env:TEMP "faderhaus-sourcetest"
    $p = Start-Process $exe -ArgumentList "--sourcetest `"$out`" `"$indexFile`"" -Wait -PassThru
    Get-Content (Join-Path $out "sourcetest.txt") | Select-String "FAIL|-- " | ForEach-Object { Write-Host "  $_" }
    if ($p.ExitCode -ne 0) { throw "Pruefung fehlgeschlagen - siehe $out\sourcetest.txt. Nicht committet." }
}

if ($Commit -or $Push)
{
    Push-Location $data
    $env:GIT_AUTHOR_NAME = "Faderhaus"; $env:GIT_AUTHOR_EMAIL = "dev@faderhaus.invalid"
    $env:GIT_COMMITTER_NAME = "Faderhaus"; $env:GIT_COMMITTER_EMAIL = "dev@faderhaus.invalid"
    try
    {
        $ErrorActionPreference = "Continue"   # Git-Warnungen auf stderr (z.B. LF/CRLF) sind kein Fehler - Erfolg ueber den Exit-Code
        git add versions.json
        git diff --cached --quiet -- versions.json
        if ($LASTEXITCODE -ne 0)
        {
            $what = if ($Id.Count -gt 0) { $Id -join ", " } else { "alle" }
            git commit -m "versions.json: $what" -- versions.json
            if ($LASTEXITCODE -ne 0) { throw "git commit fehlgeschlagen." }
        }
        else { Write-Host "versions.json unveraendert." }

        if ($Push)
        {
            git push origin HEAD
            if ($LASTEXITCODE -ne 0) { throw "git push fehlgeschlagen." }
        }
    }
    finally { Pop-Location }
}
