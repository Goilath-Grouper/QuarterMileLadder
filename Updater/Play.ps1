# Starts the finished game, without Unreal. Builds it first when there isn't one yet, or when the project has moved on.
param(
    [string]$Repo = '',    # for testing: another place to look for updates
    [string]$Tool = '',    # for testing: passed on to Share.ps1
    [switch]$NoAsk         # for testing: answer yes to everything, and don't start the game
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Project = Split-Path -Parent $PSScriptRoot
$Folder = Join-Path $Project 'Saved/Share/Build/Quarter Mile Ladder'
$Exe = Join-Path $Folder 'QuarterMileLadder.exe'
$Shell = (Get-Process -Id $PID).Path

function Say([string]$text, [string]$color = 'White') { Write-Host $text -ForegroundColor $color }
function Ask([string]$text) { if ($NoAsk) { return $true }; return (Read-Host "$text (Y/N)") -match '^[Yy]' }
function Read-Version([string]$file) { if (Test-Path -LiteralPath $file) { $v = (Get-Content -LiteralPath $file -Raw).Trim(); if ($v -match '^\d+\.\d+\.\d+$') { return [version]$v } }; return [version]'0.0.0' }

try {
    Say 'QUARTER MILE LADDER' 'Magenta'
    $mine = Read-Version (Join-Path $Project 'Version.txt')

    # a newer version of the project? No internet, or nothing posted, is no reason not to play.
    try {
        if (-not $Repo) { $Repo = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'repo.txt') -Raw).Trim() }
        [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
        $text = (Invoke-WebRequest -UseBasicParsing -TimeoutSec 6 -Uri "$Repo/releases/latest/download/latest.json").Content
        if ($text -is [byte[]]) { $text = [Text.Encoding]::UTF8.GetString($text) }
        $new = $text.TrimStart([char]0xFEFF) | ConvertFrom-Json
        if ([version]$new.version -gt $mine) {
            Say "Version $($new.version) is out: $($new.notes)" 'Green'
            if (-not $NoAsk -and (Ask 'Install it first?')) {
                & $Shell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Update.ps1') -FromGame -NoStart
                $mine = Read-Version (Join-Path $Project 'Version.txt')
            }
        }
    } catch { }

    $built = Read-Version (Join-Path $Folder 'QuarterMileLadder/Version.txt')
    $there = Test-Path -LiteralPath $Exe
    if (-not $there -or $built -lt $mine) {
        if ($there) { Say "The finished game is version $built and the project is $mine." } else { Say 'The finished game has not been built yet.' }
        if (Ask 'Build it now? The first time can take 20 minutes or more, later ones much less.') {
            $more = @('-ForPlay'); if ($Tool) { $more += @('-Tool', $Tool) }
            & $Shell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'Share.ps1') @more
            if ($LASTEXITCODE -ne 0) { throw 'The game could not be built. The reason is above.' }
        } elseif (-not $there) { exit 0 }
    }
    if (-not (Test-Path -LiteralPath $Exe)) { throw 'The finished game is not where it should be. Run this again to build it.' }

    if ($env:OS -eq 'Windows_NT') {
        $link = Join-Path ([Environment]::GetFolderPath('Desktop')) 'Quarter Mile Ladder.lnk'
        $asked = Join-Path $Project 'Saved/Share/shortcut.txt'
        if (-not (Test-Path -LiteralPath $link) -and -not (Test-Path -LiteralPath $asked)) {
            Set-Content -LiteralPath $asked -Value 'asked'
            if (Ask 'Put a Quarter Mile Ladder shortcut on your desktop?') {
                $s = (New-Object -ComObject WScript.Shell).CreateShortcut($link)
                $s.TargetPath = Join-Path $Project 'Play Game.bat'; $s.WorkingDirectory = $Project; $s.WindowStyle = 7
                $icon = Join-Path $PSScriptRoot 'Share\Application.ico'; if (Test-Path -LiteralPath $icon) { $s.IconLocation = $icon }
                $s.Save()
            }
        }
    }
    Say "Starting version $(Read-Version (Join-Path $Folder 'QuarterMileLadder/Version.txt'))..." 'Green'
    if (-not $NoAsk) { Start-Process -FilePath $Exe -WorkingDirectory $Folder }
    exit 0
} catch {
    Say $_.Exception.Message 'Red'
    if (-not $NoAsk) { [void](Read-Host 'Press Enter to close this window') }
    exit 1
}
