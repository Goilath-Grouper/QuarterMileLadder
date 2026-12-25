# Makes the finished game that other people can play: no Unreal, no source code.
# The result is one zip and a small latest.json, ready to post on the players' GitHub page.
param(
    [string]$Engine = '',     # Unreal's Engine folder, if it can't be found by itself
    [string]$Tool = '',       # for testing: what to run instead of Unreal's packager
    [switch]$ForPlay,         # only build it, for Play Game: nothing to pack or post
    [switch]$NoAsk
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Project = Split-Path -Parent $PSScriptRoot
$GameFile = Join-Path $Project 'QuarterMileLadder.uproject'
$Out = Join-Path (Join-Path $Project 'Saved') 'Share'
$Extra = Join-Path $PSScriptRoot 'Share'
$Title = 'Quarter Mile Ladder'

function Say([string]$text, [string]$color = 'White') { Write-Host $text -ForegroundColor $color }
function Finish([int]$code) { if (-not $NoAsk -and -not $ForPlay) { Write-Host ''; [void](Read-Host 'Press Enter to close this window') }; exit $code }
function Remove-Tree([string]$path) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force } }
function Find-Engine {
    if ($Engine) { return $Engine }
    if ($env:OS -ne 'Windows_NT') { return '' }
    $wanted = (Get-Content -LiteralPath $GameFile -Raw | ConvertFrom-Json).EngineAssociation
    $roots = @()
    try { $roots += (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$wanted").InstalledDirectory } catch { }
    try { $roots += (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds').$wanted } catch { }
    try {
        $list = Get-Content -LiteralPath (Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat') -Raw | ConvertFrom-Json
        $roots += @($list.InstallationList | Where-Object { $_.AppName -eq "UE_$wanted" } | ForEach-Object { $_.InstallLocation })
    } catch { }
    foreach ($r in $roots) { if ($r) { $e = Join-Path $r 'Engine'; if (Test-Path -LiteralPath (Join-Path $e 'Build/BatchFiles/RunUAT.bat')) { return $e } } }
    return ''
}

function Get-Missing { # materials the game wants that Unreal hasn't made here yet
    $names = [regex]::Matches((Get-Content -LiteralPath (Join-Path $Project 'Content/Python/init_unreal.py') -Raw), '(?m)^\s+"(M_\w+)":') | ForEach-Object { $_.Groups[1].Value }
    return @($names | Where-Object { -not (Test-Path -LiteralPath (Join-Path $Project "Content/QML/$_.uasset")) })
}
function Make-Materials([string]$root) { # Unreal makes them in the background, without its window
    Say 'Getting the materials ready. This can take a few minutes...'
    if (-not (Test-Path -LiteralPath $Out)) { [void](New-Item -ItemType Directory -Path $Out) }
    $log = Join-Path $Out 'materials.log'
    $ErrorActionPreference = 'Continue'
    & (Join-Path $root 'Build/BatchFiles/Build.bat') QuarterMileLadderEditor Win64 Development "-Project=$GameFile" -WaitMutex -NoHotReload 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $log | ForEach-Object { Write-Host "    $_" -ForegroundColor DarkGray }
    if ($LASTEXITCODE -eq 0) {
        $job = Join-Path ([IO.Path]::GetTempPath()) 'qml_materials.py'
        [IO.File]::WriteAllText($job, "import init_unreal`ninit_unreal.build()`n")
        $p = Start-Process -FilePath (Join-Path $root 'Binaries/Win64/UnrealEditor-Cmd.exe') -ArgumentList "`"$GameFile`" -run=pythonscript -script=`"$job`" -unattended -nosplash -nopause" -NoNewWindow -Wait -PassThru
        Remove-Item -LiteralPath $job -Force -ErrorAction SilentlyContinue
    }
    $ErrorActionPreference = 'Stop'
}

try {
    if (-not $ForPlay) { Say 'SHARE QUARTER MILE LADDER' 'Magenta' }
    $version = (Get-Content -LiteralPath (Join-Path $Project 'Version.txt') -Raw).Trim()
    if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Version.txt should hold a number like 1.2.0.' }
    if ($env:OS -eq 'Windows_NT') { while (@(Get-Process -Name 'UnrealEditor*' -ErrorAction SilentlyContinue).Count) { [void](Read-Host 'Close Unreal first, then press Enter') } }
    $run = $Tool
    if (-not $run) {
        $root = Find-Engine
        if (-not $root) { throw 'Unreal Engine 5.8 was not found on this computer.' }
        $run = Join-Path $root 'Build/BatchFiles/RunUAT.bat'
        if (@(Get-Missing).Count) { Make-Materials $root }
    }
    if (@(Get-Missing).Count) { throw "Some of the game's materials haven't been made yet. Open QuarterMileLadder.uproject once, wait until it has loaded, close Unreal, and run this again." }

    Say "Building version $version. The first time takes 20 minutes or more, and the computer will be busy..."
    if (-not (Test-Path -LiteralPath $Out)) { [void](New-Item -ItemType Directory -Path $Out) }
    $build = Join-Path $Out 'Build'
    Remove-Tree $build
    $icon = Join-Path $Extra 'Application.ico'
    if (Test-Path -LiteralPath $icon) { $w = Join-Path $Project 'Build/Windows'; if (-not (Test-Path -LiteralPath $w)) { [void](New-Item -ItemType Directory -Path $w -Force) }; Copy-Item -LiteralPath $icon -Destination $w -Force }
    $log = Join-Path $Out 'build.log'
    $ErrorActionPreference = 'Continue'
    & $run BuildCookRun "-project=$GameFile" -noP4 -utf8output -unattended -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -prereqs -nodebuginfo -archive "-archivedirectory=$build" 2>&1 | ForEach-Object { "$_" } | Tee-Object -FilePath $log | ForEach-Object { Write-Host "    $_" -ForegroundColor DarkGray }
    $result = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ($result -ne 0) {
        $first = @(Get-Content -LiteralPath $log | Where-Object { $_ -match '\berror\b' -and $_ -notmatch '\b0 error' } | Select-Object -First 3) -join "`n"
        throw "Unreal couldn't build the game. Send these lines to Claude:`n$first`nThe whole log is in Saved\Share\build.log."
    }
    $exe = Get-ChildItem -LiteralPath $build -Recurse -File -Filter 'QuarterMileLadder.exe' | Sort-Object { $_.FullName.Length } | Select-Object -First 1
    if (-not $exe) { throw 'Unreal finished, but the game is not where it should be. Send Saved\Share\build.log to Claude.' }

    Say 'Packing it...'
    $folder = Join-Path $build $Title
    Move-Item -LiteralPath $exe.DirectoryName -Destination $folder
    $inner = Join-Path $folder 'QuarterMileLadder'
    $up = Join-Path $inner 'Updater'
    if (-not (Test-Path -LiteralPath $up)) { [void](New-Item -ItemType Directory -Path $up -Force) }
    Copy-Item -LiteralPath (Join-Path $Extra 'Update.ps1') -Destination $up -Force
    Copy-Item -LiteralPath (Join-Path $Extra 'repo.txt') -Destination $up -Force
    Copy-Item -LiteralPath (Join-Path $Project 'Version.txt') -Destination $inner -Force
    Copy-Item -LiteralPath (Join-Path $Extra 'Read me.txt') -Destination $folder -Force
    Copy-Item -LiteralPath (Join-Path $Project 'Credits.txt') -Destination $folder -Force
    $rtx = Join-Path $Project 'Saved/Plugins/NVIDIA RTX SDK EULA.pdf'
    if (Test-Path -LiteralPath $rtx) { Copy-Item -LiteralPath $rtx -Destination $folder -Force }
    # nothing of the project itself may slip through
    $leak = @(Get-ChildItem -LiteralPath $folder -Recurse -File | Where-Object { $_.Extension -in @('.cpp', '.h', '.cs', '.pdb', '.py') -and $_.FullName -notmatch '[\\/]Engine[\\/]' })
    foreach ($f in $leak) { Remove-Item -LiteralPath $f.FullName -Force }

    if ($ForPlay) { Say 'Done.' 'Green'; exit 0 }

    $zip = Join-Path $Out 'QuarterMileLadder-Windows.zip'
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($folder, $zip, [IO.Compression.CompressionLevel]::Optimal, $true)
    $size = (Get-Item -LiteralPath $zip).Length
    if ($size -ge 2GB) { throw 'The zip is over 2 GB, which is more than GitHub takes. Tell Claude.' }
    $notes = (Get-Content -LiteralPath (Join-Path $Project 'NOTES.txt') -Raw).Trim()
    $info = [ordered]@{ version = $version; file = 'QuarterMileLadder-Windows.zip'; size = $size; sha256 = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLower(); notes = $notes } | ConvertTo-Json -Compress
    $json = Join-Path $Out 'latest.json'
    [IO.File]::WriteAllText($json, $info, (New-Object Text.UTF8Encoding($false)))
    Say ("Done: {0:N0} MB, in Saved\Share." -f ($size / 1MB)) 'Green'
    Say "Try it first: $folder" 'Green'

    if (-not $NoAsk) {
        $repo = (Get-Content -LiteralPath (Join-Path $Extra 'repo.txt') -Raw).Trim()
        $a = Read-Host 'Open the page to post it on now? (Y/N)'
        if ($a -match '^[Yy]') {
            Say "In the browser: drag QuarterMileLadder-Windows.zip AND latest.json into the box, wait for both to finish, then press Publish release." 'Yellow'
            Start-Process "$repo/releases/new?tag=v$version&title=$([uri]::EscapeDataString("$Title $version"))&body=$([uri]::EscapeDataString($notes))"
            Start-Process explorer.exe "/select,`"$zip`""
            # a release without its files looks finished on the page, but nobody's game can find it
            while ($true) {
                $b = Read-Host 'When you have pressed Publish release, press Enter and this window checks it (or type S to skip)'
                if ($b -match '^[Ss]') { break }
                $posted = $null
                try { $reply = Invoke-WebRequest -UseBasicParsing -Uri "$repo/releases/latest/download/latest.json"; $text = $reply.Content; if ($text -is [byte[]]) { $text = [Text.Encoding]::UTF8.GetString($text) }; $posted = $text.TrimStart([char]0xFEFF) | ConvertFrom-Json } catch { }
                if (-not $posted) { Say 'latest.json is not on the newest release yet. On the release page press the pencil (Edit), drag both files in, wait for them to finish, then press Update release.' 'Yellow'; continue }
                if ($posted.version -ne $version) { Say "The page still offers version $($posted.version). Check that the new release is published and marked as the latest." 'Yellow'; continue }
                $there = $false
                try { [void](Invoke-WebRequest -UseBasicParsing -Method Head -Uri "$repo/releases/latest/download/QuarterMileLadder-Windows.zip"); $there = $true } catch { }
                if (-not $there) { Say 'latest.json is there, but QuarterMileLadder-Windows.zip is missing. Add it the same way.' 'Yellow'; continue }
                Say "Version $version is up. Players' games will offer it by themselves." 'Green'
                break
            }
        }
    }
    Finish 0
} catch {
    Say $_.Exception.Message 'Red'
    Finish 1
}
