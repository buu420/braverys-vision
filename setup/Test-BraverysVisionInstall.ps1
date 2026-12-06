[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameFolder,
    [string]$ModFolder
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$game = (Resolve-Path -LiteralPath $GameFolder).ProviderPath
$exe = Join-Path $game 'dffnt.exe'
$proxy = Join-Path $game 'dinput8.dll'
$ownership = Join-Path $game 'Accessibility\deployment.json'

function Get-Sha256([string]$File) {
    $algorithm = [Security.Cryptography.SHA256]::Create()
    try {
        $stream = [IO.File]::OpenRead($File)
        try { [BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-', '') }
        finally { $stream.Dispose() }
    }
    finally { $algorithm.Dispose() }
}

if (Get-Process -Name dffnt -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
    throw "Close Dissidia Final Fantasy NT before installing Bravery's Vision."
}
if (!(Test-Path -LiteralPath $exe -PathType Leaf) -or
    (Get-Sha256 $exe) -ne '22A01B595B550E54CC04566F28E2E616A32D26E4590335BDA039BB3342CD02F4') {
    throw "Bravery's Vision 0.1.0 requires the Windows Steam Free Edition build 4740933. Choose the folder containing its dffnt.exe."
}
if (Test-Path -LiteralPath (Join-Path $game 'Accessibility\Disabled\dinput8.dll')) {
    throw "Re-enable the existing Bravery's Vision loader before updating it."
}
if (Test-Path -LiteralPath $proxy) {
    if (!(Test-Path -LiteralPath $ownership -PathType Leaf)) {
        throw "A different dinput8.dll is already installed. Resolve the loader conflict before installing Bravery's Vision."
    }
    $receipt = Get-Content -Raw -LiteralPath $ownership | ConvertFrom-Json
    if ($receipt.mod_id -ne 'dissidia.nt.prism' -or (Get-Sha256 $proxy) -ne $receipt.proxy_sha256) {
        throw "A different dinput8.dll is already installed. Resolve the loader conflict before installing Bravery's Vision."
    }
}
$dependencies = [ordered]@{
    'Accessibility\prism.dll' = '3B02D1D9B2D44066604BE1A6ACF751C8C3C7F109C19035646AAB21542083B02F'
    'Accessibility\soft_oal.dll' = '3963B06E319180700BE0BCC0D027336664BB3A4975876B4A5442F10746FAB5B4'
    'Accessibility\Sounds\el_interface_beep_09_hpx.wav' = '82DB6E0D543B67EDB67469FB21221FF8EE96A424A8A85876D3F5E576608212FE'
}
foreach ($dependency in $dependencies.GetEnumerator()) {
    $path = Join-Path $game $dependency.Key
    if ((Test-Path -LiteralPath $path) -and (Get-Sha256 $path) -ne $dependency.Value) {
        throw "An existing file differs from the packaged version at $($dependency.Key). Preserve it before installing."
    }
}
Write-Output "Bravery's Vision install check passed."
