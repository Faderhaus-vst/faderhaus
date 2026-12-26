<#
    Neue Faderhaus-Version bauen und (mit -Publish) veroeffentlichen.

        .\release.ps1 2.1.4 -NotesFile notes.md              # nur bauen + testen, nichts geht raus
        .\release.ps1 2.1.4 -NotesFile notes.md -Publish     # danach veroeffentlichen

    Gearbeitet wird im privaten Repo (origin). Der Code ist oeffentlich unter AGPLv3 im Repo Faderhaus-vst/faderhaus,
    dort liegen auch Download und Daten (README, catalog.json, versions.json, news.json, previews/).
    Bei jedem Release kommt der Code als EIN neutraler Commit dorthin (tools\sync-public.ps1), nie die private Historie.

    Ablauf:
      1. VERSION setzen (nur diese Datei wird committet; nie "git add -A" - libs/JUCE, Bilder ...)
      2. lokal bauen (zwei Prozesse, ohne MSBuild-Knoten-Wiederverwendung - andere Sitzungen bauen parallel)
      3. Quellen-, Selbst-, Sprach- und Installationstest; bei einem FAIL Abbruch
      4. Faderhaus.exe nach dist\v<Version>\ kopieren, dazu Faderhaus-Windows-Portable.zip (Exe + linux\portable.txt).
         Die Linux-Pakete (linux\README.md) vorher mit derselben VERSION bauen und dort ablegen:
         Faderhaus-Linux.tar.gz und Faderhaus-Linux-Portable.tar.gz, ebenso Faderhaus-Mac.zip. Ohne sie bricht -Publish ab.
      mit -Publish zusaetzlich:
      5. Code und Tag v<Version> nach origin (privat)
      6. tools\sync-public.ps1: Code als neutralen Commit ins Daten-Repo (Standard ..\fhpro\faderhaus-pub neben diesem Ordner)
      7. im Daten-Repo: Tag v<Version> als "Faderhaus <dev@faderhaus.invalid>", main und Tag pushen,
         Release mit Faderhaus.exe anlegen (gh release create -R Faderhaus-vst/faderhaus)
      8. tools\update-index.ps1 -Id faderhaus -Commit -Push (Versionsliste im Daten-Repo)

    NotesFile: Markdown, zuerst Englisch, dann eine Zeile "**Deutsch:**" und der deutsche Text.
    GitHub Actions wird nicht benutzt (Actions sind fuer das Konto gesperrt).
#>
param(
    [Parameter(Mandatory = $true)][string]$Version,
    [Parameter(Mandatory = $true)][string]$NotesFile,
    [switch]$Publish,
    [string]$DataRepo = (Join-Path $PSScriptRoot "..\fhpro\faderhaus-pub")
)

$ErrorActionPreference = "Continue"   # Git schreibt Hinweise auf stderr - Erfolg ueber den Exit-Code
Set-Location $PSScriptRoot

function Invoke-Checked([string]$what, [scriptblock]$block)
{
    $output = & $block 2>&1
    $output | ForEach-Object { Write-Host "  $_" }
    if ($LASTEXITCODE -ne 0) { throw "$what ist fehlgeschlagen (Exit-Code $LASTEXITCODE)." }
}

if ($Version -notmatch '^\d+\.\d+\.\d+$') { throw "Version bitte als X.Y.Z angeben, z.B. 2.1.4" }
$NotesFile = (Resolve-Path $NotesFile).Path
$tag = "v$Version"

