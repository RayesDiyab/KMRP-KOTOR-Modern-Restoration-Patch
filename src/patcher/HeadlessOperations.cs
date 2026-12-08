using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;

namespace Kmrp
{
    /// <summary>Named values in a fixed order, which the command line writes as a JSON
    /// object (CommandLine.cs): each value is a string, a bool, an int, a long, null,
    /// another Fields or a List&lt;object&gt; of those. Setting a name that is already
    /// there replaces its value in place, so the order stays the order of first use.</summary>
    internal sealed class Fields : List<KeyValuePair<string, object>>
    {
        internal Fields Set(string name, object value)
        {
            int index = FindIndex(pair => pair.Key == name);
            if (index >= 0)
                this[index] = new KeyValuePair<string, object>(name, value);
            else
                Add(new KeyValuePair<string, object>(name, value));
            return this;
        }

        internal object Get(string name)
        {
            foreach (KeyValuePair<string, object> pair in this)
                if (pair.Key == name)
                    return pair.Value;
            return null;
        }
    }

    /// <summary>The command line's side of the installer (docs/headless-installer.md): what
    /// a game folder holds (Detect), what an install or a restore would do without doing it
    /// (PlanInstall, PlanRestore), whether an install is whole (Verify), and the Advanced
    /// Settings by their manifest keys. The install and the restore themselves are the
    /// window's own (Install, ApplySettings, Restore); everything here only reads, and every
    /// refusal comes from the checks those make (CheckInstall), so the command line cannot
    /// say yes where the install would say no. The executable is recognised by
    /// GameExecutable alone, as everywhere else.</summary>
    internal static partial class KpmEditionOperations
    {
        // ------------------------------------------------------------ settings by key

        /// <summary>The Advanced Settings' keys, as the manifest's settings row names them.</summary>
        internal static string[] FeatureKeys()
        {
            return (string[])SettingKeys.Clone();
        }

        /// <summary>The settings page's name for a key, or null for a key that is not one.</summary>
        internal static string FeatureName(string key)
        {
            int index = Array.IndexOf(SettingKeys, key);
            return index < 0 ? null : SettingNames[index];
        }

        /// <summary>The shipped default: true or false, or null for High FPS Fix, which
        /// follows the display unless the player chooses (KmrpSettings.HighFpsFix).</summary>
        internal static bool? FeatureDefault(string key)
        {
            switch (key)
            {
                case "high-fps": return null;
                case "debug-logs": return false;
                default: return true;
            }
        }

        /// <summary>A setting as KmrpSettings holds it now.</summary>
        internal static bool Feature(string key)
        {
            int index = Array.IndexOf(SettingKeys, key);
            if (index < 0)
                throw new ArgumentException("Unknown feature: " + key);
            return SettingValues()[index];
        }

        /// <summary>Sets one setting for this run (KmrpSettings.ForThisRunOnly or
        /// UseDefaultsForThisRun first, so nothing is saved). null for High FPS Fix: follow
        /// the display again.</summary>
        internal static void SetFeature(string key, bool? value)
        {
            if (key == "high-fps")
            {
                if (value.HasValue)
                    KmrpSettings.HighFpsFix = value.Value;
                else
                    KmrpSettings.ResetHighFpsFix();
                return;
            }
            if (!value.HasValue)
                throw new ArgumentException(FeatureName(key) + " has no automatic setting.");
            switch (key)
            {
                case "controller": KmrpSettings.ControllerSupport = value.Value; break;
                case "driver-compatibility": KmrpSettings.DriverCompatibility = value.Value; break;
                case "map-notes": KmrpSettings.MarkerFixes = value.Value; break;
                case "hd-icons": KmrpSettings.HdIcons = value.Value; break;
                case "empty-containers": KmrpSettings.MarkedEmptyContainers = value.Value; break;
                case "female-talk-table": KmrpSettings.FemaleTalkTable = value.Value; break;
                case "debug-logs": KmrpSettings.DebugLogs = value.Value; break;
                default: throw new ArgumentException("Unknown feature: " + key);
            }
        }

