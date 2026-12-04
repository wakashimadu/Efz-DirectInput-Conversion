[CmdletBinding()]
param([string]$Generator)
$ErrorActionPreference = 'Stop'
$build = Join-Path $PSScriptRoot 'build'
$configure = @('-S', $PSScriptRoot, '-B', $build, '-A', 'Win32', '-DEFZ_BUILD_TESTS=ON')
if ($Generator) { $configure += @('-G', $Generator) }
& cmake @configure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& ctest --test-dir $build -C Release --output-on-failure
exit $LASTEXITCODE
