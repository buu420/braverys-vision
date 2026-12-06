[CmdletBinding()]
param([ValidateSet('Release','Debug')][string]$Configuration='Release')
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$readerRepo=(Resolve-Path (Join-Path $PSScriptRoot '..')).ProviderPath
$readerBuild=Join-Path $readerRepo '.build'
& cmake -S $readerRepo -B $readerBuild -G 'Visual Studio 17 2022' -A x64 -Wno-dev
if($LASTEXITCODE -ne 0){throw 'CMake configuration failed'}
& cmake --build $readerBuild --config $Configuration
if($LASTEXITCODE -ne 0){throw 'Native mod build failed'}
& ctest --test-dir $readerBuild -C $Configuration --output-on-failure
if($LASTEXITCODE -ne 0){throw 'Reader tests failed'}
Write-Output "Built and tested: $readerBuild\$Configuration\dinput8.dll"
