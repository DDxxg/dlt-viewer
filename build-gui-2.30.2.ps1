param(
    [string]$CMake = 'C:\buildtools\cmake\bin\cmake.exe',
    [string]$Qt = 'C:\buildtools\Qt\5.15.2\mingw81_64',
    [string]$MinGW = 'C:\buildtools\Qt\Tools\mingw810_64',
    [ValidateRange(1, 1024)][int]$Jobs = 4,
    [string]$SourceDirectory = ''
)
$ErrorActionPreference = 'Stop'
# A checkout has native sources at its root; the source ZIP keeps the nested layout.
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
foreach ($path in @($CMake, (Join-Path $Qt 'bin\qmake.exe'), (Join-Path $MinGW 'bin\gcc.exe'), (Join-Path $MinGW 'bin\g++.exe'), (Join-Path $MinGW 'bin\mingw32-make.exe'), (Join-Path $source 'CMakeLists.txt'))) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing build input: $path" }
}
$env:PATH = (Join-Path $MinGW 'bin') + ';' + (Join-Path $Qt 'bin') + ';' + (Split-Path $CMake) + ';' + $env:PATH
$Qt = $Qt.Replace('\', '/')
$MinGW = $MinGW.Replace('\', '/')
$env:QT_PLUGIN_PATH = "$Qt/plugins"
$stage = (Join-Path $PSScriptRoot 'artifacts\releases\dlt-viewer-2.30.2-custom-win64').Replace('\', '/')
& $CMake -S $source -B $build -G 'MinGW Makefiles' "-DCMAKE_PREFIX_PATH=$Qt" "-DCMAKE_C_COMPILER=$MinGW/bin/gcc.exe" "-DCMAKE_CXX_COMPILER=$MinGW/bin/g++.exe" "-DCMAKE_MAKE_PROGRAM=$MinGW/bin/mingw32-make.exe" "-DCMAKE_INSTALL_PREFIX=$stage" -DCMAKE_BUILD_TYPE=Release -DDLT_INSTALL_SDK=OFF -DDLT_COLUMN_FILTER_TESTS=ON
$configureCode = $LASTEXITCODE
if ($configureCode -ne 0) { throw "GUI configure failed: $configureCode" }
& $CMake --build $build --parallel $Jobs
$buildCode = $LASTEXITCODE
if ($buildCode -ne 0) { throw "GUI build failed: $buildCode" }
& (Join-Path $build 'bin\dlt-column-filter-tests.exe') -platform offscreen
$filterCode = $LASTEXITCODE
if ($filterCode -ne 0) { throw "Column filter tests failed; do not package: $filterCode" }
& (Join-Path $build 'bin\dlt-header-paint-tests.exe') -platform offscreen
$paintCode = $LASTEXITCODE
if ($paintCode -ne 0) { throw "Header painting tests failed; do not package: $paintCode" }
Write-Output "GUI build and offline tests passed: $build"