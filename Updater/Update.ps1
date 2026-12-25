# Updates Quarter Mile Ladder from its GitHub releases, rebuilds it and opens it again.
# Nothing changes until the download has been checked, and a failed build puts the old version back.
param(
    [switch]$FromGame,          # the game asked for this, so don't ask again
    [string]$Engine = '',       # Unreal's Engine folder, when the game knows it
    [string]$Repo = '',         # for testing: another place to look
    [string]$BuildTool = '',    # for testing: what to run instead of Unreal's own build script
    [switch]$NoStart
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Project = Split-Path -Parent $PSScriptRoot
$GameFile = Join-Path $Project 'QuarterMileLadder.uproject'
$Work = Join-Path (Join-Path $Project 'Saved') 'Updates'
$Previous = Join-Path $Work 'Previous'
$Replaced = @('Source')                 # swapped as a whole, so files that were dropped really go
$Merged = @('Content', 'Config', 'Updater') # new files go on top; what Unreal made there stays

function Say([string]$text, [string]$color = 'White') { Write-Host $text -ForegroundColor $color }
function Finish([int]$code) {
    if ($code -ne 0 -or -not $FromGame) { if (-not $NoStart) { Write-Host ''; [void](Read-Host 'Press Enter to close this window') } }
    exit $code
}
function Newer([string]$a, [string]$b) { return ([version]$a) -gt ([version]$b) }
function Remove-Tree([string]$path) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force } }
function Copy-Over([string]$from, [string]$to) { # the contents of one folder over another
    if (-not (Test-Path -LiteralPath $to)) { [void](New-Item -ItemType Directory -Path $to) }
    Get-ChildItem -LiteralPath $from -Force | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $to -Recurse -Force }
}

function Get-Game { # Unreal windows that have this project open
    if ($env:OS -ne 'Windows_NT') { return @() }
    $found = @()
    foreach ($p in @(Get-Process -Name 'UnrealEditor*' -ErrorAction SilentlyContinue)) {
        $line = ''
        try { $line = [string](Get-CimInstance Win32_Process -Filter "ProcessId=$($p.Id)").CommandLine } catch { }
        if ($p.MainWindowTitle -like '*QuarterMileLadder*' -or $line -like '*QuarterMileLadder.uproject*') { $found += $p }
    }
    return $found
}