        /// <summary>Why a setting that is on installs nothing on this executable, or null when
        /// it installs as chosen. On build 514081 the three patches made for the original
        /// executable are left out (ChosenPatches).</summary>
        internal static string FeatureLeftOut(string key, GameExecutable exe)
        {
            if (exe != null && exe.Is514081 &&
                (key == "high-fps" || key == "empty-containers" || key == "driver-compatibility"))
                return "Not installed on the " + exe.Description + ": it is made for the original executable.";
            return null;
        }

        /// <summary>What else is worth knowing about a setting on this executable, or null.</summary>
        private static string FeatureNote(string key, GameExecutable exe)
        {
            if (exe != null && exe.Is514081 && key == "female-talk-table")
                return "The " + exe.Description + " shows a translation's female lines itself, so the option " +
                    "changes nothing on it.";
            if (key == "high-fps")
                return "Automatic: on where the display runs above 60 Hz (this one reports " +
                    KmrpSettings.DisplayRefresh.ToString(CultureInfo.InvariantCulture) + " Hz, so " +
                    (KmrpSettings.HighFpsFixAuto ? "on" : "off") + ").";
            return null;
        }

        /// <summary>The settings the install here was made with, by key (InstalledSettings), or
        /// null when nothing is installed or they cannot be read.</summary>
        internal static Dictionary<string, bool> InstalledFeatures(string targetPath)
        {
            Dictionary<string, bool> installed = InstalledSettings(Path.GetFullPath(targetPath));
            return installed == null ? null : new Dictionary<string, bool>(installed);
        }

        // ------------------------------------------------------------ detect

        /// <summary>Everything the command line's detect reports about the executable at
        /// `targetPath`. Reads only. "status" is one of not-found, unsupported, ready,
        /// installed, older-install, newer-install, needs-repair, damaged-record and
        /// legacy-install.</summary>
        internal static Fields Detect(string targetPath)
        {
            targetPath = Path.GetFullPath(targetPath);
            string folder = FolderOf(targetPath);
            Fields result = new Fields();
            if (!File.Exists(targetPath))
            {
                result.Set("status", "not-found");
                result.Set("executable", null);
                return result;
            }
            GameExecutable exe = GameExecutable.Identify(targetPath);
            bool legacy = IsStandaloneInstall(targetPath);
            result.Set("status", DetectStatus(targetPath, exe, legacy));
            result.Set("executable", ExecutableFields(targetPath, exe, legacy));
            if (exe == null && !legacy)
                return result;

            Fields prerequisites = new Fields();
            prerequisites.Set("swkotorIni", File.Exists(IniOperations.PathForExecutable(targetPath)));
            prerequisites.Set("binkw32", File.Exists(GamePath.Combine(folder, BinkName)) ||
                ReadRecords(targetPath).Exists(r => r[0] == "moved"));
            result.Set("prerequisites", prerequisites);

            string foreign = SafeForeign(targetPath, legacy);
            result.Set("route", IsInstalled(targetPath)
                ? (IsInstalledForPatchManager(targetPath) ? "kpm-managed" : "kmrp-runtime")
                : (foreign == null ? "kmrp-runtime" : "kpm-managed"));
            result.Set("kpmFile", foreign);
            result.Set("installed", InstalledFields(targetPath, legacy));
            result.Set("installBlocked", Refusal(targetPath));
            result.Set("features", FeatureList(exe));
            List<object> warnings = new List<object>();
            string talkTables = TalkTableMismatch(folder);
            if (talkTables != null)
                warnings.Add(talkTables);
            result.Set("warnings", warnings);
            return result;
        }

        private static string DetectStatus(string targetPath, GameExecutable exe, bool legacy)
        {
            if (legacy)
                return "legacy-install";
            if (exe == null)
                return "unsupported";
            if (!IsInstalled(targetPath))
                return "ready";
            if (ManifestDamage(targetPath) != null)
                return "damaged-record";
            if (NeedsRepair(targetPath) != null)
                return "needs-repair";
            int? age = CompareInstalled(targetPath);
            return age == 1 ? "newer-install" : age == -1 ? "older-install" : "installed";
        }

