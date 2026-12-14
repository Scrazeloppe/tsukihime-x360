# make-god.ps1 - turns YOUR OWN copy of Tsukihime (Mirror Moon English release) into an
# Xbox 360 Games on Demand (GOD) package for Aurora, using the ONScripter-EN port in this kit.
#
# Usage: drag your game folder onto Make-GOD.bat (or: make-god.ps1 "C:\path\to\Game")
# Result: output\54534B48  ->  copy that folder to Hdd1:\Content\0000000000000000\ on your RGH 360.
#
# Your game folder is only read, never changed. The package contains your copy of the game:
# keep it for your own console and don't share it.

param([string]$GameDir)

$ErrorActionPreference = 'Stop'
$Kit = Split-Path -Parent $MyInvocation.MyCommand.Path
$TitleId = '54534B48'

function Say($text, $color = 'Gray') { Write-Host $text -ForegroundColor $color }
function Fail($text) { Say ''; Say "ERROR: $text" 'Red'; exit 1 }

Say ''
Say 'Tsukihime for Xbox 360 - make your own GOD package' 'Cyan'
Say '--------------------------------------------------' 'Cyan'

# ---- 1. the game folder ----
if (-not $GameDir) {
    Say 'Drag your game folder onto Make-GOD.bat, or paste its path here.'
    $GameDir = Read-Host 'Game folder'
}
$GameDir = $GameDir.Trim().Trim('"')
if (-not (Test-Path -LiteralPath $GameDir -PathType Container)) { Fail "Not a folder: $GameDir" }
$GameDir = (Resolve-Path -LiteralPath $GameDir).Path

# The Mirror Moon release keeps the game in a 'Game' subfolder; accept its parent too.
$hasScript = { param($d) @('nscript.dat', '0.txt', '00.txt', 'nscript.___') | Where-Object { Test-Path -LiteralPath (Join-Path $d $_) } }
if (-not (& $hasScript $GameDir) -and (Test-Path -LiteralPath (Join-Path $GameDir 'Game'))) {
    $GameDir = Join-Path $GameDir 'Game'
}
Say "Game folder: $GameDir"

if (-not (& $hasScript $GameDir)) {
    Fail "No game script (nscript.dat) in that folder. Pick the folder that holds nscript.dat and arc.sar."
}
$archives = @('arc.sar', 'arc.nsa') | Where-Object { Test-Path -LiteralPath (Join-Path $GameDir $_) }
if (-not $archives) { Fail 'No game archives (arc.sar / arc.nsa) in that folder.' }
if (-not (Test-Path -LiteralPath (Join-Path $GameDir 'CD'))) {
    Say "Warning: no 'CD' folder with the music (track01.ogg ...). The game will run without music." 'Yellow'
}

$xex = Join-Path $Kit 'default.xex'
$xiso = Join-Path $Kit 'tools\extract-xiso\extract-xiso.exe'
$i2g = Join-Path $Kit 'tools\iso2god\iso2god.exe'
foreach ($f in $xex, $xiso, $i2g) { if (-not (Test-Path -LiteralPath $f)) { Fail "Kit file missing: $f (unzip the whole kit)" } }

# ---- 2. room on the disk: a copy of the game, the disc image and the package ----
$gameBytes = (Get-ChildItem -LiteralPath $GameDir -Recurse -File | Measure-Object Length -Sum).Sum
$work = Join-Path $env:TEMP ("tsukihime-god-" + [guid]::NewGuid().ToString('N').Substring(0, 8))
$needGB = [math]::Ceiling($gameBytes * 3 / 1GB * 10) / 10
$tempDrive = Get-PSDrive -Name ($env:TEMP.Substring(0, 1)) -ErrorAction SilentlyContinue
if ($tempDrive -and $tempDrive.Free -lt $gameBytes * 3) {
    Fail ("Not enough free space on {0}: (about {1} GB needed)." -f $tempDrive.Name, $needGB)
}

$out = Join-Path $Kit 'output'
$pkg = Join-Path $out $TitleId
try {
    # ---- 3. copy only what the 360 needs ----
    Say ''
    Say '1/3  Copying the game files (PC programs and saves are left out)...'
    $disc = Join-Path $work 'disc'
    New-Item -ItemType Directory -Force -Path $disc | Out-Null
    $skip = @('*.exe', '*.dll', '*.xex', '*.log', 'save*.dat', 'envdata', '*.sav',
              'NScrllog.dat', 'NScrflog.dat', 'kidoku.dat', 'net_log.txt', 'dbgprint.txt', 'desktop.ini', 'Thumbs.db')
    & robocopy $GameDir $disc /E /NFL /NDL /NJH /NJS /NP /R:1 /W:1 /XF @skip | Out-Null
    if ($LASTEXITCODE -ge 8) { Fail "Copying the game files failed (robocopy code $LASTEXITCODE)." }
    Copy-Item -LiteralPath $xex -Destination (Join-Path $disc 'default.xex')
    $count = (Get-ChildItem -LiteralPath $disc -Recurse -File).Count
    Say ("     {0} files" -f $count)

    # ---- 4. disc image ----
    Say '2/3  Making the disc image...'
    Push-Location $work
    try {
        & $xiso -q -c disc tsukihime.iso
        if ($LASTEXITCODE -ne 0 -or -not (Test-Path 'tsukihime.iso')) { Fail 'extract-xiso could not make the disc image.' }
    } finally { Pop-Location }

    # ---- 5. GOD package ----
    Say '3/3  Converting to Games on Demand...'
    if (Test-Path -LiteralPath $pkg) {
        Say "     Replacing the earlier package in $pkg"
        Remove-Item -LiteralPath $pkg -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    & $i2g --game-title 'Tsukihime' (Join-Path $work 'tsukihime.iso') $out | Out-Null
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $pkg)) { Fail 'iso2god could not make the GOD package.' }
}
finally {
    if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
}

$size = (Get-ChildItem -LiteralPath $pkg -Recurse -File | Measure-Object Length -Sum).Sum
Say ''
Say ("Done! Your GOD package ({0:N0} MB) is in:" -f ($size / 1MB)) 'Green'
Say "  $pkg" 'Green'
Say ''
Say 'To install it:'
Say "  Copy the whole $TitleId folder to  Hdd1:\Content\0000000000000000\  on your 360"
Say '  (FTP, or a USB stick and Aurora''s file manager), then rescan in Aurora.'
Say '  Saves go to Hdd1:\TsukihimeSaves. See README.txt for controls.'
Say ''
Say 'This package contains your copy of the game: keep it for your own console.' 'Yellow'
exit 0
