<#
    Code-Stand (HEAD dieses privaten Repos) als neutralen Commit ins oeffentliche Repo Faderhaus-vst/faderhaus legen.

        .\tools\sync-public.ps1                     # nur lokal im Daten-Repo committen
        .\tools\sync-public.ps1 -Push               # danach pushen

    Seit 09.12.2026 (zweite Entscheidung): der Code ist wieder oeffentlich (AGPLv3, wegen JUCE). Gearbeitet wird weiter
    im privaten Repo; bei jedem Release kommt der Code hiermit als EIN neuer Commit auf main des oeffentlichen Repos
    (kein Force-Push, keine private Historie). Autor und Committer: Faderhaus <dev@faderhaus.invalid>.

    Oeffentlich: die Pfade in $paths. Die Daten des oeffentlichen Repos (README.md, catalog.json, versions.json,
    news.json, previews/) bleiben unberuehrt. Interne Notizen und Planung (uebrige docs/, PLAN.md ...) bleiben privat.
    libs/JUCE wird als Submodul-Verweis (Gitlink) uebernommen, nicht als Dateien.

    Vor dem Commit: Suche nach persoenlichen Namen und "Patchbay"; Treffer ausser den bekannten Migrations-Stellen
    brechen ab.
#>
param(
    [string]$DataRepo = (Join-Path $PSScriptRoot "..\..\fhpro\faderhaus-pub"),
    [string]$Message = "",
    [switch]$Push
)

$ErrorActionPreference = "Stop"
$repo = Split-Path $PSScriptRoot -Parent
Set-Location $repo

$paths = @(".github", ".gitignore", ".gitmodules", "CMakeLists.txt", "LICENSE", "VERSION", "release.ps1",
           "Source", "Resources", "design", "tools", "libs/zstd",
           "linux/README.md", "linux/Dockerfile", "linux/portable.txt", "linux/package.sh", "linux/fetch-products.sh",
           "linux/build-products.sh", "linux/check-products.sh", "linux/package-products.py", "linux/plugin-check",
           "linux/patches/juce-9.0.5.patch",
           "linux/README.md", "linux/Dockerfile", "linux/portable.txt", "linux/package.sh", "linux/fetch-products.sh",
           "linux/build-products.sh", "linux/check-products.sh", "linux/package-products.py", "linux/plugin-check",
           "linux/patches/juce-9.0.5.patch",
           "docs/collections.json", "docs/go-live.md", "docs/support.md")

if (git status --porcelain -- $paths) { throw "Nicht committete Aenderungen in oeffentlichen Pfaden - erst committen." }
if (-not (Test-Path (Join-Path $DataRepo ".git"))) { throw "Daten-Repo nicht gefunden: $DataRepo" }

$version = (Get-Content VERSION -TotalCount 1).Trim()
if (-not $Message) { $Message = "Faderhaus $version source" }
$juce = ((git ls-files -s libs/JUCE) -split '\s+')[1]
if (-not $juce) { throw "Submodul libs/JUCE nicht gefunden." }

# Dateien ueber ein tar-Archiv (PowerShell-Pipes veraendern Binaerdaten)
$tar = Join-Path $env:TEMP "faderhaus-public-src.tar"
git archive --format=tar -o $tar HEAD -- $paths
if ($LASTEXITCODE -ne 0) { throw "git archive ist fehlgeschlagen." }

$env:GIT_AUTHOR_NAME = "Faderhaus"; $env:GIT_AUTHOR_EMAIL = "dev@faderhaus.invalid"
$env:GIT_COMMITTER_NAME = "Faderhaus"; $env:GIT_COMMITTER_EMAIL = "dev@faderhaus.invalid"

Push-Location $DataRepo
try
{
    $ErrorActionPreference = "Continue"   # git schreibt Hinweise auf stderr
    git pull --ff-only -q
    if ($LASTEXITCODE -ne 0) { throw "git pull im Daten-Repo ist fehlgeschlagen." }

    # alte Fassung der Code-Pfade entfernen (geloeschte Dateien verschwinden so auch oeffentlich), dann neu auspacken
    git rm -r -q --ignore-unmatch -- $paths | Out-Null
    foreach ($p in $paths) { if (Test-Path $p) { Remove-Item $p -Recurse -Force } }
    tar -xf $tar -C .
    if ($LASTEXITCODE -ne 0) { throw "Entpacken ist fehlgeschlagen." }
    git add -A -- $paths
    git update-index --add --cacheinfo "160000,$juce,libs/JUCE"

    # Persoenliche Namen / alter Name: nur bekannte Migrations-Stellen erlaubt
    $allowed = @("Source/Lang.cpp", "Source/Main.cpp", "Source/LauncherComponent.cpp", "Source/SelfInstall.cpp",
                 "Source/Installer.cpp", "Source/Catalog.cpp", "Source/Platform.cpp", "Source/SampleLibrary.cpp",
                 "tools/sync-public.ps1")   # diese Datei nennt "Patchbay" nur in der Beschreibung
    $personal = "lu" + "islander|lu" + "isl\b|Claude " + "Projekte"   # zusammengesetzt, damit diese Datei sich nicht selbst findet
    $pattern = "patchbay|" + $personal
    $hits = git grep --cached -n -I -i -E $pattern -- $paths
    $bad = @($hits | Where-Object {
        $file = ($_ -split ':')[0]
        ($_ -match $personal) -or ($allowed -notcontains $file)
    })
    if ($bad.Count -gt 0) { $bad | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }; throw "Unerlaubte Treffer (Namen/Patchbay) - nichts committet." }

    if (-not (git diff --cached --name-only)) { Write-Host "Code ist schon aktuell, kein Commit."; return }
    git commit -q -m $Message
    if ($LASTEXITCODE -ne 0) { throw "git commit ist fehlgeschlagen." }
    Write-Host ("Oeffentlicher Code-Commit: " + (git log -1 --format="%h %an <%ae> %s"))

    if ($Push)
    {
        git push -q origin HEAD
        if ($LASTEXITCODE -ne 0) { throw "git push ist fehlgeschlagen." }
    }
}
finally
{
    Pop-Location
    Remove-Item $tar -ErrorAction SilentlyContinue
}