        private static Fields ExecutableFields(string targetPath, GameExecutable exe, bool legacy)
        {
            string hash = GoldPatch.HashFile(targetPath);
            Fields executable = new Fields();
            executable.Set("file", Path.GetFileName(targetPath));
            executable.Set("size", new FileInfo(targetPath).Length);
            executable.Set("sha256", hash.ToLowerInvariant());
            executable.Set("recognized", exe != null || legacy);
            executable.Set("edition", exe != null ? exe.Name.ToLowerInvariant() : legacy ? "kmrp-standalone" : null);
            executable.Set("description", exe != null ? exe.VersionName : legacy
                ? "swkotor.exe as an earlier KMRP, which patched it, left it" : null);
            executable.Set("build", exe == null ? null : exe.Is514081 ? "514081" : "514077");
            executable.Set("largeAddressAware", exe != null && exe.LargeAddressAwareHash != null &&
                String.Equals(exe.LargeAddressAwareHash, hash, StringComparison.OrdinalIgnoreCase));
            return executable;
        }

        private static string SafeForeign(string targetPath, bool legacy)
        {
            try { return ForeignRuntimeFile(targetPath, legacy); }
            catch (IOException) { return null; }
            catch (UnauthorizedAccessException) { return null; }
        }

        /// <summary>What is installed here, or null when nothing is.</summary>
        private static Fields InstalledFields(string targetPath, bool legacy)
        {
            if (legacy)
            {
                Fields earlier = new Fields();
                earlier.Set("kind", "kmrp-standalone");
                earlier.Set("canRestore", PatchOperations.CanRestoreStandalone(targetPath));
                return earlier;
            }
            if (!IsInstalled(targetPath))
                return null;
            Fields installed = new Fields();
            installed.Set("kind", "kmrp");
            installed.Set("version", InstalledVersion(targetPath));
            DateTimeOffset? built = InstalledBuild(targetPath);
            installed.Set("build", built.HasValue ? BuildStamp.Text(built.Value) : null);
            int? age = CompareInstalled(targetPath);
            installed.Set("comparedToInstaller", age == null ? null : age < 0 ? "older" : age > 0 ? "newer" : "same");
            installed.Set("kpmManaged", IsInstalledForPatchManager(targetPath));
            int width, height;
            installed.Set("resolution", TryReadInstalledResolution(targetPath, out width, out height)
                ? width.ToString(CultureInfo.InvariantCulture) + "x" + height.ToString(CultureInfo.InvariantCulture) : null);
            Dictionary<string, bool> settings = InstalledSettings(targetPath);
            Fields features = null;
            if (settings != null)
            {
                features = new Fields();
                foreach (string key in SettingKeys)
                {
                    bool value;
                    features.Set(key, settings.TryGetValue(key, out value) ? (object)value : null);
                }
            }
            installed.Set("features", features);
            string damage = ManifestDamage(targetPath);
            installed.Set("needsRepair", damage != null ? "KMRP's record of this install is damaged (" + damage + ")."
                : NeedsRepair(targetPath));
            return installed;
        }

