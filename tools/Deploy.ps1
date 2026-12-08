[CmdletBinding()]
param([string]$GameDirectory=(Join-Path $PSScriptRoot '..\..'))
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$readerRepo=(Resolve-Path (Join-Path $PSScriptRoot '..')).ProviderPath
$readerGame=(Resolve-Path -LiteralPath $GameDirectory).ProviderPath
$readerGameExe=Join-Path $readerGame 'dffnt.exe'
if((Get-FileHash -LiteralPath $readerGameExe -Algorithm SHA256).Hash -ne '22A01B595B550E54CC04566F28E2E616A32D26E4590335BDA039BB3342CD02F4'){throw 'Unsupported installed executable'}
foreach($readerProcess in @(Get-Process -Name dffnt -ErrorAction SilentlyContinue)) {
    if($readerProcess.Path -eq $readerGameExe){throw 'Close this game before deploying the mod'}
}
$readerPayload=Join-Path $readerGame 'Accessibility'
$readerManifest=Join-Path $readerPayload 'deployment.json'
$readerDll=Join-Path $readerGame 'dinput8.dll'
$readerOld=$null
if(Test-Path -LiteralPath $readerDll) {
    if(-not(Test-Path -LiteralPath $readerManifest)){throw 'An existing DirectInput DLL has no mod ownership manifest; preserve it'}
    $readerOld=Get-Content -LiteralPath $readerManifest -Raw | ConvertFrom-Json
    if($readerOld.mod_id -ne 'dissidia.nt.prism' -or (Get-FileHash -LiteralPath $readerDll).Hash -ne $readerOld.proxy_sha256){throw 'Existing DirectInput DLL belongs to another version or mod; preserve it'}
}
$readerSource=Join-Path $readerRepo '.build\Release\dinput8.dll'
if(-not(Test-Path -LiteralPath $readerSource)){throw 'Build Release before deploying'}
$readerPrism=Join-Path $readerPayload 'prism.dll'
if(-not(Test-Path -LiteralPath $readerPrism)){throw 'Install the supplied x64 Prism DLL in Accessibility before launching'}
if((Get-FileHash -LiteralPath $readerPrism).Hash -ne '3B02D1D9B2D44066604BE1A6ACF751C8C3C7F109C19035646AAB21542083B02F'){throw 'Unexpected Prism version'}
$readerOpenAl=Join-Path $readerRepo 'third_party\openal-soft-1.25.2\bin\Win64\soft_oal.dll'
$readerOpenAlTarget=Join-Path $readerPayload 'soft_oal.dll'
if(-not(Test-Path -LiteralPath $readerOpenAl) -or (Get-FileHash -LiteralPath $readerOpenAl).Hash -ne '3963B06E319180700BE0BCC0D027336664BB3A4975876B4A5442F10746FAB5B4'){throw 'Unexpected OpenAL Soft x64 dependency'}
if((Test-Path -LiteralPath $readerOpenAlTarget) -and (Get-FileHash -LiteralPath $readerOpenAlTarget).Hash -ne '3963B06E319180700BE0BCC0D027336664BB3A4975876B4A5442F10746FAB5B4') {
    if(-not $readerOld -or -not $readerOld.PSObject.Properties['openal_sha256'] -or (Get-FileHash -LiteralPath $readerOpenAlTarget).Hash -ne $readerOld.openal_sha256){throw 'Existing OpenAL library is unowned or modified; preserve it'}
}
$readerCopies=@{
    'third_party\minhook-1.3.4\LICENSE.txt'='Licenses\MinHook.txt'
    'third_party\openal-soft-1.25.2\COPYING'='Licenses\OpenAL-Soft-LGPL.txt'
    'third_party\openal-soft-1.25.2\LICENSE-pffft'='Licenses\OpenAL-pffft.txt'
    'third_party\openal-soft-1.25.2\fmt-11.2.0_LICENSE'='Licenses\OpenAL-fmt.txt'
    'third_party\openal-soft-1.25.2\gsl_LICENSE'='Licenses\OpenAL-gsl.txt'
    'third_party\openal-soft-1.25.2\MIT_KEMAR.def'='Licenses\OpenAL-MIT-KEMAR.txt'
    'README.md'='README.md'
    'docs\coverage.md'='docs\coverage.md'
    'docs\beacon.md'='docs\beacon.md'
    'docs\climb.md'='docs\climb.md'
    'tools\Toggle-Reader.ps1'='Tools\Toggle-Reader.ps1'
}
foreach($readerRelative in $readerCopies.Keys){if(-not(Test-Path -LiteralPath (Join-Path $readerRepo $readerRelative) -PathType Leaf)){throw "Missing deployment file: $readerRelative"}}
if(-not(Test-Path -LiteralPath (Join-Path $readerRepo 'docs\beacon.ini') -PathType Leaf)){throw 'Missing beacon default settings'}
if(-not(Test-Path -LiteralPath (Join-Path $readerRepo 'docs\climb.ini') -PathType Leaf)){throw 'Missing climb default settings'}
$readerClimbSound=Join-Path $readerRepo 'assets\el_interface_beep_09_hpx.wav'
$readerClimbTarget=Join-Path $readerPayload 'Sounds\el_interface_beep_09_hpx.wav'
$readerClimbHash='82DB6E0D543B67EDB67469FB21221FF8EE96A424A8A85876D3F5E576608212FE'
if(-not(Test-Path -LiteralPath $readerClimbSound) -or (Get-FileHash -LiteralPath $readerClimbSound).Hash -ne $readerClimbHash){throw 'Missing or modified supplied climb WAV'}
if((Test-Path -LiteralPath $readerClimbTarget) -and (Get-FileHash -LiteralPath $readerClimbTarget).Hash -ne $readerClimbHash){
    if(-not $readerOld -or -not $readerOld.PSObject.Properties['climb_sound_sha256'] -or (Get-FileHash -LiteralPath $readerClimbTarget).Hash -ne $readerOld.climb_sound_sha256){throw 'Existing climb sound is unowned or modified; preserve it'}
}
# Check the entire payload before changing the game-local loader.
New-Item -ItemType Directory -Path $readerPayload,(Join-Path $readerPayload 'Logs'),(Join-Path $readerPayload 'Licenses'),(Join-Path $readerPayload 'Tools'),(Join-Path $readerPayload 'docs'),(Join-Path $readerPayload 'Sounds') -Force | Out-Null
Copy-Item -LiteralPath $readerOpenAl -Destination $readerOpenAlTarget -Force
Copy-Item -LiteralPath $readerClimbSound -Destination $readerClimbTarget -Force
foreach($readerRelative in $readerCopies.Keys){Copy-Item -LiteralPath (Join-Path $readerRepo $readerRelative) -Destination (Join-Path $readerPayload $readerCopies[$readerRelative]) -Force}
$readerSettings=Join-Path $readerPayload 'beacon.ini'
if(-not(Test-Path -LiteralPath $readerSettings)){Copy-Item -LiteralPath (Join-Path $readerRepo 'docs\beacon.ini') -Destination $readerSettings}
$readerClimbSettings=Join-Path $readerPayload 'climb.ini'
if(-not(Test-Path -LiteralPath $readerClimbSettings)){Copy-Item -LiteralPath (Join-Path $readerRepo 'docs\climb.ini') -Destination $readerClimbSettings}
Copy-Item -LiteralPath $readerSource -Destination $readerDll -Force
[ordered]@{mod_id='dissidia.nt.prism';version='0.1.1';proxy_sha256=(Get-FileHash -LiteralPath $readerDll).Hash;prism_sha256=(Get-FileHash -LiteralPath $readerPrism).Hash;game_sha256=(Get-FileHash -LiteralPath $readerGameExe).Hash;openal_version='1.25.2';openal_sha256=(Get-FileHash -LiteralPath $readerOpenAlTarget).Hash;climb_sound_sha256=(Get-FileHash -LiteralPath $readerClimbTarget).Hash} | ConvertTo-Json | Set-Content -LiteralPath $readerManifest -Encoding utf8
Write-Output "Deployed Bravery's Vision to $readerGame"
