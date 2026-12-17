$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$temp = [IO.Directory]::CreateDirectory([IO.Path]::Combine([IO.Path]::GetTempPath(), [guid]::NewGuid().ToString()))
$script = Join-Path $PSScriptRoot '..\install-weaknessindicator.ps1'
$powershell = Join-Path $PSHOME 'powershell.exe'
if (-not (Test-Path -LiteralPath $powershell)) {
    $powershell = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
}

function New-FixtureZip($entries) {
    $path = Join-Path $temp.FullName ("fixture-{0}.zip" -f [guid]::NewGuid())
    $zip = [IO.Compression.ZipFile]::Open($path, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($entry in $entries) {
            $item = $zip.CreateEntry($entry.Name)
            if ($entry.ContainsKey('Attributes')) { $item.ExternalAttributes = $entry.Attributes }
            $stream = $item.Open()
            try {
                [byte[]]$bytes = $entry.Bytes
                $stream.Write($bytes, 0, $bytes.Length)
            } finally { $stream.Dispose() }
        }
    } finally { $zip.Dispose() }
    return $path
}

function Assert-Step($step, $archive, $expectedCode, $expectedError) {
    $start = [Diagnostics.ProcessStartInfo]::new($powershell, "-NoProfile -NonInteractive -ExecutionPolicy Bypass -File `"$script`"")
    $start.UseShellExecute = $false
    $start.RedirectStandardError = $true
    $start.RedirectStandardOutput = $true
    $start.EnvironmentVariables['MHW_INSTALL_FOLDER'] = $game
    $start.EnvironmentVariables['MHW_MOD_FOLDER'] = $modDestination
    $start.EnvironmentVariables['MHW_INSTALL_ARCHIVE'] = [string]$archive
    $start.EnvironmentVariables['MHW_INSTALL_STEP'] = [string]$step
    $process = [Diagnostics.Process]::Start($start)
    try {
        $stderr = $process.StandardError.ReadToEndAsync()
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $process.WaitForExit()
        if ($process.ExitCode -ne $expectedCode -or ($expectedError -and $stderr.Result -notlike "*$expectedError*")) {
            throw "Step $step expected exit $expectedCode and '$expectedError', got $($process.ExitCode): $($stderr.Result)"
        }
        if ($expectedCode -eq 0 -and $step -ne 0 -and $stdout.Result.Trim() -notmatch '(?m)^100\r?$') {
            throw "Successful installation did not report completion: $($stdout.Result)"
        }
    } finally { $process.Dispose() }
}

$game = Join-Path $temp.FullName 'game & folder'
$modDestination = $game
$dll = Join-Path $game 'dinput8.dll'
$installed = Join-Path $modDestination 'reframework\autorun\fixture.lua'
$pakFolder = Join-Path $game 'pak_mods'
$nestedPak = @{Name='WeaknessIndicator/pack/Weakness Overlay.PAK'; Bytes=[byte[]](1, 2, 3)}
$packagedPak = @{Name='pak_mods/Extra Overlay.pak'; Bytes=[byte[]](4, 5, 6)}
$rootPak = @{Name='Root Overlay.pak'; Bytes=[byte[]](7, 8, 9)}
try {
    [void][IO.Directory]::CreateDirectory($game)
    [void][IO.Directory]::CreateDirectory($modDestination)
    Assert-Step 0 '' 2 ''
    [IO.File]::WriteAllText((Join-Path $game 'MonsterHunterWilds.exe'), 'fixture, not executable')
    Assert-Step 0 '' 2 ''
    Assert-Step 1 (Join-Path $temp.FullName 'missing.zip') 1 'ZIP is missing'
    [IO.File]::WriteAllText($dll, 'existing unrelated file')
    Assert-Step 0 '' 1 'It was not overwritten'
    if ([IO.File]::ReadAllText($dll) -ne 'existing unrelated file') { throw 'Existing DLL changed.' }
    [IO.File]::Delete($dll)

    $fakePe = [byte[]]::new(120)
    $fakePe[0] = 77
    $fakePe[1] = 90
    $fakePe[60] = 64
    [BitConverter]::GetBytes(17744).CopyTo($fakePe, 64)
    [BitConverter]::GetBytes([uint16]0x8664).CopyTo($fakePe, 68)
    [Text.Encoding]::ASCII.GetBytes('REFramework initialized').CopyTo($fakePe, 75)
    $dummy = [Text.Encoding]::ASCII.GetBytes('fixture, not a script')
    $framework = New-FixtureZip @(@{Name='dinput8.dll'; Bytes=$fakePe}, @{Name='not-installed.txt'; Bytes=$dummy})
    $fixture = @{Name='reframework/autorun/fixture.lua'; Bytes=$dummy}
    $mod = New-FixtureZip @($fixture)
    Assert-Step 2 $mod 3 'Check or install it first'
    Assert-Step 1 $framework 0 ''
    [void][IO.Directory]::CreateDirectory((Join-Path $game 'reframework'))
    Assert-Step 0 '' 0 ''
    if ([IO.File]::Exists((Join-Path $game 'not-installed.txt'))) { throw 'Unexpected REFramework file copied.' }
    $traversal = New-FixtureZip @($fixture, @{Name='../outside.txt'; Bytes=$dummy})
    Assert-Step 2 $traversal 1 'Unsafe archive path'
    $link = New-FixtureZip @($fixture, @{Name='unsafe'; Bytes=$dummy; Attributes=(0xA000 -shl 16)})
    Assert-Step 2 $link 1 'link or special entry'
    if ([IO.File]::Exists($installed) -or [IO.File]::Exists((Join-Path $temp.FullName 'outside.txt'))) {
        throw 'Archive validation did not precede writes.'
    }
    $junction = Join-Path $modDestination 'junction'
    New-Item -ItemType Junction -Path $junction -Target $temp.FullName | Out-Null
    try {
        $redirected = New-FixtureZip @($fixture, @{Name='junction/outside.txt'; Bytes=$dummy})
        Assert-Step 2 $redirected 1 'Links and junctions are not allowed'
        if ([IO.File]::Exists($installed) -or [IO.File]::Exists((Join-Path $temp.FullName 'outside.txt'))) {
            throw 'Junction validation did not precede writes.'
        }
    } finally { [IO.Directory]::Delete($junction) }
    Assert-Step 2 $mod 0 ''
    $rarTool = Join-Path $env:ProgramFiles 'WinRAR\Rar.exe'
    if (Test-Path -LiteralPath $rarTool) {
        $rarSource = Join-Path $temp.FullName 'rar source\reframework\autorun'
        [void][IO.Directory]::CreateDirectory($rarSource)
        [IO.File]::WriteAllBytes((Join-Path $rarSource 'rar-fixture.lua'), $dummy)
        $rarArchive = Join-Path $temp.FullName 'fixture.rar'
        & $rarTool a -r -ep1 $rarArchive (Join-Path $temp.FullName 'rar source\*') | Out-Null
        if ($LASTEXITCODE -ne 0) { throw 'Could not create the RAR fixture.' }
        Assert-Step 2 $rarArchive 0 ''
        $rarInstalled = Join-Path $game 'reframework\autorun\rar-fixture.lua'
        if (-not [IO.File]::Exists($rarInstalled)) { throw 'RAR payload was not installed.' }
    }
    $timestamp = [datetime]::UtcNow.AddDays(-1)
    [IO.File]::SetLastWriteTimeUtc($installed, $timestamp)
    Assert-Step 2 $mod 0 ''
    if ([Math]::Abs(([IO.File]::GetLastWriteTimeUtc($installed) - $timestamp).TotalSeconds) -gt 1) {
        throw 'Matching file was overwritten.'
    }
    [IO.File]::WriteAllText($installed, 'pre-existing user edits')
    $conflict = New-FixtureZip @(@{Name='new.txt'; Bytes=$dummy}, $fixture)
    Assert-Step 2 $conflict 1 'was not overwritten'
    if ([IO.File]::ReadAllText($installed) -ne 'pre-existing user edits' -or
        [IO.File]::Exists((Join-Path $game 'new.txt'))) { throw 'Conflict modified the game folder.' }

    $pakZip = New-FixtureZip @($nestedPak, $packagedPak, $rootPak, @{Name='docs/info.txt'; Bytes=$dummy})
    Assert-Step 2 $pakZip 0 ''
    foreach ($entry in @($nestedPak, $packagedPak, $rootPak)) {
        $target = Join-Path $pakFolder ([IO.Path]::GetFileName($entry.Name))
        if (-not [IO.File]::Exists($target) -or
            [Convert]::ToBase64String([IO.File]::ReadAllBytes($target)) -ne [Convert]::ToBase64String($entry.Bytes)) {
            throw "PAK not placed directly in pak_mods with its original content: $target"
        }
    }
    if ((Get-ChildItem -LiteralPath $pakFolder -Name) -cnotcontains 'Weakness Overlay.PAK' -or
        (Test-Path -LiteralPath (Join-Path $game 'WeaknessIndicator')) -or
        (Test-Path -LiteralPath (Join-Path $game $rootPak.Name)) -or
        -not [IO.File]::Exists((Join-Path $game 'docs\info.txt'))) {
        throw 'PAK mapping changed the filename, retained the original PAK layout, or moved a non-PAK entry.'
    }
    Assert-Step 2 $pakZip 0 ''
    $collision = New-FixtureZip @($nestedPak, @{Name='other/weakness overlay.pak'; Bytes=$nestedPak.Bytes}, @{Name='collision.txt'; Bytes=$dummy})
    Assert-Step 2 $collision 1 'duplicate archive path'
    $pakConflict = New-FixtureZip @(@{Name=$nestedPak.Name; Bytes=$dummy}, @{Name='new.pak'; Bytes=$dummy})
    Assert-Step 2 $pakConflict 1 'was not overwritten'
    if ((Test-Path -LiteralPath (Join-Path $game 'collision.txt')) -or
        (Test-Path -LiteralPath (Join-Path $pakFolder 'new.pak')) -or
        [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $pakFolder 'Weakness Overlay.PAK'))) -ne
            [Convert]::ToBase64String($nestedPak.Bytes)) { throw 'PAK conflict modified the game folder.' }

    $readme = @{Name='readme.txt'; Bytes=$dummy}
    Assert-Step 2 (New-FixtureZip @($readme)) 1 'does not contain'
    Assert-Step 2 (New-FixtureZip @($readme, @{Name='empty.pak'; Bytes=[byte[]]@()})) 1 'does not contain'
    if (Test-Path -LiteralPath (Join-Path $game 'readme.txt')) { throw 'Invalid ZIP wrote documentation.' }

    $unsafePak = New-FixtureZip @($rootPak, @{Name='../unsafe.pak'; Bytes=$dummy})
    Assert-Step 2 $unsafePak 1 'Unsafe archive path'

    $game = Join-Path $temp.FullName 'fresh game'
    [void][IO.Directory]::CreateDirectory($game)
    [IO.File]::WriteAllText((Join-Path $game 'MonsterHunterWilds.exe'), 'fixture, not executable')
    [IO.File]::WriteAllBytes((Join-Path $game 'dinput8.dll'), $fakePe)
    $fileDirectoryConflict = New-FixtureZip @(@{Name='pak_mods'; Bytes=$dummy}, $nestedPak)
    Assert-Step 2 $fileDirectoryConflict 1 'conflicting file and directory paths'
    $pakJunction = Join-Path $temp.FullName 'fresh game\pak_mods'
    New-Item -ItemType Junction -Path $pakJunction -Target $temp.FullName | Out-Null
    try {
        Assert-Step 2 $pakZip 1 'Links and junctions are not allowed'
        if ([IO.File]::Exists((Join-Path $temp.FullName 'Weakness Overlay.PAK'))) { throw 'Wrote through the PAK junction.' }
    } finally { [IO.Directory]::Delete($pakJunction) }
    'Installer fixture checks passed.'
} finally {
    $temp.Delete($true)
}
