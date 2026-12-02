param(
    [string]$CMake = 'C:\buildtools\cmake\bin\cmake.exe',
    [string]$Qt = 'C:\buildtools\Qt\5.15.2\mingw81_64',
    [string]$MinGW = 'C:\buildtools\Qt\Tools\mingw810_64',
    [string]$ReleaseDirectory = 'artifacts\releases',
    [string]$SourceDirectory = ''
)
$ErrorActionPreference = 'Stop'
# Keep this resolution identical to build-gui-2.30.2.ps1.
if (-not $SourceDirectory) {
    $SourceDirectory = if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'CMakeLists.txt') -PathType Leaf) {
        $PSScriptRoot
    } else {
        Join-Path $PSScriptRoot 'gui-source\dlt-viewer-2.30.2'
    }
} elseif (-not [System.IO.Path]::IsPathRooted($SourceDirectory)) {
    $SourceDirectory = Join-Path $PSScriptRoot $SourceDirectory
}
$source = [System.IO.Path]::GetFullPath($SourceDirectory).TrimEnd([char[]]'\/')
$build = Join-Path $PSScriptRoot 'artifacts\gui-build-2.30.2-mingw'
$releases = if ([System.IO.Path]::IsPathRooted($ReleaseDirectory)) { $ReleaseDirectory } else { Join-Path $PSScriptRoot $ReleaseDirectory }
$releases = [System.IO.Path]::GetFullPath($releases).TrimEnd([char[]]'\/')
$name = 'dlt-viewer-2.30.2-custom-win64'
$stage = Join-Path $releases $name
$sourceStage = Join-Path $releases 'dlt-viewer-2.30.2-custom-source'
$binaryZip = Join-Path $releases "$name.zip"
$sourceZip = Join-Path $releases 'dlt-viewer-2.30.2-custom-source.zip'
$hashReport = Join-Path $releases 'SHA256.json'
# Check ALL outputs before tests or installation, not after creating a partial release.
foreach ($output in @($stage, $sourceStage, $binaryZip, $sourceZip, $hashReport)) {
    if (Test-Path -LiteralPath $output) { throw "Refusing to overwrite existing release output: $output" }
}

# Baseline native root files only; never enumerate/copy the whole checkout root.
$nativeRootFiles = @(
    '.clang-format', '.gitattributes', '.gitignore', 'AUTHORS',
    'build_config.bat', 'build_sdk_windows_arm_qt6_MSVC_cmake.bat',
    'build_sdk_windows_qt6_MSVC_cmake.bat', 'build_sdk_windows_qt6_MSVC_cmake_interactive.bat',
    'build_viewer_debs.sh', 'build_viewer_debs_noble.sh',
    'CMakeLists.txt', 'CMakePresets.json', 'INSTALL.md', 'LICENSE.txt', 'MPL.txt',
    'README.md', 'README_Parser.txt', 'ReleaseNotes_Parser.txt', 'ReleaseNotes_Viewer.txt', 'qt.conf'
)
$nativeDirectories = @('commander', 'doc', 'filters', 'noble', 'parser', 'plugin', 'qdlt', 'scripts', 'sdk', 'src')
$publicFiles = @('dlt_cli.py', 'dlt-cli.ps1', 'README.md', 'AGENTS.md', 'AI_AGENT_GUIDE.md', 'CLI_GUIDE.md', 'QUICK_START.md', 'DATA_HANDLING.md', 'GUI_RELEASE_2.30.2.md', 'THIRD_PARTY_NOTICES.md', '.gitignore')
$scriptFiles = @('build-gui-2.30.2.ps1', 'package-gui-2.30.2.ps1')

function Test-ExcludedDirectory {
    param([string]$Name)
    return $Name -match '^(\.git|\.cache|cache|artifacts|build|buildlib|__pycache__|\.pytest_cache|\.mypy_cache|\.ruff_cache|\.venv|venv|node_modules|CMakeFiles|release|releases|debtmp|\.idea|\.vs|\.settings)$|^(cmake-build|gui-build|build)[-_]'
}

