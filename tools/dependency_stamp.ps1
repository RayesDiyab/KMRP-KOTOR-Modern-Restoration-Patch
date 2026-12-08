# What a pinned dependency's extraction left in build/deps, for tools/prepare_sdl3.ps1 and
# tools/prepare_openal.ps1: a build whose archive and extracted files are unchanged skips
# Expand-Archive (handoff item 199, 2026-12-08; measured 1.6 s for SDL and 2.2 s for OpenAL
# Soft on every build until then). Dot-sourced.
#
# The state is the SHA-256 of the archive's verified hash, every file under the extracted
# folders by path, size and last-write time (as build_kmrp.ps1's Get-InputFingerprint counts a
# folder), and each file made from them (kmrp-sdl3.dll and so on) by its content. Any file
# changed, missing or added changes it, so the extraction runs again: that forced extraction
# is also what repairs a damaged build/deps, and it still does. The stamp is written only after
# the script succeeds, so a failed or stopped run is never taken as done.

function Get-DependencyState([string]$ArchiveHash, [string[]]$Folders, [string[]]$Files) {
    $lines = New-Object System.Collections.Generic.List[string]
    foreach ($folder in $Folders) {
        if (-not (Test-Path -LiteralPath $folder -PathType Container)) { $lines.Add("$folder|missing"); continue }
        foreach ($item in Get-ChildItem -LiteralPath $folder -Recurse -File -Force) {
            $lines.Add(("{0}|{1}|{2}" -f $item.FullName.ToLowerInvariant(), $item.Length, $item.LastWriteTimeUtc.Ticks))
        }
    }
    foreach ($file in $Files) {
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { $lines.Add("$file|missing"); continue }
        $lines.Add(("{0}|{1}" -f $file.ToLowerInvariant(), (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash))
    }
    $text = (@($ArchiveHash) + @($lines | Sort-Object)) -join "`n"
    $sha = [Security.Cryptography.SHA256]::Create()
    try { return ([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text))) -replace '-', '') }
    finally { $sha.Dispose() }
}

function Test-DependencyCurrent([string]$Stamp, [string]$State) {
    return (Test-Path -LiteralPath $Stamp -PathType Leaf) -and
        ((Get-Content -LiteralPath $Stamp -Raw).Trim() -eq $State)
}
