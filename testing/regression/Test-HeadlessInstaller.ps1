<#
.SYNOPSIS
    The installer's command line (src\patcher\CommandLine.cs, docs\headless-installer.md),
    end to end on throwaway game folders.

.DESCRIPTION
    Runs the built Windows installer as a modpack would: detect, install, verify and
    uninstall, with --json, presets, a JSON config, feature options, --dry-run and --force,
    and checks the exit codes, the JSON documents and the game folder file by file.

    Cases: argument errors (exit 2); detect on a clean, an unsupported and a missing
    executable; a dry run that writes nothing; config files good and bad; an install that
    leaves dialog.tlk, dialogf.tlk, an Override mod, fonts and saves as they were; a second
    install that changes nothing; a settings change applied in place; --force; the
    "installed" preset; verify against features; a damaged install found and repaired; an
    install that fails halfway and is rolled back; a newer build and a damaged record
    refused (exit 4); missing swkotor.ini and binkw32.dll (exit 5); an install for a game
    KOTOR Patch Manager manages; uninstall with a dry run first, the folder then file for
    file as before; the same install made by the older --in-place switch (the window's
    operation) and by the command line, compared; with KMRP_TRANSLATED_EXES set, the
    514081 executables: an explicitly asked-for patch made for the original executable
    refused.

    Every game folder has spaces and letters outside ASCII in its path. The player's own
    files are never touched: KOTOR Patch Manager's settings come from a file of this run's
    (KMRP_TEST_KPM_SETTINGS), the art cache goes to this run's %LOCALAPPDATA%, and the
    player's KMRP settings file is only read, by the "saved" preset, and checked unchanged.
    Installs set the high-DPI setting under HKCU for each throwaway swkotor.exe, which
    uninstall takes out again; so it runs alone (run_regression.py ONE_AT_A_TIME).

.EXAMPLE
    pwsh -File .\testing\regression\Test-HeadlessInstaller.ps1
#>
[CmdletBinding()]
param(
    [string]$Installer,
    [string]$SourceExe,
    [string]$WorkRoot
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not $Installer) { $Installer = & (Join-Path $projectRoot "tools\kmrp_version.ps1") -WindowsInstaller }
if (-not $SourceExe) { $SourceExe = Join-Path $projectRoot "build-inputs\swkotornopatch.exe" }
if (-not $WorkRoot) { $WorkRoot = Join-Path ([IO.Path]::GetTempPath()) ("kmrp-headless-" + [Guid]::NewGuid().ToString("N")) }
$WorkRoot = [IO.Path]::GetFullPath($WorkRoot)
New-Item -ItemType Directory -Force -Path $WorkRoot | Out-Null
foreach ($needed in @($Installer, $SourceExe)) {
    if (-not (Test-Path -LiteralPath $needed)) { throw "Missing: $needed" }
}