function Assert-PublicFile {
    param([System.IO.FileInfo]$File, [string]$Relative, [switch]$SourceArchive)
    if ($File.Attributes -band [System.IO.FileAttributes]::ReparsePoint) { throw "Refusing linked staging input: $Relative" }
    # Only these two source fixtures may contain DLT/FIBEX data.
    if ($Relative -eq 'tests/nonverbose.fibex') { return }
    if ($SourceArchive -and $Relative -eq 'gui-source/dlt-viewer-2.30.2/qdlt/tests/testfile.dlt' -and $File.Length -eq 71) { return }
    if ($File.Extension -in '.dlt', '.jsonl', '.fibex', '.pyc', '.pyo', '.pcap', '.pcapng', '.mf4') {
        throw "Private/generated data found in staging input; do not distribute: $Relative"
    }
    foreach ($part in ($Relative -split '/' | Select-Object -SkipLast 1)) {
        if (Test-ExcludedDirectory $part) { throw "Private/generated directory found in staging; do not distribute: $Relative" }
    }
}

function Get-NativeSourceFiles {
    param([string]$Directory)
    # Walk only approved native directories and never descend into generated trees.
    # Reject junctions/symlinks so a selected directory cannot escape the source tree.
    $pending = New-Object 'System.Collections.Generic.Stack[string]'
    $pending.Push($Directory)
    while ($pending.Count -gt 0) {
        $current = Get-Item -LiteralPath $pending.Pop() -Force
        if ($current.Attributes -band [System.IO.FileAttributes]::ReparsePoint) { throw "Refusing linked native source: $($current.FullName)" }
        foreach ($entry in (Get-ChildItem -LiteralPath $current.FullName -Force)) {
            if ($entry.PSIsContainer -and (Test-ExcludedDirectory $entry.Name)) { continue }
            if ($entry.Attributes -band [System.IO.FileAttributes]::ReparsePoint) { throw "Refusing linked native source: $($entry.FullName)" }
            if ($entry.PSIsContainer) { $pending.Push($entry.FullName) } else { $entry }
        }
    }
}

