param(
    [string]$Executable,
    [string]$QtBin
)

$ErrorActionPreference = 'Stop'
$exeName = 'MonsterHunterCrownTracker.exe'
$staging = $null

try {
    if ($Executable) {
        $build = Get-Item -LiteralPath $Executable
    } else {
        $buildRoot = Join-Path $PSScriptRoot 'build'
        if (!(Test-Path -LiteralPath $buildRoot -PathType Container)) {
            throw 'No build folder found. Build the tracker in Qt Creator first, or pass the executable path.'
        }
        $build = Get-ChildItem -LiteralPath $buildRoot -Recurse -File -Filter $exeName |
            Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
    }
    if (!$build -or $build.PSIsContainer -or $build.Name -ne $exeName) {
        throw "Could not find $exeName. Build the tracker first, or pass the executable path."
    }

    if (!$QtBin) {
        # The generated Makefile identifies the kit that built this executable, not whichever Qt is on PATH.
        foreach ($directory in @($build.DirectoryName, (Split-Path -Parent $build.DirectoryName))) {
            $makefile = Join-Path $directory 'Makefile'
            if (Test-Path -LiteralPath $makefile -PathType Leaf) {
                $qmake = Select-String -LiteralPath $makefile -Pattern '^\s*QMAKE\s*=\s*(.+)$' | Select-Object -First 1
                if ($qmake) {
                    $QtBin = Split-Path -Parent $qmake.Matches[0].Groups[1].Value.Trim().Trim('"')
                    break
                }
            }
        }
        if (!$QtBin) {
            throw 'Could not determine the build kit. Pass the executable path and its Qt bin directory.'
        }
    }
    $QtBin = (Get-Item -LiteralPath $QtBin).FullName
    $deploy = Join-Path $QtBin 'windeployqt.exe'
    if (!(Test-Path -LiteralPath $deploy -PathType Leaf)) {
        throw "windeployqt.exe not found in '$QtBin'. Use the Qt kit that built the executable."
    }

    $dist = Join-Path $PSScriptRoot 'dist'
    New-Item -ItemType Directory -Path $dist -Force | Out-Null
    $destination = Join-Path $dist ('MonsterHunterCrownTracker-portable-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
    # Publish only after staging succeeds; never add files to the original build directory.
    $staging = Join-Path $dist ('.staging-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $staging | Out-Null
    $portableExe = Join-Path $staging $exeName
    Copy-Item -LiteralPath $build.FullName -Destination $portableExe
    Write-Host "Packaging $($build.FullName)"
    $env:PATH = "$QtBin;$env:PATH"
    & $deploy --compiler-runtime $portableExe
    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt failed (exit code $LASTEXITCODE)."
    }
    foreach ($plugin in @('platforms\qwindows*.dll', 'imageformats\qsvg*.dll')) {
        if (!(Test-Path -Path (Join-Path $staging $plugin) -PathType Leaf)) {
            throw "Deployment did not include $plugin."
        }
    }
    Move-Item -LiteralPath $staging -Destination $destination
    $staging = $null
    Write-Host "Portable executable: $(Join-Path $destination $exeName)"
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
} finally {
    if ($staging -and (Test-Path -LiteralPath $staging)) {
        Remove-Item -LiteralPath $staging -Recurse -Force
    }
}
