# Pinned official x86 SDL SDK; generated dependencies stay under ignored build/.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$deps = Join-Path $root 'build/deps'
$archive = Join-Path $deps 'SDL3-devel-3.4.22-VC.zip'
$expected = '8E2ABF2C6A0D91593B1CC9AF6DA5368F916DA7FC8DEFAE1BB1921247BA30954B'
New-Item -ItemType Directory -Force -Path $deps | Out-Null
if (-not (Test-Path -LiteralPath $archive)) {
    Invoke-WebRequest 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-VC.zip' -OutFile $archive
}
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $expected) {
    throw 'SDL SDK hash mismatch; refusing this dependency.'
}
# Extracted again only when the archive or anything extracted from it changed
# (tools/dependency_stamp.ps1, handoff item 199).
. (Join-Path $PSScriptRoot 'dependency_stamp.ps1')
$sdk = Join-Path $deps 'SDL3-3.4.22'
$dll = Join-Path $deps 'kmrp-sdl3.dll'
$stamp = Join-Path $deps 'SDL3-3.4.22.state.sha256'
if (Test-DependencyCurrent $stamp (Get-DependencyState $expected @($sdk) @($dll))) {
    Write-Host 'Verified SDL 3.4.22 x86 SDK (unchanged since it was extracted).'
    return
}
Remove-Item -LiteralPath $stamp -Force -ErrorAction SilentlyContinue
Expand-Archive -LiteralPath $archive -DestinationPath $deps -Force
$bytes = [IO.File]::ReadAllBytes((Join-Path $sdk 'lib/x86/SDL3.dll'))
$pe = [BitConverter]::ToInt32($bytes, 0x3c)
if ([BitConverter]::ToUInt16($bytes, $pe + 4) -ne 0x14c) { throw 'SDL must be x86.' }
Copy-Item -LiteralPath (Join-Path $sdk 'lib/x86/SDL3.dll') -Destination $dll
Set-Content -LiteralPath $stamp -Value (Get-DependencyState $expected @($sdk) @($dll)) -Encoding ascii
Write-Host 'Verified SDL 3.4.22 x86 SDK.'