# Validate selected public inputs before creating output. Unselected root data and
# generated directories are excluded, but private files INSIDE selected inputs fail.
foreach ($path in @($CMake, (Join-Path $MinGW 'bin\objdump.exe'), (Join-Path $Qt 'bin\Qt5Svg.dll'), (Join-Path $build 'CMakeCache.txt'), (Join-Path $build 'bin\dlt-column-filter-tests.exe'), (Join-Path $build 'bin\dlt-header-paint-tests.exe'))) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing package input: $path" }
}
$homeLine = @(Get-Content -LiteralPath (Join-Path $build 'CMakeCache.txt') | Where-Object { $_ -like 'CMAKE_HOME_DIRECTORY:INTERNAL=*' })
if ($homeLine.Count -ne 1) { throw 'Cannot determine build source; rebuild before packaging' }
$buildSource = [System.IO.Path]::GetFullPath($homeLine[0].Substring('CMAKE_HOME_DIRECTORY:INTERNAL='.Length)).TrimEnd([char[]]'\/')
if ($buildSource -ne $source) { throw "Build source does not match SourceDirectory; rebuild before packaging: $buildSource" }
$sourceInputs = New-Object 'System.Collections.Generic.List[object]'
foreach ($file in $nativeRootFiles) {
    $inputFile = Get-Item -LiteralPath (Join-Path $source $file) -Force
    if ($inputFile.PSIsContainer) { throw "Expected native source file: $file" }
    Assert-PublicFile -File $inputFile -Relative "gui-source/dlt-viewer-2.30.2/$file" -SourceArchive
    $sourceInputs.Add([pscustomobject]@{ File = $inputFile; Relative = $file })
}
foreach ($directory in $nativeDirectories) {
    if (-not (Test-Path -LiteralPath (Join-Path $source $directory) -PathType Container)) { throw "Missing native source directory: $directory" }
    foreach ($inputFile in (Get-NativeSourceFiles (Join-Path $source $directory))) {
        $relative = $inputFile.FullName.Substring($source.Length).TrimStart([char[]]'\/').Replace('\', '/')
        Assert-PublicFile -File $inputFile -Relative "gui-source/dlt-viewer-2.30.2/$relative" -SourceArchive
        $sourceInputs.Add([pscustomobject]@{ File = $inputFile; Relative = $relative })
    }
}
foreach ($file in $publicFiles + $scriptFiles + @('.github\copilot-instructions.md', '.vscode\tasks.json')) {
    $inputFile = Get-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Force
    Assert-PublicFile -File $inputFile -Relative $file.Replace('\', '/')
}
$cliInputs = New-Object 'System.Collections.Generic.List[object]'
foreach ($directory in @('dlt_ai', 'tests', 'examples')) {
    $cliDirectory = Get-Item -LiteralPath (Join-Path $PSScriptRoot $directory) -Force
    if ($cliDirectory.Attributes -band [System.IO.FileAttributes]::ReparsePoint) { throw "Refusing linked CLI source: $directory" }
    # Preserve the adapter's existing top-level .py/.json/synthetic-fixture allowlist.
    # CLI tests/examples stay at archive root, never in the nested native subtree.
    foreach ($inputFile in (Get-ChildItem -LiteralPath $cliDirectory.FullName -File -Force)) {
        $relative = "$directory/$($inputFile.Name)"
        Assert-PublicFile -File $inputFile -Relative $relative
        if ($inputFile.Extension -in '.py', '.json' -or ($directory -eq 'tests' -and $inputFile.Name -eq 'nonverbose.fibex')) {
            $cliInputs.Add([pscustomobject]@{ File = $inputFile; Relative = $relative })
        }
    }
}

$env:PATH = (Join-Path $MinGW 'bin') + ';' + (Join-Path $Qt 'bin') + ';' + $env:PATH
$env:QT_PLUGIN_PATH = Join-Path $Qt 'plugins'
& (Join-Path $build 'bin\dlt-column-filter-tests.exe') -platform offscreen -o (Join-Path $build 'column-filter-tests.txt'),txt
$filterCode = $LASTEXITCODE
if ($filterCode -ne 0) { throw "Column filter tests failed; do not package: $filterCode" }
& (Join-Path $build 'bin\dlt-header-paint-tests.exe') -platform offscreen -o (Join-Path $build 'header-paint-tests.txt'),txt
$paintCode = $LASTEXITCODE
if ($paintCode -ne 0) { throw "Header painting tests failed; do not package: $paintCode" }
& $CMake --install $build --prefix $stage
$installCode = $LASTEXITCODE
if ($installCode -ne 0) { throw "CMake install failed: $installCode" }
# CMake installs required Qt modules/platform plugins. Deploy remaining SVG and
# matching MinGW runtimes explicitly, avoiding windeployqt's path probe.
Copy-Item -LiteralPath (Join-Path $Qt 'bin\Qt5Svg.dll') -Destination $stage
foreach ($file in @('libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll')) {
    Copy-Item -LiteralPath (Join-Path $MinGW "bin\$file") -Destination $stage
}
Get-ChildItem -LiteralPath (Join-Path $Qt 'plugins\imageformats') -File -Filter '*.dll' |
    Where-Object { $_.Name -notmatch 'd\.dll$' } |
    Copy-Item -Destination (Join-Path $stage 'imageformats') -Force
Copy-Item -LiteralPath (Join-Path $source 'qt.conf') -Destination $stage
Get-ChildItem -LiteralPath $stage -Recurse -File | Where-Object { $_.Extension -in '.exe', '.dll' } | ForEach-Object {
    $imports = & (Join-Path $MinGW 'bin\objdump.exe') -p $_.FullName
    $inspectCode = $LASTEXITCODE
    if ($inspectCode -ne 0) { throw "Cannot inspect deployed runtime dependencies: $inspectCode" }
    foreach ($line in $imports) {
        if ($line -match 'DLL Name:\s+((?:Qt5|libgcc|libstdc|libwinpthread|libqdlt)[^\s]+\.dll)') {
            if (-not (Test-Path -LiteralPath (Join-Path $stage $Matches[1]) -PathType Leaf)) { throw "Missing runtime import: $($Matches[1])" }
        }
    }
}
foreach ($file in @('libqdlt.dll', 'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll')) {
    if (-not (Test-Path -LiteralPath (Join-Path $stage $file) -PathType Leaf)) { throw "Required runtime missing: $file" }
}
$version = (Get-Item -LiteralPath (Join-Path $stage 'dlt-viewer.exe')).VersionInfo.FileVersion
if ($version -ne '2.30.2.0') { throw "Unexpected Viewer version: $version" }
foreach ($file in $publicFiles + $scriptFiles) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $stage }
New-Item -ItemType Directory -Path (Join-Path $stage '.github') | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '.github\copilot-instructions.md') -Destination (Join-Path $stage '.github')
New-Item -ItemType Directory -Path (Join-Path $stage 'licenses\Qt') | Out-Null
Copy-Item -LiteralPath (Join-Path $MinGW 'licenses\gcc\COPYING3') -Destination (Join-Path $stage 'licenses\Qt\GPL-3.0.txt')
Copy-Item -LiteralPath (Join-Path $MinGW 'licenses\gcc\COPYING3.LIB') -Destination (Join-Path $stage 'licenses\Qt\LGPL-3.0.txt')
foreach ($directory in @('gcc', 'mingw-w64', 'winpthreads')) {
    Copy-Item -LiteralPath (Join-Path $MinGW "licenses\$directory") -Destination (Join-Path $stage 'licenses') -Recurse
}
foreach ($file in @('LICENSE.txt', 'MPL.txt', 'ReleaseNotes_Viewer.txt')) {
    Copy-Item -LiteralPath (Join-Path $source $file) -Destination $stage
}
foreach ($directory in @('dlt_ai', 'tests', 'examples')) { New-Item -ItemType Directory -Path (Join-Path $stage $directory) | Out-Null }
foreach ($inputFile in $cliInputs) { Copy-Item -LiteralPath $inputFile.File.FullName -Destination (Join-Path $stage $inputFile.Relative) }