function Find-Engine {
    if ($Engine -and (Test-Path -LiteralPath (Join-Path $Engine 'Build/BatchFiles/Build.bat'))) { return $Engine }
    if ($env:OS -ne 'Windows_NT') { return '' }
    $wanted = (Get-Content -LiteralPath $GameFile -Raw | ConvertFrom-Json).EngineAssociation
    $roots = @()
    try { $roots += (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$wanted").InstalledDirectory } catch { }
    try { $roots += (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds').$wanted } catch { }
    try {
        $list = Get-Content -LiteralPath (Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat') -Raw | ConvertFrom-Json
        $roots += @($list.InstallationList | Where-Object { $_.AppName -eq "UE_$wanted" } | ForEach-Object { $_.InstallLocation })
    } catch { }
    foreach ($r in $roots) { if ($r) { $e = Join-Path $r 'Engine'; if (Test-Path -LiteralPath (Join-Path $e 'Build/BatchFiles/Build.bat')) { return $e } } }
    return ''
}

function Restore-Old {
    foreach ($name in ($Replaced + $Merged + @('Binaries'))) {
        $old = Join-Path $Previous $name
        if (Test-Path -LiteralPath $old) { Remove-Tree (Join-Path $Project $name); Move-Item -LiteralPath $old -Destination (Join-Path $Project $name) }
    }
    Get-ChildItem -LiteralPath $pack -File -Force | Where-Object { -not (Test-Path -LiteralPath (Join-Path $Previous $_.Name)) } | ForEach-Object { $o = Join-Path $Project $_.Name; if (Test-Path -LiteralPath $o) { Remove-Item -LiteralPath $o -Force } }
    Get-ChildItem -LiteralPath $Previous -File -Force | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $Project -Force }
}

$lock = $null
$swapping = $false
try {
    Say 'QUARTER MILE LADDER UPDATE' 'Magenta'
    Set-Location ([IO.Path]::GetTempPath()) # so this window doesn't hold on to the folder it is about to change
    if (-not (Test-Path -LiteralPath $GameFile)) { throw "This has to stay in the game's Updater folder. QuarterMileLadder.uproject wasn't found next to it." }
    if (-not (Test-Path -LiteralPath $Work)) { [void](New-Item -ItemType Directory -Path $Work) }
    try { $lock = [IO.File]::Open((Join-Path $Work 'running.lock'), 'OpenOrCreate', 'ReadWrite', 'None') } catch { throw 'An update is already running in another window.' }

    $mine = '0.0.0'
    $file = Join-Path $Project 'Version.txt'
    if (Test-Path -LiteralPath $file) { $mine = (Get-Content -LiteralPath $file -Raw).Trim() }
    if (-not $Repo) { $Repo = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'repo.txt') -Raw).Trim() }
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    Say "You have version $mine. Checking for a newer one..."
    $json = Join-Path $Work 'latest.json'
    try { Invoke-WebRequest -UseBasicParsing -Uri "$Repo/releases/latest/download/latest.json" -OutFile $json } catch { throw "Couldn't reach the update page. Check your internet connection and try again. ($($_.Exception.Message))" }
    $new = Get-Content -LiteralPath $json -Raw | ConvertFrom-Json
    if ($new.version -notmatch '^\d+\.\d+\.\d+$' -or $new.sha256 -notmatch '^[0-9a-fA-F]{64}$' -or $new.file -notmatch '^[A-Za-z0-9._-]+\.zip$') { throw 'The update page gave an answer that makes no sense, so nothing was changed.' }
    if (-not (Newer $new.version $mine)) { Say "You already have the newest version ($mine)." 'Green'; Finish 0 }

    Say "Version $($new.version) is out." 'Green'
    if ($new.notes) { Write-Host $new.notes }
    if (-not $FromGame -and -not $NoStart) { $a = Read-Host 'Install it now? Unreal will close and the game will be rebuilt. (Y/N)'; if ($a -notmatch '^[Yy]') { exit 0 } }

    Say '1 of 4  Downloading...'
    $zip = Join-Path $Work 'update.zip'
    Invoke-WebRequest -UseBasicParsing -Uri "$Repo/releases/download/v$($new.version)/$($new.file)" -OutFile $zip
    if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $new.sha256) { throw 'The download was damaged on the way, so nothing was changed. Try again.' }
    $fresh = Join-Path $Work 'New'
    Remove-Tree $fresh
    Expand-Archive -LiteralPath $zip -DestinationPath $fresh
    $pack = Join-Path $fresh 'QuarterMileLadder'
    foreach ($need in @('QuarterMileLadder.uproject', 'Version.txt', 'Source', 'Content', 'Config', 'Updater')) { if (-not (Test-Path -LiteralPath (Join-Path $pack $need))) { throw "The download is missing $need, so nothing was changed." } }

    Say '2 of 4  Closing Unreal...'
    $end = (Get-Date).AddMinutes(10)
    $asked = $false
    while (@(Get-Game).Count) {
        if (-not $asked) { foreach ($p in @(Get-Game)) { [void]$p.CloseMainWindow() }; $asked = $true; Say '        If Unreal asks about saving, answer it. Waiting for it to close...' 'Yellow' }
        if ((Get-Date) -gt $end) { throw 'Unreal is still open, so nothing was changed. Close it and run Update Game again.' }
        Start-Sleep -Seconds 2
    }

    Say '3 of 4  Putting the new files in place...'
    Remove-Tree $Previous
    [void](New-Item -ItemType Directory -Path $Previous)
    $swapping = $true
    foreach ($name in $Merged) { $d = Join-Path $Project $name; if (Test-Path -LiteralPath $d) { Copy-Item -LiteralPath $d -Destination $Previous -Recurse -Force } }
    Get-ChildItem -LiteralPath $pack -File -Force | ForEach-Object { $o = Join-Path $Project $_.Name; if (Test-Path -LiteralPath $o) { Copy-Item -LiteralPath $o -Destination $Previous -Force } }
    foreach ($name in ($Replaced + @('Binaries'))) { $d = Join-Path $Project $name; if (Test-Path -LiteralPath $d) { Move-Item -LiteralPath $d -Destination (Join-Path $Previous $name) } }
    foreach ($name in $Replaced) { Copy-Item -LiteralPath (Join-Path $pack $name) -Destination $Project -Recurse -Force }
    foreach ($name in $Merged) { Copy-Over (Join-Path $pack $name) (Join-Path $Project $name) }
    Get-ChildItem -LiteralPath $pack -File -Force | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $Project -Force }

    # NVIDIA's plugins live in Saved\Plugins now; two copies would clash
    foreach ($name in @('DLSS', 'StreamlineNGXCommon')) {
        $old = Join-Path (Join-Path $Project 'Plugins') $name
        if (Test-Path -LiteralPath $old) {
            $home_ = Join-Path (Join-Path $Project 'Saved') 'Plugins'
            if (Test-Path -LiteralPath (Join-Path $home_ $name)) { $home_ = Join-Path $Work 'Spare plugins'; Remove-Tree (Join-Path $home_ $name) }
            if (-not (Test-Path -LiteralPath $home_)) { [void](New-Item -ItemType Directory -Path $home_ -Force) }
            Move-Item -LiteralPath $old -Destination (Join-Path $home_ $name)
        }
    }

    Say '4 of 4  Building the game. This takes a few minutes...'
    $root = Find-Engine
    $build = $BuildTool
    if (-not $build -and $root) { $build = Join-Path $root 'Build/BatchFiles/Build.bat' }
    if ($build) {
        $log = Join-Path $Work 'build.log'
        $ErrorActionPreference = 'Continue'
        & $build QuarterMileLadderEditor Win64 Development "-Project=$GameFile" -WaitMutex 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $log | ForEach-Object { Write-Host "        $_" -ForegroundColor DarkGray }
        $result = $LASTEXITCODE
        $ErrorActionPreference = 'Stop'
        if ($result -ne 0) {
            $first = Get-Content -LiteralPath $log | Where-Object { $_ -match '\berror\b' } | Select-Object -First 1
            throw "The new version didn't build. Send this line to Claude:`n$first`nThe whole log is in Saved\Updates\build.log."
        }
    } else { Say '        Unreal was not found automatically. When the project opens, choose Yes to rebuild.' 'Yellow' }
    $swapping = $false
    Remove-Tree $fresh
    Remove-Item -LiteralPath $zip -Force
    Say "Done. You now have version $($new.version)." 'Green'
    if (-not $NoStart) {
        $exe = if ($root) { Join-Path $root 'Binaries\Win64\UnrealEditor.exe' } else { '' }
        if ($exe -and (Test-Path -LiteralPath $exe)) { Start-Process -FilePath $exe -ArgumentList "`"$GameFile`"" } else { Start-Process -FilePath $GameFile }
    }
    if ($lock) { $lock.Close(); $lock = $null }
    Finish 0
} catch {
    $why = $_.Exception.Message
    if ($swapping) {
        try { Restore-Old; $why += "`nYour old version is back and still works." } catch { $why += "`nYour old files are in Saved\Updates\Previous. ($($_.Exception.Message))" }
    }
    Say $why 'Red'
    if ($lock) { $lock.Close(); $lock = $null }
    Finish 1
}