$script:failures = 0
function Assert([bool]$condition, [string]$what) {
    if ($condition) { Write-Host "  PASS  $what" }
    else { Write-Host "  FAIL  $what" -ForegroundColor Red; $script:failures++ }
}
function Get-Sha([string]$path) { (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }

# One argument as the C runtime and CommandLineToArgvW read it back.
function ConvertTo-Argument([string]$text) {
    if ($text.Length -gt 0 -and $text -notmatch '[\s"]') { return $text }
    $out = New-Object Text.StringBuilder
    [void]$out.Append('"')
    $slashes = 0
    foreach ($c in $text.ToCharArray()) {
        if ($c -eq [char]92) { $slashes++; continue }
        if ($c -eq '"') { [void]$out.Append([string]::new([char]92, $slashes * 2 + 1)).Append('"') }
        else { [void]$out.Append([string]::new([char]92, $slashes)).Append($c) }
        $slashes = 0
    }
    [void]$out.Append([string]::new([char]92, $slashes * 2)).Append('"')
    return $out.ToString()
}

# The installer as a modpack's tool runs it: stdout and stderr read apart, the exit code
# waited for. With --json, stdout must be exactly one JSON document.
function Invoke-Cli([string[]]$arguments) {
    $start = New-Object Diagnostics.ProcessStartInfo $Installer
    $start.Arguments = ($arguments | ForEach-Object { ConvertTo-Argument $_ }) -join " "
    $start.UseShellExecute = $false
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $start.StandardOutputEncoding = [Text.UTF8Encoding]::new($false)
    $start.StandardErrorEncoding = [Text.UTF8Encoding]::new($false)
    $process = [Diagnostics.Process]::Start($start)
    $errors = $process.StandardError.ReadToEndAsync()
    $out = $process.StandardOutput.ReadToEnd()
    $process.WaitForExit()
    $result = [pscustomobject]@{ Code = $process.ExitCode; Out = $out; Err = $errors.Result; Json = $null; JsonError = $null }
    if ($arguments -contains "--json") {
        try { $result.Json = $out | ConvertFrom-Json } catch { $result.JsonError = $_.Exception.Message }
    }
    return $result
}

$documentKeys = "schemaVersion,command,ok,exitCode,status,installer,gameDir,dryRun,result,messages,error"
function Assert-Document($run, [string]$command, [int]$code, [string]$what) {
    Assert ($null -eq $run.JsonError -and $null -ne $run.Json) "$what`: stdout is one JSON document"
    if ($null -eq $run.Json) { return }
    Assert (($run.Out.Trim() -split "`n").Count -eq 1) "$what`: stdout holds nothing but the document"
    Assert (($run.Json.PSObject.Properties.Name -join ",") -eq $documentKeys) "$what`: the document's fields, in their order"
    Assert ($run.Json.schemaVersion -eq 1 -and $run.Json.command -eq $command) "$what`: schemaVersion 1, command $command"
    Assert ($run.Code -eq $code -and $run.Json.exitCode -eq $code -and $run.Json.ok -eq ($code -eq 0)) "$what`: exit code $code (got $($run.Code)$(if ($run.Json.error) { ': ' + $run.Json.error.message }))"
    Assert ($run.Out -cmatch '^[\x20-\x7E\r\n]*$') "$what`: the document is ASCII, everything else escaped"
}

$unicode = "$([char]0x00DC)nic$([char]0x00F8)de $([char]0x2713) $([char]0x0416)"
function New-Fixture([string]$name, [string]$exe = $SourceExe) {
    $folder = Join-Path $WorkRoot "$name game $unicode"
    New-Item -ItemType Directory -Force -Path $folder | Out-Null
    Copy-Item -LiteralPath $exe -Destination (Join-Path $folder "swkotor.exe")
    [IO.File]::WriteAllBytes((Join-Path $folder "binkw32.dll"), [byte[]](1..64))
    [IO.File]::WriteAllText((Join-Path $folder "swkotor.ini"),
        "[Graphics Options]`r`nFullScreen=1`r`nWidth=800`r`nHeight=600`r`n", [Text.UTF8Encoding]::new($false))
    # A translation's talk tables, a mod in Override, a font of a mod and a save: the
    # install and the uninstall must leave every one as it is.
    foreach ($table in @(@("dialog.tlk", 0), @("dialogF.tlk", 0))) {
        $bytes = [byte[]]::new(64)
        [Text.Encoding]::ASCII.GetBytes("TLK V3.0").CopyTo($bytes, 0)
        [BitConverter]::GetBytes([uint32]$table[1]).CopyTo($bytes, 8)
        [BitConverter]::GetBytes([uint32]10).CopyTo($bytes, 12)
        [IO.File]::WriteAllBytes((Join-Path $folder $table[0]), $bytes)
    }
    New-Item -ItemType Directory -Force -Path (Join-Path $folder "Override"), (Join-Path $folder "saves\000001 - Game0") | Out-Null
    [IO.File]::WriteAllText((Join-Path $folder "Override\appearance.2da"), "2DA V2.b mod`r`n")
    [IO.File]::WriteAllBytes((Join-Path $folder "Override\fnt_d16x16b.tga"), [byte[]](5..80))
    [IO.File]::WriteAllBytes((Join-Path $folder "saves\000001 - Game0\SAVEGAME.sav"), [byte[]](9..99))
    # One time for every fixture's files: the module's art step fingerprints the fonts in
    # Override by them (ModdedFonts in swkotor.ini), and case 10 compares two folders.
    Get-ChildItem -LiteralPath $folder -Recurse -File | ForEach-Object { $_.LastWriteTimeUtc = [DateTime]::new(2020, 1, 1, 0, 0, 0, [DateTimeKind]::Utc) }
    return $folder
}
function Get-Listing([string]$folder) {
    Get-ChildItem -LiteralPath $folder -Recurse -File | Sort-Object FullName | ForEach-Object {
        $_.FullName.Substring($folder.Length) + " " + (Get-Sha $_.FullName)
    }
}
# What uninstall keeps on purpose (Test-InstallerPatch): the swkotor.ini backup and the install log.
$kept = '^\\KMRP\\(backups|logs)\\'
$preserved = @("\dialog.tlk", "\dialogF.tlk", "\Override\appearance.2da", "\Override\fnt_d16x16b.tga", "\saves\000001 - Game0\SAVEGAME.sav")
function Get-Preserved([string]$folder) { $preserved | ForEach-Object { $_ + " " + (Get-Sha (Join-Path $folder $_)) } }

# Isolation: KOTOR Patch Manager's settings and the art cache are this run's.
$kpmSettings = Join-Path $WorkRoot "kpm-settings.json"
$kpmPatches = Join-Path $WorkRoot "kpm patch folder $unicode"
$playerLocalAppData = $env:LOCALAPPDATA
$playerKpmVariable = $env:KMRP_TEST_KPM_SETTINGS
$testLocalAppData = Join-Path $WorkRoot "localappdata"
New-Item -ItemType Directory -Force -Path $testLocalAppData | Out-Null
$playerSettings = Join-Path ([Environment]::GetFolderPath([Environment+SpecialFolder]::LocalApplicationData)) "KMRP\settings.json"
$playerSettingsBefore = if (Test-Path -LiteralPath $playerSettings) { Get-Sha $playerSettings } else { "none" }

try {
    $env:LOCALAPPDATA = $testLocalAppData
    $env:KMRP_TEST_KPM_SETTINGS = $kpmSettings   # no such file: KPM is not on this "PC"

    Write-Host "Case 1  help, version and argument errors"
    $run = Invoke-Cli @("--help")
    Assert ($run.Code -eq 0 -and $run.Out -match "detect" -and $run.Out -match "Exit codes") "--help prints the commands and the exit codes"
    Assert ($run.Out -match 'https://github\.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/blob/master/docs/headless-installer\.md') "--help ends with the guide's address on GitHub, not a repository path"
    $run = Invoke-Cli @("install", "--help")
    Assert ($run.Code -eq 0 -and $run.Out -match "--preset" -and $run.Out -match "--female-talk-table") "install --help lists the presets and every feature"
    $run = Invoke-Cli @("--version")
    Assert ($run.Code -eq 0 -and $run.Out -match '^KMRP \d+\.\d+\.\d+') "--version prints the version"
    $run = Invoke-Cli @("version", "--json")
    Assert ($run.Code -eq 0 -and $run.Json.installer.version -match '^\d+\.\d+\.\d+') "version --json gives the version"
    $game = New-Fixture "args"
    foreach ($bad in @(
            @(@("frobnicate"), "an unknown command"),
            @(@("detect", "--game-dir", $game, "--bogus"), "an unknown option"),
            @(@("detect", "--game-dir", $game, "--game-dir", $game), "an option given twice"),
            @(@("detect", "--game-dir", $game, "--resolution", "1920x1080"), "an option the command does not take"),
            @(@("detect"), "no game folder"),
            @(@("detect", "--game-dir", $game, "--exe", (Join-Path $game "swkotor.exe")), "both --game-dir and --exe"),
            @(@("detect", "--game-dir"), "an option without its value"),
            @(@("install", "--game-dir", $game, "--controller", "maybe", "--dry-run"), "a feature value that is not on or off"),
            @(@("install", "--game-dir", $game, "--debug-logs", "auto", "--dry-run"), "auto for a feature without it"),
            @(@("install", "--game-dir", $game, "--preset", "fastest", "--dry-run"), "an unknown preset"),
            @(@("install", "--game-dir", $game, "--preset", "installed", "--dry-run"), "the installed preset with nothing installed"),
            @(@("install", "--game-dir", $game, "--resolution", "10x10", "--dry-run"), "a resolution KMRP does not cover"),
            @(@("install", "--game-dir", $game, "--resolution", "wide", "--dry-run"), "a resolution that is not WxH"),
            @(@("detect", "--game-dir", (Join-Path $game "nowhere")), "a game folder that does not exist"),
            @(@("detect", "--game-dir", (Join-Path $game "swkotor.exe")), "--game-dir naming a file"),
            @(@("detect", "--exe", (Join-Path $game "swkotor.ini")), "--exe naming a file that is not an .exe"),
            @(@("detect", "--game-dir", ($game + "\*")), "a wildcard in the path"))) {
        $run = Invoke-Cli ($bad[0] + @("--json"))
        Assert-Document $run $(if ($bad[0][0] -eq "frobnicate") { "frobnicate" } else { $bad[0][0] }) 2 $bad[1]
        if ($run.Json) { Assert ($run.Json.error.kind -eq "invalid-arguments") "$($bad[1]): error kind invalid-arguments" }
    }
    $run = Invoke-Cli @("detect", "--game-dir", (Join-Path $game "nowhere"), "--json")
    $profile = [Environment]::GetFolderPath([Environment+SpecialFolder]::UserProfile)
    if ($WorkRoot.StartsWith($profile, [StringComparison]::OrdinalIgnoreCase)) {
        Assert ($run.Json.error.message.Contains("%USERPROFILE%") -and -not $run.Json.error.message.Contains($profile)) "a message shows the user profile as %USERPROFILE%"
    }
    $run = Invoke-Cli @("detect", "--game-dir", $game, "--non-interactive", "--quiet")
    Assert ($run.Code -eq 0 -and $run.Out.Length -eq 0) "--quiet prints nothing; --non-interactive is accepted"

    Write-Host "Case 2  detect"
    $before = Get-Listing $game
    $run = Invoke-Cli @("detect", "--game-dir", $game, "--json")
    Assert-Document $run "detect" 0 "detect on a clean game"
    Assert ($run.Json.status -eq "ready" -and $run.Json.result.executable.recognized -and $run.Json.result.executable.build -eq "514077") "a clean CD 1.03 executable is ready, build 514077"
    Assert ($run.Json.result.executable.sha256 -eq (Get-Sha (Join-Path $game "swkotor.exe")).ToLowerInvariant()) "detect reports the executable's SHA-256"
    Assert ($run.Json.gameDir -eq $game) "gameDir is the folder, spaces and letters outside ASCII as they are"
    Assert ($run.Json.result.route -eq "kmrp-runtime" -and $null -eq $run.Json.result.installBlocked) "KMRP's own runtime, and nothing blocks an install"
    Assert ((($run.Json.result.features | ForEach-Object { $_.key }) -join ",") -eq "controller,driver-compatibility,map-notes,hd-icons,high-fps,empty-containers,female-talk-table,debug-logs") "every feature, by its manifest key"
    Assert (($run.Json.result.features | Where-Object { $_.key -eq "debug-logs" }).default -eq $false -and ($run.Json.result.features | Where-Object { $_.key -eq "high-fps" }).default -eq "auto") "the shipped defaults are reported, high-fps auto"
    $byExe = Invoke-Cli @("detect", "--exe", (Join-Path $game "swkotor.exe"), "--json")
    Assert ($byExe.Code -eq 0 -and $byExe.Json.status -eq "ready") "--exe finds the same game"
    Assert ($null -eq (Compare-Object @(Get-Listing $game) @($before))) "detect changes nothing"
    $unsupported = Join-Path $WorkRoot "unsupported game $unicode"
    New-Item -ItemType Directory -Force -Path $unsupported | Out-Null
    $bytes = [IO.File]::ReadAllBytes($SourceExe); $bytes[0x400] = $bytes[0x400] -bxor 0xFF
    [IO.File]::WriteAllBytes((Join-Path $unsupported "swkotor.exe"), $bytes)
    $run = Invoke-Cli @("detect", "--game-dir", $unsupported, "--json")
    Assert-Document $run "detect" 3 "detect on a changed executable"
    Assert ($run.Json.status -eq "unsupported" -and -not $run.Json.result.executable.recognized) "one changed byte: unsupported, the hash check as strict as ever"
    $run = Invoke-Cli @("install", "--game-dir", $unsupported, "--json")
    Assert-Document $run "install" 3 "install on a changed executable"
    Assert ($run.Json.error.kind -eq "unsupported-executable") "install refuses it: unsupported-executable"
    $empty = Join-Path $WorkRoot "no game $unicode"
    New-Item -ItemType Directory -Force -Path $empty | Out-Null
    $run = Invoke-Cli @("detect", "--game-dir", $empty, "--json")
    Assert-Document $run "detect" 5 "detect without swkotor.exe"
    Assert ($run.Json.error.kind -eq "missing-prerequisite") "no swkotor.exe: missing-prerequisite"

    Write-Host "Case 3  dry run and config files"
    $run = Invoke-Cli @("install", "--game-dir", $game, "--high-fps", "off", "--dry-run", "--json")
    Assert-Document $run "install" 0 "install --dry-run"
    Assert ($run.Json.status -eq "planned" -and $run.Json.dryRun -and $run.Json.result.action -eq "install") "the plan: a new install"
    Assert (($run.Json.result.patches -join ",") -eq "kmrp,kmrp-controller,k1-marked-empty-containers,k1-modern-driver-compatibility") "the recommended preset's patches, High FPS Fix off"
    Assert ($run.Json.result.features.'female-talk-table' -eq $true -and $run.Json.result.features.'debug-logs' -eq $false) "recommended keeps dialogF.tlk support on and debug logs off, the shipped defaults"
    Assert ($null -eq (Compare-Object @(Get-Listing $game) @($before))) "the dry run writes nothing"
    $config = Join-Path $WorkRoot "config $unicode.json"
    [IO.File]::WriteAllText($config, "$([char]0xFEFF){`r`n  `"schemaVersion`": 1,`r`n  `"preset`": `"recommended`",`r`n  `"resolution`": `"1920x1080`",`r`n" +
        "  `"features`": { `"controller`": false, `"high-fps`": false, `"empty-containers`": false }`r`n}`r`n", [Text.UTF8Encoding]::new($false))
    $run = Invoke-Cli @("install", "--game-dir", $game, "--config", $config, "--empty-containers", "on", "--dry-run", "--json")
    Assert-Document $run "install" 0 "a config file with a byte order mark"
    Assert (($run.Json.result.patches -join ",") -eq "kmrp,k1-marked-empty-containers,k1-modern-driver-compatibility") "the config's features, then the option over it"
    Assert ($run.Json.result.resolution -eq "1920x1080") "the config's resolution"
    foreach ($bad in @(
            @('{"schemaVersion":1,"features":{"controler":false}}', "an unknown feature"),
            @('{"schemaVersion":1,"gameDir":"C:\\"}', "an unknown setting"),
            @('{"schemaVersion":2}', "another schema version"),
            @('{"preset":"recommended"}', "no schema version"),
            @('{"schemaVersion":1,"preset":"saved","preset":"recommended"}', "a name given twice"),
            @('{"schemaVersion":1,"features":{"controller":"yes"}}', "a feature that is not true or false"),
            @('{"schemaVersion":1,"features":{"debug-logs":"auto"}}', "auto for a feature without it"),
            @('{"schemaVersion":1,}', "a trailing comma"),
            @('{"schemaVersion":1} {}', "text after the object"),
            @('// comment' + "`n" + '{"schemaVersion":1}', "a comment"),
            @('[1]', "an array"))) {
        [IO.File]::WriteAllText($config, $bad[0], [Text.UTF8Encoding]::new($false))
        $run = Invoke-Cli @("install", "--game-dir", $game, "--config", $config, "--dry-run", "--json")
        Assert ($run.Code -eq 2 -and $run.Json.error.kind -eq "invalid-arguments") "config with $($bad[1]): refused, exit 2"
    }
    [IO.File]::WriteAllBytes($config, [byte[]]::new(70000))
    $run = Invoke-Cli @("install", "--game-dir", $game, "--config", $config, "--dry-run", "--json")
    Assert ($run.Code -eq 2) "a config file over 64 KB: refused"
    Assert ($null -eq (Compare-Object @(Get-Listing $game) @($before))) "refused configs write nothing"

    Write-Host "Case 4  install, again, settings, --force, verify"
    $preservedBefore = Get-Preserved $game
    $exeBefore = Get-Sha (Join-Path $game "swkotor.exe")
    $run = Invoke-Cli @("install", "--game-dir", $game, "--preset", "recommended", "--high-fps", "off", "--resolution", "1920x1080", "--non-interactive", "--json")
    Assert-Document $run "install" 0 "install"
    Assert ($run.Json.status -eq "installed" -and $run.Json.result.action -eq "install") "status installed, action install"
    Assert ($run.Json.result.verification.status -eq "ok") "the install verifies itself"
    Assert ($run.Json.messages.Count -gt 0 -and $run.Err -match "KOTOR is ready to play") "the installer's messages: in the document, and on stderr"
    Assert ($run.Json.result.installed.resolution -eq "1920x1080" -and $run.Json.result.installed.features.controller -eq $true) "the install's record: resolution and features"
    Assert ($null -eq (Compare-Object @(Get-Preserved $game) @($preservedBefore))) "talk tables, the Override mod, the font and the save are untouched"
    $log = Join-Path $game "KMRP\logs\install.log"
    Assert ((Test-Path -LiteralPath $log) -and ([IO.File]::ReadAllText($log) -match "Command line install: ")) "the install log has the run, as the window's runs"
    $profile = [Environment]::GetFolderPath([Environment+SpecialFolder]::UserProfile)
    Assert (-not $run.Err.Contains($profile) -and -not (($run.Json.messages -join " ").Contains($profile))) "the messages carry no user profile path"
    $installed = Get-Listing $game

    $run = Invoke-Cli @("install", "--game-dir", $game, "--high-fps", "off", "--resolution", "1920x1080", "--json")
    Assert-Document $run "install" 0 "the same install again"
    Assert ($run.Json.status -eq "unchanged" -and $run.Json.result.action -eq "unchanged") "the same build and settings: unchanged"
    Assert ($null -eq (Compare-Object @(Get-Listing $game) @($installed))) "nothing in the folder changed"

    $run = Invoke-Cli @("install", "--game-dir", $game, "--high-fps", "off", "--controller", "off", "--json")
    Assert-Document $run "install" 0 "install with the controller off"
    Assert ($run.Json.status -eq "settings-applied" -and $run.Json.result.action -eq "apply-settings") "a changed setting is applied in place, as Apply New Settings does"
    Assert (-not ([IO.File]::ReadAllText((Join-Path $game "patch_config.toml")) -match 'id = "kmrp-controller"')) "the controller patch is out of patch_config.toml"
    Assert ($run.Json.result.installed.resolution -eq "1920x1080") "the resolution stays"
    $run = Invoke-Cli @("verify", "--game-dir", $game, "--controller", "off", "--json")
    Assert-Document $run "verify" 0 "verify --controller off"
    $run = Invoke-Cli @("verify", "--game-dir", $game, "--controller", "on", "--json")
    Assert-Document $run "verify" 6 "verify --controller on, which was not installed"
    Assert (($run.Json.result.problems -join " ") -match "Native Controller Support is installed off") "verify says which setting differs"
    $run = Invoke-Cli @("verify", "--game-dir", $game, "--preset", "recommended", "--high-fps", "off", "--json")
    Assert ($run.Code -eq 6) "verify against the recommended preset finds the controller off"
    $run = Invoke-Cli @("install", "--game-dir", $game, "--preset", "installed", "--json")
    Assert ($run.Code -eq 0 -and $run.Json.status -eq "unchanged") "--preset installed keeps the install's own settings: unchanged"
    $run = Invoke-Cli @("install", "--game-dir", $game, "--preset", "installed", "--force", "--json")
    Assert ($run.Code -eq 0 -and $run.Json.result.action -eq "reinstall" -and $run.Json.result.installed.features.controller -eq $false) "--force installs again, with the install's settings"
    Assert ($null -eq (Compare-Object @(Get-Preserved $game) @($preservedBefore))) "the player's files are still untouched"

    Write-Host "Case 5  a damaged install is found and repaired"
    Remove-Item -LiteralPath (Join-Path $game "patches\kmrp.dll")
    $run = Invoke-Cli @("verify", "--game-dir", $game, "--json")
    Assert-Document $run "verify" 6 "verify with KMRP's module gone"
    Assert (($run.Json.result.problems -join " ") -match "kmrp\.dll") "verify names the missing module"
    $run = Invoke-Cli @("detect", "--game-dir", $game, "--json")
    Assert ($run.Json.status -eq "needs-repair") "detect says it needs repair"
    $run = Invoke-Cli @("install", "--game-dir", $game, "--preset", "installed", "--json")
    Assert ($run.Code -eq 0 -and $run.Json.result.action -eq "repair" -and $run.Json.result.verification.status -eq "ok") "install repairs it"

    Write-Host "Case 6  refusals: a newer build, a damaged record, missing files"
    $manifest = Join-Path $game "KMRP\kpm.manifest"
    $manifestBytes = [IO.File]::ReadAllBytes($manifest)
    $text = [IO.File]::ReadAllText($manifest) -replace '(?m)^built\t.*$', "built`t2099-01-01T00:00:00+02:00"
    [IO.File]::WriteAllText($manifest, $text, [Text.UTF8Encoding]::new($false))
    $state = Get-Listing $game
    $run = Invoke-Cli @("install", "--game-dir", $game, "--json")
    Assert-Document $run "install" 4 "install over a newer build"
    Assert ($run.Json.error.kind -eq "conflict" -and $null -eq (Compare-Object @(Get-Listing $game) @($state))) "refused as a conflict, and nothing changed"
    $run = Invoke-Cli @("install", "--game-dir", $game, "--dry-run", "--json")
    Assert ($run.Code -eq 4) "the dry run refuses it the same way"
    $run = Invoke-Cli @("detect", "--game-dir", $game, "--json")
    Assert ($run.Json.status -eq "newer-install" -and $run.Json.result.installBlocked.kind -eq "conflict") "detect: newer-install, and why an install is blocked"
    [IO.File]::WriteAllText($manifest, "garbage`r`n", [Text.UTF8Encoding]::new($false))
    $run = Invoke-Cli @("install", "--game-dir", $game, "--json")
    Assert ($run.Code -eq 4 -and $run.Json.error.kind -eq "conflict") "a damaged record: conflict"
    $run = Invoke-Cli @("uninstall", "--game-dir", $game, "--json")
    Assert ($run.Code -eq 4) "uninstall refuses a damaged record too"
    [IO.File]::WriteAllBytes($manifest, $manifestBytes)
    $run = Invoke-Cli @("verify", "--game-dir", $game, "--json")
    Assert ($run.Code -eq 0) "the record put back, the install verifies"

    $bare = New-Fixture "prerequisites"
    Remove-Item -LiteralPath (Join-Path $bare "swkotor.ini")
    $run = Invoke-Cli @("install", "--game-dir", $bare, "--json")
    Assert-Document $run "install" 5 "install without swkotor.ini"
    Assert ($run.Json.error.kind -eq "missing-prerequisite") "missing-prerequisite"
    [IO.File]::WriteAllText((Join-Path $bare "swkotor.ini"), "[Graphics Options]`r`nWidth=800`r`nHeight=600`r`n")
    Remove-Item -LiteralPath (Join-Path $bare "binkw32.dll")
    $bareBefore = Get-Listing $bare
    $run = Invoke-Cli @("install", "--game-dir", $bare, "--json")
    Assert ($run.Code -eq 5 -and $run.Json.error.kind -eq "missing-prerequisite") "install without binkw32.dll: exit 5"
    Assert ($null -eq (Compare-Object @(Get-Listing $bare) @($bareBefore))) "the refused installs wrote nothing"

    Write-Host "Case 7  an install that fails halfway is rolled back"
    $broken = New-Fixture "rollback"
    # A file where the install needs its patches folder: it fails after it has begun.
    [IO.File]::WriteAllText((Join-Path $broken "patches"), "in the way")
    $brokenBefore = Get-Listing $broken
    $run = Invoke-Cli @("install", "--game-dir", $broken, "--high-fps", "off", "--resolution", "1920x1080", "--json")
    Assert ($run.Code -eq 1 -and $run.Json.error.kind -eq "installation-error") "the failed install: exit 1, installation-error (got $($run.Code): $($run.Json.error.message))"
    Assert (($run.Json.error.message) -match "undone") "it says what it changed was undone"
    $after = @(Get-Listing $broken | Where-Object { $_ -notmatch $kept })
    Assert ($null -eq (Compare-Object $after @($brokenBefore))) "the folder is as it was, file for file"
    $run = Invoke-Cli @("detect", "--game-dir", $broken, "--json")
    Assert ($run.Json.status -eq "ready") "and KMRP is not installed"

    Write-Host "Case 8  uninstall restores the folder exactly"
    $run = Invoke-Cli @("uninstall", "--game-dir", $game, "--dry-run", "--json")
    Assert-Document $run "uninstall" 0 "uninstall --dry-run"
    Assert ($run.Json.status -eq "planned" -and $run.Json.result.remove.Count -gt 0 -and ($run.Json.result.putBack -join " ") -match "binkw32") "the plan lists what goes and what comes back"
    $state = Get-Listing $game
    Assert ($null -eq (Compare-Object @(Get-Listing $game) @($state))) "the dry run changed nothing"
    $run = Invoke-Cli @("uninstall", "--game-dir", $game, "--json")
    Assert-Document $run "uninstall" 0 "uninstall"
    Assert ($run.Json.status -eq "restored" -and $run.Json.result.after -eq "ready") "restored, and the game is ready for an install again"
    $after = @(Get-Listing $game | Where-Object { $_ -notmatch $kept })
    Assert ($null -eq (Compare-Object $after @($before))) "every file as before the install, but the kept backup and log"
    Assert ((Get-Sha (Join-Path $game "swkotor.exe")) -eq $exeBefore) "swkotor.exe as it was"
    $run = Invoke-Cli @("uninstall", "--game-dir", $game, "--json")
    Assert ($run.Code -eq 0 -and $run.Json.status -eq "not-installed") "uninstall again: not-installed, exit 0"
    $run = Invoke-Cli @("verify", "--game-dir", $game, "--json")
    Assert ($run.Code -eq 6 -and $run.Json.status -eq "not-installed") "verify with nothing installed: exit 6"

    Write-Host "Case 9  a game KOTOR Patch Manager manages"
    New-Item -ItemType Directory -Force -Path $kpmPatches | Out-Null
    [IO.File]::WriteAllText($kpmSettings, "{`r`n  `"GamePath`": `"`",`r`n  `"PatchesPath`": `"" +
        ($kpmPatches -replace '\\', '\\') + "`",`r`n  `"CheckedPatchIds`": []`r`n}", [Text.UTF8Encoding]::new($false))
    $managed = New-Fixture "kpm"
    [IO.File]::WriteAllText((Join-Path $managed "patch_config.toml"), "# KOTOR Patch Manager's`r`n[[patches]]`r`nid = `"someone-elses`"`r`n")
    $managedBefore = Get-Listing $managed
    $run = Invoke-Cli @("detect", "--game-dir", $managed, "--json")
    Assert ($run.Json.result.route -eq "kpm-managed" -and $run.Json.result.kpmFile -eq "patch_config.toml") "detect: kpm-managed, and the file that says so"
    $run = Invoke-Cli @("install", "--game-dir", $managed, "--high-fps", "off", "--resolution", "1920x1080", "--json")
    Assert-Document $run "install" 0 "install for KOTOR Patch Manager"
    Assert ($run.Json.result.route -eq "kpm-managed" -and $run.Json.result.installed.kpmManaged) "installed for KPM"
    Assert ((Get-Sha (Join-Path $managed "patch_config.toml")) -eq ($managedBefore | Where-Object { $_ -like "\patch_config.toml *" }).Split(" ")[-1]) "KPM's patch_config.toml is left to it"
    Assert (Test-Path -LiteralPath (Join-Path $kpmPatches "KMRP.kpatch")) "KMRP.kpatch is in KPM's patch folder"
    $run = Invoke-Cli @("uninstall", "--game-dir", $managed, "--json")
    Assert ($run.Code -eq 0 -and -not (Test-Path -LiteralPath (Join-Path $kpmPatches "KMRP.kpatch"))) "uninstall takes the .kpatch out of KPM's folder"
    $after = @(Get-Listing $managed | Where-Object { $_ -notmatch $kept })
    Assert ($null -eq (Compare-Object $after @($managedBefore))) "the KPM game's folder is as it was"
    Remove-Item -LiteralPath $kpmSettings

    Write-Host "Case 10  the window's operation and the command line make the same install"
    $window = New-Fixture "window"
    $cli = New-Fixture "cli"
    $process = Start-Process -FilePath $Installer -ArgumentList @("--in-place", "`"$(Join-Path $window 'swkotor.exe')`"", "1920x1080") -Wait -PassThru
    Assert ($process.ExitCode -eq 0) "the --in-place switch (ApplyInPlace, the window's Install) installs"
    $run = Invoke-Cli @("install", "--game-dir", $cli, "--preset", "saved", "--resolution", "1920x1080", "--json")
    Assert ($run.Code -eq 0) "the command line installs with the saved preset, the window's settings"
    # Some files name the game's own path or the time of the install, and so differ by
    # that alone: kpm_install_state.json (GameExePath, CreatedAt, UpdatedAt), the manifest's
    # rows, KMRP\dpi.manifest (the executable's path), and KOTOR Patch Manager's backup of
    # the executable, swkotor.exe.backup.<yyyyMMdd_HHmmss> with its .json (WriteKpmBackup).
    # They are compared without it.
    $differs = '^\\KMRP\\logs\\|^\\kpm_install_state\.json |^\\KMRP\\kpm\.manifest |^\\KMRP\\dpi\.manifest |\.backup\.\d{8}_\d{6}\.json '
    $timeless = { param($line) $line -replace '\.backup\.\d{8}_\d{6}', '.backup.TIME' }
    $windowFiles = @(Get-Listing $window | Where-Object { $_ -notmatch $differs } | ForEach-Object { & $timeless $_ })
    $cliFiles = @(Get-Listing $cli | Where-Object { $_ -notmatch $differs } | ForEach-Object { & $timeless $_ })
    Assert ($windowFiles.Count -gt 10 -and $null -eq (Compare-Object $windowFiles $cliFiles)) "the two game folders are the same, file for file"
    $state = { param($folder) ([IO.File]::ReadAllText((Join-Path $folder "kpm_install_state.json")) -replace
        '"(GameExePath|CreatedAt|UpdatedAt)": "[^"]*"', '"$1": ""') }
    Assert ((& $state $window) -eq (& $state $cli)) "kpm_install_state.json is the same but for the path and the time"
    $rows = { param($folder) @([IO.File]::ReadAllLines((Join-Path $folder "KMRP\kpm.manifest")) |
        Where-Object { $_ -notmatch '^file\t(kpm_install_state\.json|swkotor\.exe\.backup\.\d{8}_\d{6}\.json)\t' } | ForEach-Object { & $timeless $_ }) }
    Assert ($null -eq (Compare-Object (& $rows $window) (& $rows $cli))) "KMRP\kpm.manifest is the same but for those files' names and hashes"
    foreach ($folder in @($window, $cli)) { Invoke-Cli @("uninstall", "--game-dir", $folder, "--quiet") | Out-Null }

    Write-Host "Case 11  the 514081 executables (KMRP_TRANSLATED_EXES)"
    $translated = @(($env:KMRP_TRANSLATED_EXES -split ';') | Where-Object { $_ -and (Test-Path -LiteralPath $_) })
    if ($translated.Count -eq 0) { Write-Host "  SKIP  KMRP_TRANSLATED_EXES names no executable" }
    $index = 0
    foreach ($exe in $translated) {
        $index++
        $folder = New-Fixture "translated$index" $exe
        $run = Invoke-Cli @("detect", "--game-dir", $folder, "--json")
        Assert ($run.Code -eq 0 -and $run.Json.result.executable.build -eq "514081") "$index`: detect says build 514081"
        Assert (-not ($run.Json.result.features | Where-Object { $_.key -eq "high-fps" }).available) "$index`: High FPS Fix is not available on it"
        $run = Invoke-Cli @("install", "--game-dir", $folder, "--high-fps", "on", "--dry-run", "--json")
        Assert ($run.Code -eq 2 -and $run.Json.error.message -match "High FPS Fix") "$index`: High FPS Fix asked for explicitly: refused, exit 2"
        $run = Invoke-Cli @("install", "--game-dir", $folder, "--dry-run", "--json")
        Assert ($run.Code -eq 0 -and ($run.Json.result.patches -join ",") -eq "kmrp,kmrp-controller") "$index`: recommended installs KMRP's two patches, the others said to be left out"
        Assert (($run.Json.result.notes -join " ") -match "Not installed on the") "$index`: the plan says what is left out"
    }
}
finally {
    $env:LOCALAPPDATA = $playerLocalAppData
    if ($null -eq $playerKpmVariable) { Remove-Item Env:KMRP_TEST_KPM_SETTINGS -ErrorAction SilentlyContinue }
    else { $env:KMRP_TEST_KPM_SETTINGS = $playerKpmVariable }
}
$playerSettingsAfter = if (Test-Path -LiteralPath $playerSettings) { Get-Sha $playerSettings } else { "none" }
Assert ($playerSettingsAfter -eq $playerSettingsBefore) "the player's KMRP settings file is unchanged"

if ($script:failures -gt 0) {
    Write-Host "$($script:failures) check(s) failed. Work folder: $WorkRoot" -ForegroundColor Red
    exit 1
}
Remove-Item -LiteralPath $WorkRoot -Recurse -Force -ErrorAction SilentlyContinue
Write-Host "Test-HeadlessInstaller: all checks passed"
exit 0