# Always retain ZIP's nested native layout, even when SourceDirectory is checkout root.
$nativeStage = Join-Path $sourceStage 'gui-source\dlt-viewer-2.30.2'
New-Item -ItemType Directory -Path $nativeStage | Out-Null
foreach ($directory in $nativeDirectories) { New-Item -ItemType Directory -Path (Join-Path $nativeStage $directory) | Out-Null }
foreach ($inputFile in $sourceInputs) {
    $destination = Join-Path $nativeStage $inputFile.Relative
    New-Item -ItemType Directory -Path (Split-Path $destination) -Force | Out-Null
    Copy-Item -LiteralPath $inputFile.File.FullName -Destination $destination
}
foreach ($file in $publicFiles + $scriptFiles + @('LICENSE.txt', 'MPL.txt', 'ReleaseNotes_Viewer.txt')) {
    Copy-Item -LiteralPath (Join-Path $stage $file) -Destination $sourceStage
}
foreach ($directory in @('dlt_ai', 'tests', 'examples', '.github', 'licenses')) {
    Copy-Item -LiteralPath (Join-Path $stage $directory) -Destination $sourceStage -Recurse
}
New-Item -ItemType Directory -Path (Join-Path $sourceStage '.vscode') | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '.vscode\tasks.json') -Destination (Join-Path $sourceStage '.vscode')
# Final independent scan includes installed files, dot-files and license trees.
# No ZIP or hash report is produced if any private/generated data is discovered.
foreach ($root in @($stage, $sourceStage)) {
    foreach ($entry in (Get-ChildItem -LiteralPath $root -Recurse -Force)) {
        $relative = $entry.FullName.Substring($root.Length).TrimStart([char[]]'\/').Replace('\', '/')
        if ($entry.Attributes -band [System.IO.FileAttributes]::ReparsePoint) { throw "Linked content found in staging; do not distribute: $relative" }
        if ($entry.PSIsContainer) {
            if (Test-ExcludedDirectory $entry.Name) { throw "Private/generated directory found in staging; do not distribute: $relative" }
        } else {
            Assert-PublicFile -File $entry -Relative $relative -SourceArchive:($root -eq $sourceStage)
        }
    }
}
foreach ($output in @($binaryZip, $sourceZip, $hashReport)) {
    if (Test-Path -LiteralPath $output) { throw "Refusing to overwrite existing release output: $output" }
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
# Unlike Compress-Archive, include hidden dot-files needed by source/tests.
[System.IO.Compression.ZipFile]::CreateFromDirectory($stage, $binaryZip, [System.IO.Compression.CompressionLevel]::Optimal, $true)
[System.IO.Compression.ZipFile]::CreateFromDirectory($sourceStage, $sourceZip, [System.IO.Compression.CompressionLevel]::Optimal, $true)
$hashes = Get-FileHash -LiteralPath $binaryZip, $sourceZip -Algorithm SHA256 |
    Select-Object @{Name='File';Expression={Split-Path $_.Path -Leaf}}, Hash |
    ConvertTo-Json
# CreateNew is exclusive: an old SHA256 report is never truncated or replaced.
$hashStream = [System.IO.File]::Open($hashReport, [System.IO.FileMode]::CreateNew, [System.IO.FileAccess]::Write, [System.IO.FileShare]::None)
try {
    $writer = New-Object System.IO.StreamWriter($hashStream, (New-Object System.Text.UTF8Encoding($true)))
    try { $writer.WriteLine($hashes) } finally { $writer.Dispose() }
} finally { $hashStream.Dispose() }
Write-Output "Portable release: $binaryZip"
Write-Output "Corresponding source: $sourceZip"