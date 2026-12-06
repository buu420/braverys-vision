[CmdletBinding()]
param([string]$GameDirectory=(Join-Path $PSScriptRoot '..\..'))
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$beaconGame=(Resolve-Path -LiteralPath $GameDirectory).ProviderPath
$beaconRepo=(Resolve-Path (Join-Path $PSScriptRoot '..')).ProviderPath
$beaconFixture=Join-Path $beaconGame ('accessibility-research\beacon-deployment-check-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $beaconFixture,(Join-Path $beaconFixture 'Accessibility') | Out-Null
New-Item -ItemType HardLink -Path (Join-Path $beaconFixture 'dffnt.exe') -Target (Join-Path $beaconGame 'dffnt.exe') | Out-Null
Copy-Item -LiteralPath (Join-Path $beaconGame 'Accessibility\prism.dll') -Destination (Join-Path $beaconFixture 'Accessibility\prism.dll')
Copy-Item -LiteralPath (Join-Path $beaconGame 'dinput8.dll') -Destination (Join-Path $beaconFixture 'dinput8.dll')
Copy-Item -LiteralPath (Join-Path $beaconGame 'Accessibility\deployment.json') -Destination (Join-Path $beaconFixture 'Accessibility\deployment.json')
$beaconConfig=Join-Path $beaconFixture 'Accessibility\beacon.ini'
"[TargetBeacon]`r`nEnabled=0`r`nVolume=12" | Set-Content -LiteralPath $beaconConfig -Encoding ascii
$beaconConfigHash=(Get-FileHash -LiteralPath $beaconConfig).Hash
$climbConfig=Join-Path $beaconFixture 'Accessibility\climb.ini'
"[ClimbCue]`r`nEnabled=0`r`nVolume=17" | Set-Content -LiteralPath $climbConfig -Encoding ascii
$climbConfigHash=(Get-FileHash -LiteralPath $climbConfig).Hash
$beaconUnknown=Join-Path $beaconFixture 'Accessibility\unrelated.txt'
'Preserve this user file' | Set-Content -LiteralPath $beaconUnknown
$beaconUnknownHash=(Get-FileHash -LiteralPath $beaconUnknown).Hash
$beaconAudio=Join-Path $beaconFixture 'Accessibility\soft_oal.dll'
'A different unowned audio library' | Set-Content -LiteralPath $beaconAudio
$beaconLoaderHash=(Get-FileHash -LiteralPath (Join-Path $beaconFixture 'dinput8.dll')).Hash
$beaconRejected=$false
try {& (Join-Path $beaconRepo 'tools\Deploy.ps1') -GameDirectory $beaconFixture} catch {
    if($_.Exception.Message -notmatch 'unowned or modified'){throw}
    $beaconRejected=$true
}
if(-not $beaconRejected -or (Get-FileHash -LiteralPath (Join-Path $beaconFixture 'dinput8.dll')).Hash -ne $beaconLoaderHash){throw 'Unowned dependency rejection must preserve loader'}
# Delete only the exact disposable file created by this test.
Remove-Item -LiteralPath $beaconAudio
$climbSound=Join-Path $beaconFixture 'Accessibility\Sounds\el_interface_beep_09_hpx.wav'
New-Item -ItemType Directory -Path (Split-Path $climbSound) | Out-Null
'An unowned climb sound' | Set-Content -LiteralPath $climbSound
$climbRejected=$false
try {& (Join-Path $beaconRepo 'tools\Deploy.ps1') -GameDirectory $beaconFixture} catch {
    if($_.Exception.Message -notmatch 'unowned or modified'){throw}
    $climbRejected=$true
}
if(-not $climbRejected -or (Get-FileHash -LiteralPath (Join-Path $beaconFixture 'dinput8.dll')).Hash -ne $beaconLoaderHash -or (Test-Path -LiteralPath $beaconAudio)){throw 'Unowned climb rejection must precede all payload/loader changes'}
Remove-Item -LiteralPath $climbSound
& (Join-Path $beaconRepo 'tools\Deploy.ps1') -GameDirectory $beaconFixture
if((Get-FileHash -LiteralPath $beaconConfig).Hash -ne $beaconConfigHash -or (Get-FileHash -LiteralPath $beaconUnknown).Hash -ne $beaconUnknownHash){throw 'Existing settings and unrelated files must be preserved'}
$beaconManifest=Get-Content -LiteralPath (Join-Path $beaconFixture 'Accessibility\deployment.json') -Raw | ConvertFrom-Json
if($beaconManifest.proxy_sha256 -ne (Get-FileHash -LiteralPath (Join-Path $beaconRepo '.build\Release\dinput8.dll')).Hash -or $beaconManifest.openal_sha256 -ne (Get-FileHash -LiteralPath $beaconAudio).Hash){throw 'Deployed loader and audio must match manifest'}
if($beaconManifest.climb_sound_sha256 -ne '82DB6E0D543B67EDB67469FB21221FF8EE96A424A8A85876D3F5E576608212FE' -or (Get-FileHash -LiteralPath $climbSound).Hash -ne $beaconManifest.climb_sound_sha256){throw 'Climb WAV must preserve supplied bytes and manifest hash'}
if((Get-FileHash -LiteralPath $climbConfig).Hash -ne $climbConfigHash){throw 'Climb deployment must preserve user settings'}
& (Join-Path $beaconRepo 'tools\Deploy.ps1') -GameDirectory $beaconFixture
if((Get-FileHash -LiteralPath $beaconConfig).Hash -ne $beaconConfigHash){throw 'Redeployment must preserve user settings'}
if((Get-FileHash -LiteralPath $climbConfig).Hash -ne $climbConfigHash){throw 'Redeployment must preserve climb settings'}
Write-Output "PASS dependency rejection, payload/manifest integrity, settings preservation and redeployment. Fixture: $beaconFixture"
