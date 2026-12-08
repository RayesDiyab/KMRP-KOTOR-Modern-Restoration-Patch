# Pinned official OpenAL Soft 1.25.2 binaries (EAX on any sound device, issue 117,
# docs/eax-openal-soft.md); generated dependencies stay under ignored build/.
# The installer writes its 32-bit soft_oal.dll and its licence (GNU LGPL 2) into the
# game's KMRP folder, in either install route (KpmEdition.cs, Install; until 2026-12-07
# only with KMRP's own engine, InstallEngine).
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
    # Deleted, so the next build downloads it again rather than failing on it for good (IN-4).
    Remove-Item -LiteralPath $archive -Force
    throw 'OpenAL Soft archive hash mismatch; refusing this dependency (the download was deleted).'
}
# Extracted again only when the archive or anything extracted from it changed
# (tools/dependency_stamp.ps1, handoff item 199).
. (Join-Path $PSScriptRoot 'dependency_stamp.ps1')
$package = Join-Path $deps 'openal-soft-1.25.2-bin'
$made = @((Join-Path $deps 'kmrp-openal.dll'), (Join-Path $deps 'kmrp-openal-LICENSE.txt'))
$stamp = Join-Path $deps 'openal-soft-1.25.2-bin.state.sha256'
if (Test-DependencyCurrent $stamp (Get-DependencyState $expected @($package) $made)) {
    Write-Host 'Verified OpenAL Soft 1.25.2 x86 (unchanged since it was extracted).'
    return
}
Remove-Item -LiteralPath $stamp -Force -ErrorAction SilentlyContinue
Expand-Archive -LiteralPath $archive -DestinationPath $deps -Force
$dll = Join-Path $package 'bin/Win32/soft_oal.dll'
$bytes = [IO.File]::ReadAllBytes($dll)
$pe = [BitConverter]::ToInt32($bytes, 0x3c)
if ([BitConverter]::ToUInt16($bytes, $pe + 4) -ne 0x14c) { throw 'OpenAL Soft must be x86.' }
Copy-Item -LiteralPath $dll -Destination $made[0]
# The DLL holds a modified PFFFT whose licence must travel with binaries, so the
# installed licence file is OpenAL Soft's COPYING followed by LICENSE-pffft, under a
# header that says what it covers and where its source is (IN-1).
$header = @'
This file is the licence of soft_oal.dll in this folder: OpenAL Soft 1.25.2, Win32,
the unmodified official build (openal-soft-1.25.2-bin.zip, SHA-256
67A0C4B800BD860C93C04F38CAF8CBE4875F9C84700AC430EFC451F70E265434), shipped with
KMRP. OpenAL Soft is free software under the GNU Library General Public License,
version 2, which follows. Its source for this build is attached to the KMRP
release this came with, as openal-soft-1.25.2-source.tar.gz, and is upstream at
https://github.com/kcat/openal-soft/releases/tag/1.25.2
The library contains a modified PFFFT, whose BSD-style licence follows the LGPL.

'@
$licence = $header + (Get-Content -Raw -LiteralPath (Join-Path $package 'COPYING')) + "`r`n`r`n" +
    (Get-Content -Raw -LiteralPath (Join-Path $package 'LICENSE-pffft'))
# Written only when its text changed: rewritten on every build, its new time changed the
# fingerprint of build\deps, which build_kmrp.ps1's module and art pack steps count by
# size and time, so neither step could be kept from 2026-12-07 to 2026-12-08 (handoff item 199).
if (-not (Test-Path -LiteralPath $made[1] -PathType Leaf) -or
    [IO.File]::ReadAllText($made[1]) -cne $licence) {
    [IO.File]::WriteAllText($made[1], $licence)
}
Set-Content -LiteralPath $stamp -Value (Get-DependencyState $expected @($package) $made) -Encoding ascii
Write-Host 'Verified OpenAL Soft 1.25.2 x86.'
