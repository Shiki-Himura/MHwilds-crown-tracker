$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$temp = [IO.Directory]::CreateDirectory([IO.Path]::Combine([IO.Path]::GetTempPath(), [guid]::NewGuid().ToString()))
$script = Join-Path $PSScriptRoot '..\install-weaknessindicator.ps1'
$encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes([IO.File]::ReadAllText($script)))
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
    $start = [Diagnostics.ProcessStartInfo]::new($powershell, "-NoProfile -NonInteractive -EncodedCommand $encoded")
    $start.UseShellExecute = $false
    $start.RedirectStandardError = $true
    $start.RedirectStandardOutput = $true
    $start.EnvironmentVariables['MHW_INSTALL_FOLDER'] = $game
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
$dll = Join-Path $game 'dinput8.dll'
$installed = Join-Path $game 'reframework\autorun\fixture.lua'
try {
    [void][IO.Directory]::CreateDirectory($game)
    Assert-Step 0 '' 1 'does not contain MonsterHunterWilds.exe'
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
    Assert-Step 0 '' 0 ''
    if ([IO.File]::Exists((Join-Path $game 'not-installed.txt'))) { throw 'Unexpected REFramework file copied.' }
    $traversal = New-FixtureZip @($fixture, @{Name='../outside.txt'; Bytes=$dummy})
    Assert-Step 2 $traversal 1 'Unsafe archive path'
    $link = New-FixtureZip @($fixture, @{Name='unsafe'; Bytes=$dummy; Attributes=(0xA000 -shl 16)})
    Assert-Step 2 $link 1 'link or special entry'
    if ([IO.File]::Exists($installed) -or [IO.File]::Exists((Join-Path $temp.FullName 'outside.txt'))) {
        throw 'Archive validation did not precede writes.'
    }
    $junction = Join-Path $game 'junction'
    New-Item -ItemType Junction -Path $junction -Target $temp.FullName | Out-Null
    try {
        $redirected = New-FixtureZip @(@{Name='junction/outside.txt'; Bytes=$dummy})
        Assert-Step 2 $redirected 1 'Links and junctions are not allowed'
        if ([IO.File]::Exists((Join-Path $temp.FullName 'outside.txt'))) { throw 'Wrote through a junction.' }
    } finally { [IO.Directory]::Delete($junction) }
    Assert-Step 2 $mod 0 ''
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
    'Installer fixture checks passed.'
} finally {
    $temp.Delete($true)
}
