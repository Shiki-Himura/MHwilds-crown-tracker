$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
$limit = 128MB

function Get-SafeAttributes([string]$path) {
    try {
        $attributes = [IO.File]::GetAttributes($path)
    } catch [IO.FileNotFoundException], [IO.DirectoryNotFoundException] {
        return $null
    }
    if ($attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Links and junctions are not allowed: $path"
    }
    return $attributes
}

function Assert-SafeDirectory([string]$path, [bool]$create) {
    $parent = [IO.Directory]::GetParent($path)
    if ($null -ne $parent) { Assert-SafeDirectory $parent.FullName $create }
    $attributes = Get-SafeAttributes $path
    if ($null -eq $attributes -and $create) {
        [void][IO.Directory]::CreateDirectory($path)
        $attributes = Get-SafeAttributes $path
    }
    if ($null -ne $attributes -and -not ($attributes -band [IO.FileAttributes]::Directory)) {
        throw "Expected a directory: $path"
    }
}

function Assert-NoReparseParents([string]$path) {
    $current = [IO.Path]::GetFullPath($path)
    while (-not [string]::IsNullOrEmpty($current)) {
        $attributes = Get-SafeAttributes $current
        if ($null -ne $attributes -and ($attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Links and junctions are not allowed: $current"
        }
        $parent = [IO.Directory]::GetParent($current)
        if ($null -eq $parent) { break }
        $current = $parent.FullName
    }
}

function Test-Framework([string]$path) {
    $attributes = Get-SafeAttributes $path
    if ($null -eq $attributes) { return $false }
    if ($attributes -band [IO.FileAttributes]::Directory) { return $false }
    $file = [IO.FileInfo]::new($path)
    if ($file.Length -lt 64 -or $file.Length -gt $limit) { return $false }
    $bytes = [IO.File]::ReadAllBytes($path)
    $offset = [BitConverter]::ToInt32($bytes, 60)
    if ($bytes[0] -ne 77 -or $bytes[1] -ne 90 -or $offset -lt 64 -or
        $offset -gt $bytes.Length - 6 -or [BitConverter]::ToInt32($bytes, $offset) -ne 17744 -or
        [BitConverter]::ToUInt16($bytes, $offset + 4) -ne 0x8664) { return $false }
    return [Text.Encoding]::ASCII.GetString($bytes).Contains('REFramework initialized')
}

function Get-SafeEntryName($entry) {
    $name = $entry.FullName.Replace('\', '/')
    $kind = ($entry.ExternalAttributes -shr 16) -band 0xF000
    if (($entry.ExternalAttributes -band 0x400) -or ($kind -notin (0, 0x4000, 0x8000))) {
        throw "Archive contains a link or special entry: $name"
    }
    foreach ($part in ($name.TrimEnd('/') -split '/')) {
        if ($part -eq '' -or $part -match '[\x00-\x1f<>:"|?*]|[ .]$' -or
            $part -match '^(CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|COM[0-9\u00b9\u00b2\u00b3]|LPT[0-9\u00b9\u00b2\u00b3])(\s*\.|$)') {
            throw "Unsafe archive path: $name"
        }
    }
    if ($name.EndsWith('/') -or $kind -eq 0x4000 -or ($entry.ExternalAttributes -band 0x10)) {
        return $null
    }
    return $name
}

function Assert-Compatible($file) {
    Assert-SafeDirectory ([IO.Path]::GetDirectoryName($file.Target)) $false
    $attributes = Get-SafeAttributes $file.Target
    if ($null -eq $attributes) { return $false }
    if (($attributes -band [IO.FileAttributes]::Directory) -or
        (Get-FileHash -LiteralPath $file.Target -Algorithm SHA256).Hash -ne $file.Hash) {
        throw "An existing file does not match the archive and was not overwritten: $($file.Target)"
    }
    return $true
}

function Expand-RarArchive([string]$archivePath, [string]$destination) {
    $candidates = @(
        (Join-Path $env:ProgramFiles '7-Zip\7z.exe'),
        (Join-Path ${env:ProgramFiles(x86)} '7-Zip\7z.exe'),
        (Join-Path $env:ProgramFiles 'WinRAR\UnRAR.exe'),
        (Join-Path ${env:ProgramFiles(x86)} 'WinRAR\UnRAR.exe')
    ) | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) }
    if (-not $candidates) { throw 'RAR extraction requires 7-Zip or WinRAR. Install one, then select the RAR again.' }
    $extractor = $candidates[0]
    if ([IO.Path]::GetFileName($extractor) -ieq '7z.exe') {
        $arguments = 'x -y "-o{0}" -- "{1}"' -f $destination, $archivePath
    } else {
        $arguments = 'x -o+ -inul "{0}" "{1}\"' -f $archivePath, $destination.TrimEnd('\')
    }
    $process = Start-Process -FilePath $extractor -ArgumentList $arguments -Wait -PassThru -NoNewWindow
    if ($process.ExitCode -ne 0) { throw "RAR extraction failed (exit code $($process.ExitCode))." }
}

$stage = $null
$zip = $null
$code = 0
try {
    $gameRoot = [IO.Path]::GetFullPath($env:MHW_INSTALL_FOLDER)
    Assert-SafeDirectory $gameRoot $false
    $step = $env:MHW_INSTALL_STEP
    $root = if ($step -eq '2') { [IO.Path]::GetFullPath($env:MHW_MOD_FOLDER) } else { $gameRoot }
    Assert-SafeDirectory $root $false
    $framework = [IO.Path]::Combine($gameRoot, 'dinput8.dll')
    if ($step -eq '0') {
        $reframeworkDir = [IO.Path]::Combine($gameRoot, 'reframework')
        $dirAttributes = Get-SafeAttributes $reframeworkDir
        if ($null -ne $dirAttributes -and ($dirAttributes -band [IO.FileAttributes]::Directory) -and (Test-Framework $framework)) { exit 0 }
        if ($null -eq $dirAttributes -and $null -eq (Get-SafeAttributes $framework)) { exit 2 }
        if ($null -eq $dirAttributes -and $null -ne (Get-SafeAttributes $framework)) {
            throw 'An existing dinput8.dll could not be verified as REFramework. It was not overwritten.'
        }
        throw 'REFramework files are present but could not be verified safely. They were not overwritten.'
    }
    if ($step -notin ('1', '2')) { throw 'Unknown installer step.' }
    if ($step -eq '2' -and $env:MHW_PREVIEW_ONLY -ne '1' -and -not (Test-Framework $framework)) {
        [Console]::Error.WriteLine('REFramework is missing or could not be verified. Check or install it first.')
        exit 3
    }
    $archive = [IO.FileInfo]::new($env:MHW_INSTALL_ARCHIVE)
    if (-not $archive.Exists -or $archive.Length -gt $limit) { throw 'The ZIP is missing or exceeds 128 MiB.' }
    $stage = [IO.Directory]::CreateDirectory([IO.Path]::Combine([IO.Path]::GetTempPath(), [guid]::NewGuid().ToString()))
    if ($step -eq '2' -and $archive.Extension -ieq '.rar') {
        Expand-RarArchive $archive.FullName $stage.FullName
        $extracted = @(Get-ChildItem -LiteralPath $stage.FullName -Recurse -File -Force)
        if ($extracted.Count -gt 2048) { throw 'The RAR contains too many files.' }
        $expandedSize = 0L
        foreach ($item in $extracted) {
            $expandedSize += $item.Length
            if ($expandedSize -gt $limit) { throw 'The unpacked RAR exceeds 128 MiB.' }
        }
        # RAR extraction is staged first; rebuild a ZIP from regular files so the
        # common path validator and collision handling are used below.
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $normalizedArchive = [IO.Path]::Combine([IO.Path]::GetTempPath(), ([guid]::NewGuid().ToString() + '.zip'))
        [IO.Compression.ZipFile]::CreateFromDirectory($stage.FullName, $normalizedArchive)
        $archive = [IO.FileInfo]::new($normalizedArchive)
        $stage.Delete($true)
        $stage = [IO.Directory]::CreateDirectory([IO.Path]::Combine([IO.Path]::GetTempPath(), [guid]::NewGuid().ToString()))
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::OpenRead($archive.FullName)
    if ($zip.Entries.Count -gt 2048) { throw 'The archive contains too many entries.' }
    $files = [Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
    $prefix = $root.TrimEnd('\') + '\'
    $total = 0L
    $hasModPayload = $false
    foreach ($entry in $zip.Entries) {
        $name = Get-SafeEntryName $entry
        if ($null -eq $name -or ($step -eq '1' -and $name -ine 'dinput8.dll')) { continue }
        if ($step -eq '2' -and $name -in ('dinput8.dll', 'MonsterHunterWilds.exe')) {
            throw "The mod ZIP contains an unexpected game or REFramework file: $name"
        }
        $destination = $name
        if ($step -eq '2') {
            $isPak = $name.EndsWith('.pak', [StringComparison]::OrdinalIgnoreCase)
            if ($isPak) {
                $destination = [IO.Path]::Combine('pak_mods', [IO.Path]::GetFileName($name))
            }
            if ($entry.Length -gt 0 -and ($isPak -or ($name -like 'reframework/autorun/*.lua'))) {
                $hasModPayload = $true
            }
        }
        $target = [IO.Path]::GetFullPath([IO.Path]::Combine($root, $destination))
        if (-not $target.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) {
            throw "Unsafe archive path: $name"
        }
        if ($files.ContainsKey($target)) {
            throw "ZIP contains a duplicate archive path after mapping '$name' to '$destination'."
        }
        $total += $entry.Length
        if ($total -gt $limit) { throw 'The unpacked ZIP exceeds 128 MiB.' }
        $staged = [IO.Path]::Combine($stage.FullName, $files.Count.ToString())
        $inputStream = $entry.Open()
        try {
            $output = [IO.File]::Open($staged, [IO.FileMode]::CreateNew)
            try {
                $buffer = [byte[]]::new(65536)
                $written = 0L
                while (($count = $inputStream.Read($buffer, 0, $buffer.Length)) -gt 0) {
                    $written += $count
                    if ($written -gt $entry.Length) { throw "ZIP entry exceeds its declared length: $name" }
                    $output.Write($buffer, 0, $count)
                }
                if ($written -ne $entry.Length) { throw "ZIP entry is incomplete: $name" }
            } finally { $output.Dispose() }
        } finally { $inputStream.Dispose() }
        $files.Add($target, @{ Target = $target; Source = $name; Staged = $staged; Hash = (Get-FileHash -LiteralPath $staged).Hash })
    }
    if ($step -eq '2' -and -not $hasModPayload) {
        throw 'The WeaknessIndicator ZIP does not contain a non-empty .pak or a Lua script under reframework/autorun.'
    }
    if ($files.Count -eq 0 -or $total -eq 0) { throw 'The ZIP does not contain the files needed for this step.' }
    if ($step -eq '1' -and -not $files.ContainsKey($framework)) {
        throw 'The REFramework ZIP does not contain dinput8.dll at its root.'
    }
    if ($step -eq '1' -and -not (Test-Framework ($files[$framework].Staged))) {
        throw 'The downloaded dinput8.dll could not be verified as REFramework.'
    }
    foreach ($file in $files.Values) {
        Assert-NoReparseParents ([IO.Path]::GetDirectoryName($file.Target))
        $parent = [IO.Directory]::GetParent($file.Target)
        while ($null -ne $parent -and $parent.FullName.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase)) {
            if ($files.ContainsKey($parent.FullName)) { throw "ZIP contains conflicting file and directory paths: $($parent.FullName)" }
            $parent = $parent.Parent
        }
    }
    foreach ($file in $files.Values) { [void](Assert-Compatible $file) }
    if ($env:MHW_PREVIEW_ONLY -eq '1') {
        $lines = [Collections.Generic.List[string]]::new()
        if (Test-Framework $framework) {
            $lines.Add('REFramework: installed and verified.')
        } else {
            $lines.Add('REFramework: missing; it will be downloaded and installed first.')
        }
        $lines.Add('Recognized mod files:')
        foreach ($file in $files.Values) {
            $relative = $file.Target.Substring($prefix.Length)
            $size = ([IO.FileInfo]::new($file.Staged)).Length
            $lines.Add(('  {0} -> {1} ({2:N0} bytes)' -f $file.Source, $relative, $size))
        }
        [IO.File]::WriteAllLines($env:MHW_PREVIEW_REPORT, $lines, [Text.UTF8Encoding]::new($false))
        exit 0
    }
    $completed = 0
    foreach ($file in $files.Values) {
        Assert-SafeDirectory ([IO.Path]::GetDirectoryName($file.Target)) $true
        if (-not (Assert-Compatible $file)) {
            [IO.File]::Copy($file.Staged, $file.Target, $false)
        }
        if (-not (Assert-Compatible $file)) { throw "An installed file is missing: $($file.Target)" }
        $completed++
        [Console]::WriteLine([int](100 * $completed / $files.Count))
    }
    if ($step -eq '1' -and -not (Test-Framework $framework)) { throw 'REFramework could not be verified after installation.' }
    if ($step -eq '1') {
        $reframeworkDir = [IO.Path]::Combine($gameRoot, 'reframework')
        Assert-SafeDirectory $reframeworkDir $true
    }
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    $code = 1
} finally {
    if ($null -ne $zip) { $zip.Dispose() }
    if ($null -ne $stage) {
        try {
            foreach ($file in $stage.GetFiles()) { $file.Delete() }
            $stage.Delete()
        } catch {
            [Console]::Error.WriteLine("Could not clean up temporary files: $($_.Exception.Message)")
            $code = 1
        }
    }
}
exit $code