        /// <summary>The manifest's version row, or null.</summary>
        private static string InstalledVersion(string targetPath)
        {
            try
            {
                foreach (string line in File.ReadAllLines(ManifestPath(targetPath), Encoding.UTF8))
                {
                    string[] parts = line.Split('\t');
                    if (parts.Length == 2 && parts[0] == "version")
                        return parts[1];
                }
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            return null;
        }

        /// <summary>Why an install would be refused now, as kind and message, or null when it
        /// would not be: Install's own checks (CheckInstall) and its guard (InstallGuard.Busy).</summary>
        private static Fields Refusal(string targetPath)
        {
            try
            {
                string busy = InstallGuard.Busy(targetPath);
                if (busy != null)
                    throw Failure.Tag(new InvalidOperationException(busy), FailureKind.Conflict);
                CheckInstall(targetPath);
                return null;
            }
            catch (Exception refusal)
            {
                Fields fields = new Fields();
                fields.Set("kind", FailureName(Failure.KindOf(refusal)));
                fields.Set("message", refusal.Message);
                return fields;
            }
        }

        /// <summary>A FailureKind as the command line's JSON names it.</summary>
        internal static string FailureName(FailureKind kind)
        {
            switch (kind)
            {
                case FailureKind.Unsupported: return "unsupported-executable";
                case FailureKind.Conflict: return "conflict";
                case FailureKind.MissingPrerequisite: return "missing-prerequisite";
                case FailureKind.RollbackIncomplete: return "rollback-incomplete";
                default: return "installation-error";
            }
        }

        /// <summary>Every setting: key, name, shipped default, and whether it installs on this
        /// executable.</summary>
        private static List<object> FeatureList(GameExecutable exe)
        {
            List<object> list = new List<object>();
            foreach (string key in SettingKeys)
            {
                Fields feature = new Fields();
                feature.Set("key", key);
                feature.Set("name", FeatureName(key));
                bool? shipped = FeatureDefault(key);
                feature.Set("default", shipped.HasValue ? (object)shipped.Value : "auto");
                string leftOut = FeatureLeftOut(key, exe);
                feature.Set("available", leftOut == null);
                feature.Set("note", leftOut ?? FeatureNote(key, exe));
                list.Add(feature);
            }
            return list;
        }

        // ------------------------------------------------------------ install plan

        /// <summary>What `install` does here with the settings as KmrpSettings holds them:
        /// "install" on a game without KMRP, "replace-legacy" over the standalone installer's,
        /// "upgrade" over an older build, "repair" over one that needs it, "reinstall" over
        /// this build, "apply-settings" when only settings differ (the window's Apply New
        /// Settings), "unchanged" when this build is installed whole with these settings.
        /// `force`: this build installed again whatever it holds.</summary>
        internal static string InstallAction(string targetPath, bool force)
        {
            targetPath = Path.GetFullPath(targetPath);
            if (IsStandaloneInstall(targetPath))
                return "replace-legacy";
            if (!IsInstalled(targetPath))
                return "install";
            if (ManifestDamage(targetPath) != null || NeedsRepair(targetPath) != null)
                return "repair";
            int? age = CompareInstalled(targetPath);
            if (age != 0)
                return "upgrade";
            if (force)
                return "reinstall";
            return ChangedSettings(targetPath) == null && InstalledSettings(targetPath) != null ? "unchanged" : "apply-settings";
        }

        /// <summary>The dry run of `install`: refuses as Install would (CheckInstall, the
        /// guard), then says what it would do. Writes nothing.</summary>
        internal static Fields PlanInstall(string targetPath, int width, int height, bool force)
        {
            targetPath = Path.GetFullPath(targetPath);
            if (!File.Exists(targetPath))
                throw Failure.Tag(new FileNotFoundException("swkotor.exe was not found.", targetPath),
                    FailureKind.MissingPrerequisite);
            string busy = InstallGuard.Busy(targetPath);
            if (busy != null)
                throw Failure.Tag(new InvalidOperationException(busy + " No changes were made."), FailureKind.Conflict);
            ResolutionCatalog.Find(width, height);
            InstallCheck check = CheckInstall(targetPath);
            string folder = FolderOf(targetPath);
            GameExecutable exe = check.Standalone ? null : GameExecutable.Identify(targetPath);
            string action = InstallAction(targetPath, force);

            Fields plan = new Fields();
            plan.Set("action", action);
            plan.Set("route", check.Engine ? "kmrp-runtime" : "kpm-managed");
            plan.Set("kpmFile", check.Foreign);
            int keptWidth = width, keptHeight = height;
            if (IsInstalled(targetPath) || check.Standalone)
                IniOperations.KeepChosenSize(targetPath, ref keptWidth, ref keptHeight, null);
            plan.Set("resolution", keptWidth.ToString(CultureInfo.InvariantCulture) + "x" +
                keptHeight.ToString(CultureInfo.InvariantCulture));

            List<string> notes = new List<string>();
            Fields features = new Fields();
            foreach (string key in SettingKeys)
                features.Set(key, Feature(key));
            plan.Set("features", features);
            if (exe != null && check.Engine)
            {
                List<string> patches = ChosenPatches(folder, notes.Add, exe);
                plan.Set("patches", patches.ConvertAll(id => (object)id));
                if (!exe.Is514081 && !patches.Contains(DriverCompatPatchId) && DriverCompatRoute(folder, null) == DriverCompatWindows7)
                    notes.Add("Modern Driver Compatibility goes in as its author's build for Windows 7 and 8, beside the game.");
            }
            else
                plan.Set("patches", null);
            string changed = ChangedSettings(targetPath);
            if (action == "apply-settings" && changed != null)
                notes.Add("Settings that differ from the install: " + changed + ".");
            if (action == "unchanged")
                notes.Add("This build is installed with these settings already; nothing would change. --force installs it again.");
            string talkTables = TalkTableMismatch(folder);
            if (talkTables != null)
                notes.Add(talkTables);
            plan.Set("writes", PlannedWrites(targetPath, exe, check, action));
            plan.Set("notes", notes.ConvertAll(n => (object)n));
            return plan;
        }

        /// <summary>Where an install writes, as paths relative to the game folder, and what it
        /// changes outside it. Every one is recorded in KMRP\kpm.manifest or its own manifest
        /// and undone by `uninstall`.</summary>
        private static Fields PlannedWrites(string targetPath, GameExecutable exe, InstallCheck check, string action)
        {
            Fields writes = new Fields();
            if (action == "unchanged")
            {
                writes.Set("gameFolder", new List<object>());
                writes.Set("outside", new List<object>());
                return writes;
            }
            List<object> inside = new List<object>();
            if (check.Engine)
            {
                inside.Add(BinkName + " (KOTOR Patch Manager's proxy; the game's own is kept as " + BinkMovedName + ")");
                inside.Add(RuntimeName);
                inside.Add(ConfigName);
                inside.Add(PatchFolder + "\\*.dll");
                inside.Add(OptionsName);
                if (KmrpSettings.ControllerSupport)
                    inside.Add(ControllerOptionsName);
                if (exe == null || !exe.Is514081)
                    inside.Add(KpmStateName);
                if (exe != null && !exe.IsSteam)
                    inside.Add("swkotor.exe (the 4 GB flag in its header, unless it is set already)");
            }
            inside.Add(PatchFolder + "\\" + PackName);
            inside.Add("swkotor.ini (display keys; the original is kept in " + KmrpFolder.IniBackup + ")");
            inside.Add(KmrpFolder.Name + "\\ (manifest, licences, OpenAL Soft, controller.ini, logs, backups)");
            if (!check.Engine && KpmPatchesFolder() == null)
                inside.Add(KpatchFolderName + "\\ (KMRP's .kpatch files for KOTOR Patch Manager)");
            writes.Set("gameFolder", inside);

            List<object> outside = new List<object>();
            outside.Add("The Windows high-DPI setting for this swkotor.exe (HKCU AppCompatFlags Layers)");
            outside.Add("The art cache in %LOCALAPPDATA%\\KMRP\\cache");
            if ((exe == null || !exe.Is514081) && KpmPatchesFolder() != null)
                outside.Add("KMRP's .kpatch files in KOTOR Patch Manager's patch folder");
            writes.Set("outside", outside);
            return writes;
        }

        // ------------------------------------------------------------ restore plan

        /// <summary>The dry run of `uninstall`: what Restore would do here. Writes nothing.
        /// "action" is not-installed, restore or restore-legacy.</summary>
        internal static Fields PlanRestore(string targetPath)
        {
            targetPath = Path.GetFullPath(targetPath);
            Fields plan = new Fields();
            if (!File.Exists(targetPath))
                throw Failure.Tag(new FileNotFoundException("swkotor.exe was not found.", targetPath),
                    FailureKind.MissingPrerequisite);
            bool legacy = IsStandaloneInstall(targetPath);
            if (!IsInstalled(targetPath) && !legacy)
            {
                plan.Set("action", "not-installed");
                return plan;
            }
            string busy = InstallGuard.Busy(targetPath);
            if (busy != null)
                throw Failure.Tag(new InvalidOperationException(busy + " No changes were made."), FailureKind.Conflict);
            if (!IsInstalled(targetPath))
            {
                plan.Set("action", "restore-legacy");
                plan.Set("canRestore", PatchOperations.CanRestoreStandalone(targetPath));
                return plan;
            }
            RequireReadableManifest(targetPath);
            string folder = FolderOf(targetPath);
            List<string[]> records = ReadRecords(targetPath);
            bool engine = records.Exists(r => r[0] == "moved");
            bool handedOver = engine && RuntimeChangedSinceInstall(folder, records);
            string untouched;
            plan.Set("action", "restore");
            plan.Set("route", engine ? "kmrp-runtime" : "kpm-managed");
            plan.Set("kpmTookOver", handedOver);
            bool whole = handedOver && KpmHoldsOnlyKmrp(targetPath, out untouched);
            plan.Set("kpmRuntimeRemoved", whole);
            List<object> remove = new List<object>(), keep = new List<object>();
            // K1DC's settings and log, as Restore removes them (RemoveDriverCompatRunFiles).
            if (!handedOver || whole)
                foreach (string name in DriverCompatRunFiles)
                    if (records.Exists(r => r[0] == DriverCompatRunRow && r[1] == name) &&
                        File.Exists(GamePath.Combine(folder, name)))
                        remove.Add(name);
            foreach (string[] record in records)
            {
                if (record[0] != "file" || (handedOver && IsRuntimeRecord(record)))
                    continue;
                string path = GamePath.Combine(folder, record[1]);
                if (!File.Exists(path))
                    continue;
                (GoldPatch.HashFile(path) == record[2] ? remove : keep).Add(record[1]);
            }
            plan.Set("remove", remove);
            plan.Set("keepChanged", keep);
            plan.Set("putBack", records.FindAll(r => r[0] == "moved").ConvertAll(r => (object)(r[2] + " back to " + r[1])));
            plan.Set("largeAddressAwareCleared", records.Exists(r => r[0] == "laa"));
            plan.Set("kpatchesRemoved", records.FindAll(r => r[0] == "kpatch").Count);
            return plan;
        }

        // ------------------------------------------------------------ verify

        /// <summary>Whether the install here is whole: KMRP's record readable and finished,
        /// every file it recorded still there, the game's own binkw32.dll still aside, the
        /// executable one KMRP knows, and, where `expected` names settings, the install made
        /// with them. A file that changed since install is a warning, not a problem: KOTOR
        /// Patch Manager's Apply rewrites them, and a player's edits are theirs (NeedsRepair).
        /// "status" is ok, failed or not-installed.</summary>
        internal static Fields Verify(string targetPath, IDictionary<string, bool> expected)
        {
            targetPath = Path.GetFullPath(targetPath);
            Fields result = new Fields();
            List<object> problems = new List<object>(), warnings = new List<object>();
            result.Set("status", "failed");
            if (!File.Exists(targetPath))
            {
                problems.Add("swkotor.exe was not found.");
                return Finish(result, problems, warnings);
            }
            if (IsStandaloneInstall(targetPath))
            {
                problems.Add("An earlier KMRP, which patched swkotor.exe, is installed. Installing replaces it.");
                return Finish(result, problems, warnings);
            }
            if (!IsInstalled(targetPath))
            {
                result.Set("status", "not-installed");
                problems.Add("KMRP is not installed in this game folder.");
                return Finish(result, problems, warnings);
            }
            string folder = FolderOf(targetPath);
            GameExecutable exe = GameExecutable.Identify(targetPath);
            result.Set("executable", ExecutableFields(targetPath, exe, false));
            if (exe == null)
                problems.Add("swkotor.exe is not a version KMRP supports.");
            string damage = ManifestDamage(targetPath);
            if (damage != null)
            {
                problems.Add("KMRP's record of this install is damaged (" + damage + ").");
                return Finish(result, problems, warnings);
            }
            string repair = NeedsRepair(targetPath);
            if (repair != null)
                problems.Add(repair);
            result.Set("installed", InstalledFields(targetPath, false));

            List<string[]> records = ReadRecords(targetPath);
            int checkedFiles = 0;
            foreach (string[] record in records)
            {
                if (record[0] != "file")
                    continue;
                checkedFiles++;
                string path = GamePath.Combine(folder, record[1]);
                if (!File.Exists(path))
                {
                    if (record[1] != KmrpFolder.ControllerSettings)
                        AddOnce(problems, record[1] + " is missing.");
                }
                else if (GoldPatch.HashFile(path) != record[2])
                    warnings.Add(record[1] + " changed since it was installed.");
            }
            foreach (string[] rename in records.FindAll(r => r[0] == "moved"))
            {
                string moved = GamePath.Combine(folder, rename[2]);
                if (!File.Exists(moved))
                    problems.Add("The game's own " + rename[1] + ", kept as " + rename[2] + ", is missing.");
                else if (GoldPatch.HashFile(moved) != rename[3])
                    warnings.Add(rename[2] + " is not the file the install kept aside.");
            }
            result.Set("checkedFiles", checkedFiles);

            bool engine = records.Exists(r => r[0] == "moved");
            if (engine && File.Exists(GamePath.Combine(folder, ConfigName)) && !RuntimeChangedSinceInstall(folder, records))
            {
                List<string> ids = ConfiguredPatches(folder);
                if (!ids.Contains(PatchId))
                    problems.Add(ConfigName + " does not load KMRP's patch.");
                Dictionary<string, bool> recorded = InstalledSettings(targetPath);
                bool controller;
                if (recorded != null && recorded.TryGetValue("controller", out controller) &&
                    controller != ids.Contains(ControllerPatchId))
                    problems.Add(ConfigName + (controller ? " does not load" : " loads") + " the controller patch, " +
                        "which the install recorded " + (controller ? "on." : "off."));
            }

            int? age = CompareInstalled(targetPath);
            if (age == -1)
                warnings.Add("The KMRP installed here is an older build than this installer. Installing upgrades it.");
            else if (age == 1)
                warnings.Add("The KMRP installed here is a newer build than this installer.");

            if (expected != null && expected.Count > 0)
            {
                Dictionary<string, bool> installed = InstalledSettings(targetPath);
                if (installed == null)
                    problems.Add("The install here does not record its settings, so they cannot be compared.");
                else
                    foreach (KeyValuePair<string, bool> want in expected)
                    {
                        bool was;
                        if (!installed.TryGetValue(want.Key, out was))
                            problems.Add(FeatureName(want.Key) + " is not recorded by the install.");
                        else if (was != want.Value)
                            problems.Add(FeatureName(want.Key) + " is installed " + (was ? "on" : "off") +
                                ", not " + (want.Value ? "on" : "off") + ".");
                    }
            }
            string talkTables = TalkTableMismatch(folder);
            if (talkTables != null)
                warnings.Add(talkTables);
            if (problems.Count == 0)
                result.Set("status", "ok");
            return Finish(result, problems, warnings);
        }

        private static void AddOnce(List<object> list, string text)
        {
            if (!list.Contains(text))
                list.Add(text);
        }

        private static Fields Finish(Fields result, List<object> problems, List<object> warnings)
        {
            result.Set("problems", problems);
            result.Set("warnings", warnings);
            return result;
        }
    }
}
