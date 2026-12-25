# Updates the finished game. The game starts this when the player presses Update.
param([switch]$FromGame, [string]$Engine = '', [string]$Repo = '', [switch]$NoStart)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Inner = Split-Path -Parent $PSScriptRoot
$Home_ = Split-Path -Parent $Inner
$Exe = Join-Path $Home_ 'QuarterMileLadder.exe'
$Work = Join-Path $Home_ '_update'
$Old = Join-Path $Work 'old'

function Say([string]$text, [string]$color = 'White') { Write-Host $text -ForegroundColor $color }
function Finish([int]$code) { if ($code -ne 0 -and -not $NoStart) { Write-Host ''; [void](Read-Host 'Press Enter to close this window') }; exit $code }
function Remove-Tree([string]$path) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force } }
function Get-Game {
    if ($env:OS -ne 'Windows_NT') { return @() }
    return @(Get-Process -Name 'QuarterMileLadder*' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path.StartsWith($Home_, [StringComparison]::OrdinalIgnoreCase) } catch { $false } })
}
$swapped = @()
$swapping = $false
try {
    Say 'QUARTER MILE LADDER UPDATE' 'Magenta'
    Set-Location ([IO.Path]::GetTempPath())
    if (-not (Test-Path -LiteralPath $Exe)) { throw "The game wasn't found next to its updater." }
    $mine = (Get-Content -LiteralPath (Join-Path $Inner 'Version.txt') -Raw).Trim()
    if (-not $Repo) { $Repo = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'repo.txt') -Raw).Trim() }
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    try { Remove-Tree $Work; [void](New-Item -ItemType Directory -Path $Work) } catch { throw "This folder can't be changed: $Home_`nMove the game somewhere else, such as your Desktop, and try again." }
    $json = Join-Path $Work 'latest.json'
    try { Invoke-WebRequest -UseBasicParsing -Uri "$Repo/releases/latest/download/latest.json" -OutFile $json } catch { throw "Couldn't reach the update page. Check your internet connection and try again." }
    $new = Get-Content -LiteralPath $json -Raw | ConvertFrom-Json
    if ($new.version -notmatch '^\d+\.\d+\.\d+$' -or $new.sha256 -notmatch '^[0-9a-fA-F]{64}$' -or $new.file -notmatch '^[A-Za-z0-9._-]+\.zip$') { throw 'The update page gave an answer that makes no sense, so nothing was changed.' }
    if (([version]$new.version) -le ([version]$mine)) { Say "You already have the newest version ($mine)." 'Green'; Remove-Tree $Work; Finish 0 }

    Say ("Downloading version {0} ({1:N0} MB). You can keep playing until the game closes." -f $new.version, ($new.size / 1MB))
    $zip = Join-Path $Work 'game.zip'
    Invoke-WebRequest -UseBasicParsing -Uri "$Repo/releases/download/v$($new.version)/$($new.file)" -OutFile $zip
    if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $new.sha256) { throw 'The download was damaged on the way, so nothing was changed. Try again.' }
    Say 'Unpacking...'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $fresh = Join-Path $Work 'new'
    [IO.Compression.ZipFile]::ExtractToDirectory($zip, $fresh)
    $pack = Join-Path $fresh 'Quarter Mile Ladder'
    foreach ($need in @('QuarterMileLadder.exe', 'QuarterMileLadder/Version.txt', 'QuarterMileLadder/Updater/Update.ps1')) { if (-not (Test-Path -LiteralPath (Join-Path $pack $need))) { throw "The download is missing $need, so nothing was changed." } }

    $end = (Get-Date).AddMinutes(10)
    $asked = $false
    while (@(Get-Game).Count) {
        if (-not $asked) { Say 'Closing the game...'; foreach ($p in @(Get-Game)) { [void]$p.CloseMainWindow() }; $asked = $true }
        if ((Get-Date) -gt $end) { throw 'The game is still open, so nothing was changed. Close it and try again.' }
        Start-Sleep -Seconds 1
    }
    Say 'Putting the new version in place...'
    [void](New-Item -ItemType Directory -Path $Old)
    $swapping = $true
    foreach ($item in @(Get-ChildItem -LiteralPath $pack -Force)) {
        $there = Join-Path $Home_ $item.Name
        for ($try = 0; ; $try++) { # Windows can hold on to files for a moment after a game closes
            try { if (Test-Path -LiteralPath $there) { Move-Item -LiteralPath $there -Destination (Join-Path $Old $item.Name) }; break } catch { if ($try -ge 10) { throw }; Start-Sleep -Seconds 1 }
        }
        $swapped += $item.Name
        Move-Item -LiteralPath $item.FullName -Destination $there
    }
    $saved = Join-Path $Old 'QuarterMileLadder/Saved'
    if (Test-Path -LiteralPath $saved) { Copy-Item -LiteralPath $saved -Destination $Inner -Recurse -Force }
    $swapping = $false
    try { Remove-Tree $Work } catch { }
    Say "Done. You now have version $($new.version)." 'Green'
    if (-not $NoStart) { Start-Process -FilePath $Exe }
    Finish 0
} catch {
    $why = $_.Exception.Message
    if ($swapping) {
        try {
            foreach ($item in @(Get-ChildItem -LiteralPath $Old -Force)) { $there = Join-Path $Home_ $item.Name; if ($swapped -contains $item.Name) { Remove-Tree $there }; Move-Item -LiteralPath $item.FullName -Destination $there }
            $why += "`nYour old version is back and still works."
        } catch { $why += "`nYour old version is in $Old." }
    }
    Say $why 'Red'
    Finish 1
}
