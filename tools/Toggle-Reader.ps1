[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateSet('Disable','Enable')][string]$Mode,
    [string]$GameDirectory=(Join-Path $PSScriptRoot '..\..')
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$readerGame=(Resolve-Path -LiteralPath $GameDirectory).ProviderPath
$readerExe=Join-Path $readerGame 'dffnt.exe'
foreach($readerProcess in @(Get-Process -Name dffnt -ErrorAction SilentlyContinue)) {
    if($readerProcess.Path -eq $readerExe){throw 'Close this game before changing the reader loader'}
}
$readerPayload=Join-Path $readerGame 'Accessibility'
$readerManifestPath=Join-Path $readerPayload 'deployment.json'
$readerManifest=Get-Content -LiteralPath $readerManifestPath -Raw | ConvertFrom-Json
if($readerManifest.mod_id -ne 'dissidia.nt.prism'){throw "The manifest does not belong to Bravery's Vision"}
$readerLoader=Join-Path $readerGame 'dinput8.dll'
$readerDisabledDirectory=Join-Path $readerPayload 'Disabled'
$readerDisabledLoader=Join-Path $readerDisabledDirectory 'dinput8.dll'
$readerSource=if($Mode -eq 'Disable'){$readerLoader}else{$readerDisabledLoader}
$readerDestination=if($Mode -eq 'Disable'){$readerDisabledLoader}else{$readerLoader}
if(-not(Test-Path -LiteralPath $readerSource -PathType Leaf)) {
    if((Test-Path -LiteralPath $readerDestination -PathType Leaf) -and
       (Get-FileHash -LiteralPath $readerDestination -Algorithm SHA256).Hash -eq $readerManifest.proxy_sha256) {
        Write-Output "Reader is already $(if($Mode -eq 'Disable'){'disabled'}else{'enabled'})."
        return
    }
    throw 'The expected reader loader is missing; no files were changed'
}
if((Get-FileHash -LiteralPath $readerSource -Algorithm SHA256).Hash -ne $readerManifest.proxy_sha256) {
    throw 'The loader does not match this mod ownership manifest; preserve it'
}
if(Test-Path -LiteralPath $readerDestination){throw 'A destination loader already exists; preserve it before continuing'}
if($Mode -eq 'Disable'){New-Item -ItemType Directory -Path $readerDisabledDirectory -Force | Out-Null}
Move-Item -LiteralPath $readerSource -Destination $readerDestination
Write-Output "Reader $(if($Mode -eq 'Disable'){'disabled'}else{'enabled'}). Launch normally through Steam."