try
{
    # 1. VERSION
    $current = (Get-Content VERSION -TotalCount 1).Trim()
    if ($current -ne $Version)
    {
        if ([version]$Version -le [version]$current) { throw "Neue Version ($Version) muss hoeher sein als die aktuelle ($current)." }
        [IO.File]::WriteAllText((Join-Path $PSScriptRoot "VERSION"), "$Version`n")
        Invoke-Checked "git commit VERSION" { git commit -m "Version $Version" -- VERSION }
    }
    if (git tag -l $tag) { throw "Tag $tag gibt es hier schon." }

    # 2. Bauen
    Write-Host "Baue Faderhaus $Version ..."
    $env:MSBUILDDISABLENODEREUSE = "1"
    $exe = Join-Path $PSScriptRoot "build\PluginLauncher_artefacts\Release\Faderhaus.exe"
    Invoke-Checked "Build" { cmake --build build --config Release --target PluginLauncher --parallel 2 -- "/nodeReuse:false" }   # in Anfuehrungszeichen: PowerShell zerlegt sonst "-m:1" in "-m:" "1"
    if (-not (Test-Path $exe) -or (Get-Item $exe).Length -lt 5MB) { throw "Faderhaus.exe fehlt oder ist unvollstaendig - abgebrochener Link? Datei loeschen und neu bauen." }

    # 3. Tests
    $out = Join-Path $env:TEMP "faderhaus-release-test"
    Remove-Item $out -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $out | Out-Null
    $index = if (Test-Path (Join-Path $DataRepo "versions.json")) { Join-Path $DataRepo "versions.json" } else { Join-Path $PSScriptRoot "versions.json" }
    $tests = @(
        @{ Args = "--sourcetest `"$out`" `"$index`"";   File = "sourcetest.txt" },
        @{ Args = "--selftest --out `"$out\st`"";       File = "st\selftest.txt" },
        @{ Args = "--langtest `"$out`"";                File = "langtest.txt" },
        @{ Args = "--installtest `"$out`"";             File = "installtest\installtest.txt" }
    )
    foreach ($t in $tests)
    {
        Start-Process $exe -ArgumentList $t.Args -Wait | Out-Null
        $report = Join-Path $out $t.File
        if (-not (Test-Path $report)) { throw "Test ohne Bericht: $($t.File)" }
        $fails = @(Select-String -Path $report -Pattern "FAIL")
        Write-Host ("  {0}: {1}" -f $t.File, (Get-Content $report -Tail 1))
        if ($fails.Count -gt 0) { $fails | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }; throw "Test fehlgeschlagen: $($t.File)" }
    }

    # 4. Exe ablegen
    $dist = Join-Path $PSScriptRoot "dist\$tag"
    New-Item -ItemType Directory -Force $dist | Out-Null
    Copy-Item $exe (Join-Path $dist "Faderhaus.exe") -Force
    $portable = Join-Path $env:TEMP "Faderhaus-Portable"
    Remove-Item $portable -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $portable | Out-Null
    Copy-Item $exe, (Join-Path $PSScriptRoot "linux\portable.txt"), (Join-Path $PSScriptRoot "LICENSE") $portable
    Compress-Archive -Path $portable -DestinationPath (Join-Path $dist "Faderhaus-Windows-Portable.zip") -Force
    Write-Host "Gebaut und getestet: $dist\Faderhaus.exe"

    $files = @("Faderhaus.exe", "Faderhaus-Windows-Portable.zip", "Faderhaus-Linux.tar.gz", "Faderhaus-Linux-Portable.tar.gz", "Faderhaus-Mac.zip") | ForEach-Object { Join-Path $dist $_ }
    $missing = @($files | Where-Object { -not (Test-Path $_) })
    if ($missing.Count -gt 0)
    {
        Write-Host "Noch nicht da: $($missing -join ', ')" -ForegroundColor Yellow
        if ($Publish) { throw "Es fehlen Release-Dateien." }
    }

    if (-not $Publish)
    {
        Write-Host ""
        Write-Host "Nichts veroeffentlicht. Zum Veroeffentlichen mit -Publish erneut aufrufen."
        exit 0
    }

    # 5. Code + Tag ins private Repo
    Invoke-Checked "git tag" { git tag -a $tag -m "Faderhaus $Version" }
    Invoke-Checked "git push (privat)" { git push origin HEAD }
    Invoke-Checked "git push Tag (privat)" { git push origin $tag }

    # 6. Code als neutralen Commit ins oeffentliche Repo
    if (-not (Test-Path (Join-Path $DataRepo ".git"))) { throw "Daten-Repo nicht gefunden: $DataRepo" }
    & (Join-Path $PSScriptRoot "tools\sync-public.ps1") -DataRepo $DataRepo -Message "Faderhaus $Version source"

    # 7. Daten-Repo: Tag + Release
    Push-Location $DataRepo
    try
    {
        $env:GIT_AUTHOR_NAME = "Faderhaus"; $env:GIT_AUTHOR_EMAIL = "dev@faderhaus.invalid"
        $env:GIT_COMMITTER_NAME = "Faderhaus"; $env:GIT_COMMITTER_EMAIL = "dev@faderhaus.invalid"
        Invoke-Checked "git pull (Daten-Repo)" { git pull --ff-only }
        if (git tag -l $tag) { throw "Tag $tag gibt es im Daten-Repo schon." }
        Invoke-Checked "git tag (Daten-Repo)" { git tag -a $tag -m "Faderhaus $Version" }
        Invoke-Checked "git push main (Daten-Repo)" { git push origin HEAD }
        Invoke-Checked "git push Tag (Daten-Repo)" { git push origin $tag }
        Invoke-Checked "gh release create" { gh release create $tag @files -R Faderhaus-vst/faderhaus --title "Faderhaus $Version" --notes-file $NotesFile }
    }
    finally { Pop-Location }

    # 8. Versionsliste
    & (Join-Path $PSScriptRoot "tools\update-index.ps1") -Id faderhaus -Commit -Push -DataRepo $DataRepo
}
catch
{
    Write-Host ""
    Write-Host "FEHLER: $_" -ForegroundColor Red
    Write-Host "Pruefe mit 'git status' und 'git log' (hier und im Daten-Repo), was schon passiert ist."
    exit 1
}

Write-Host ""
Write-Host "Faderhaus $Version ist veroeffentlicht: https://github.com/Faderhaus-vst/faderhaus/releases/tag/$tag"
