# Pinned official OpenAL Soft 1.25.2 binaries (EAX on any sound device, issue 117,
# docs/eax-openal-soft.md); generated dependencies stay under ignored build/.
# The installer writes its 32-bit soft_oal.dll and its licence (GNU LGPL 2) into the
# game's KMRP folder (KpmEdition.cs, InstallEngine).
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$deps = Join-Path $root 'build/deps'
$archive = Join-Path $deps 'openal-soft-1.25.2-bin.zip'
$expected = '67A0C4B800BD860C93C04F38CAF8CBE4875F9C84700AC430EFC451F70E265434'
New-Item -ItemType Directory -Force -Path $deps | Out-Null
if (-not (Test-Path -LiteralPath $archive)) {
    Invoke-WebRequest 'https://github.com/kcat/openal-soft/releases/download/1.25.2/openal-soft-1.25.2-bin.zip' -OutFile $archive
}
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $expected) {
    throw 'OpenAL Soft archive hash mismatch; refusing this dependency.'
}
Expand-Archive -LiteralPath $archive -DestinationPath $deps -Force
$package = Join-Path $deps 'openal-soft-1.25.2-bin'
$dll = Join-Path $package 'bin/Win32/soft_oal.dll'
$bytes = [IO.File]::ReadAllBytes($dll)
$pe = [BitConverter]::ToInt32($bytes, 0x3c)
if ([BitConverter]::ToUInt16($bytes, $pe + 4) -ne 0x14c) { throw 'OpenAL Soft must be x86.' }
Copy-Item -LiteralPath $dll -Destination (Join-Path $deps 'kmrp-openal.dll')
# The DLL holds a modified PFFFT whose licence must travel with binaries, so the
# installed licence file is OpenAL Soft's COPYING followed by LICENSE-pffft.
$licence = (Get-Content -Raw -LiteralPath (Join-Path $package 'COPYING')) + "`r`n`r`n" +
    (Get-Content -Raw -LiteralPath (Join-Path $package 'LICENSE-pffft'))
[IO.File]::WriteAllText((Join-Path $deps 'kmrp-openal-LICENSE.txt'), $licence)
Write-Host 'Verified OpenAL Soft 1.25.2 x86.'
