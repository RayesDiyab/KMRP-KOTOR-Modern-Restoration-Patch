using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.Win32.SafeHandles;

namespace Kmrp
{
    /// <summary>The installer's command line for unattended installs (modpacks, scripts):
    /// detect, install, verify and uninstall, documented in docs/headless-installer.md. It
    /// runs the window's own operations (PatchOperations.ApplyInPlace, ApplySettings,
    /// Restore) with the window's own refusals, and adds only what a script needs: options
    /// checked strictly, a JSON config file, a dry run, JSON on stdout, and exit codes that
    /// say what went wrong (ExitCode). It never asks anything and never opens a window.
    /// Settings chosen here hold for the run alone (KmrpSettings.ForThisRunOnly), so a
    /// player's own Advanced Settings are never changed. The older switches (--in-place,
    /// --restore and the rest, Program.Main) are unchanged.</summary>
    internal static class CommandLine
    {
        /// <summary>The exit codes, which are part of the documented interface: a code never
        /// changes meaning.</summary>
        internal static class ExitCode
        {
            internal const int Success = 0;
            internal const int InstallationError = 1;
            internal const int InvalidArguments = 2;
            internal const int UnsupportedExecutable = 3;
            internal const int Conflict = 4;
            internal const int MissingPrerequisite = 5;
            internal const int VerificationFailed = 6;
            internal const int RollbackIncomplete = 7;
        }

        internal const int SchemaVersion = 1;
        private const long ConfigLimit = 64 * 1024;

        private static readonly string[] Commands = { "detect", "install", "verify", "uninstall", "help", "version" };
        private static readonly string[] Switches = { "json", "dry-run", "quiet", "non-interactive", "force", "help" };
        private static readonly string[] Presets = { "recommended", "saved", "installed" };

        /// <summary>Whether these arguments are the command line's rather than an older
        /// switch's or none (the window). Every older switch starts with "--" (Program.Main,
        /// ArtPreparation.WorkerSwitch), so any first word that does not is the command line's,
        /// and a mistyped command is answered with exit code 2 and what was wrong, not the
        /// older switches' bare 64.</summary>
        internal static bool Handles(string[] args)
        {
            if (args == null || args.Length == 0)
                return false;
            string first = args[0];
            return !first.StartsWith("--", StringComparison.Ordinal) || first == "--help" || first == "--version";
        }

        // ------------------------------------------------------------ the run

        private sealed class UsageError : Exception
        {
            internal UsageError(string message) : base(message) { }
        }

        private sealed class Run
        {
            internal string Command;
            internal readonly Dictionary<string, string> Options = new Dictionary<string, string>();
            internal readonly List<string> Positional = new List<string>();
            // --json anywhere in the arguments: a run that stops on a bad argument before the
            // options are read still answers in JSON.
            internal bool JsonAsked;
            internal bool Json { get { return JsonAsked || Options.ContainsKey("json"); } }
            internal bool Quiet { get { return Options.ContainsKey("quiet"); } }
            internal bool DryRun { get { return Options.ContainsKey("dry-run"); } }
            internal readonly List<object> Messages = new List<object>();
            internal string Executable;
            internal Output Out;
        }

        internal static int Execute(string[] args)
        {
            Output output = Output.Open();
            Run run = new Run();
            run.Out = output;
            run.JsonAsked = Array.IndexOf(args, "--json") >= 0;
            Fields document = new Fields();
            try
            {
                Parse(args, run);
                if (run.Command == "help" || run.Options.ContainsKey("help"))
                {
                    output.Line(Help(run.Command == "help" && run.Positional.Count > 0 ? run.Positional[0] : run.Command));
                    return ExitCode.Success;
                }
                if (run.Command == "version")
                    return Version(run, document);
                Fields result;
                int code;
                switch (run.Command)
                {
                    case "detect": code = Detect(run, out result); break;
                    case "install": code = Install(run, out result); break;
                    case "verify": code = Verify(run, out result); break;
                    case "uninstall": code = Uninstall(run, out result); break;
                    default: throw new UsageError("Unknown command: " + run.Command);
                }
                return Finish(run, document, code, result, null, null);
            }
            catch (UsageError error)
            {
                return Finish(run, document, ExitCode.InvalidArguments, null, "invalid-arguments", error.Message);
            }
            catch (Exception error)
            {
                FailureKind kind = Failure.KindOf(error);
                return Finish(run, document, CodeFor(kind), null, KpmEditionOperations.FailureName(kind), error.Message);
            }
            finally
            {
                output.Dispose();
            }
        }

        private static int CodeFor(FailureKind kind)
        {
            switch (kind)
            {
                case FailureKind.Unsupported: return ExitCode.UnsupportedExecutable;
                case FailureKind.Conflict: return ExitCode.Conflict;
                case FailureKind.MissingPrerequisite: return ExitCode.MissingPrerequisite;
                case FailureKind.RollbackIncomplete: return ExitCode.RollbackIncomplete;
                default: return ExitCode.InstallationError;
            }
        }

        /// <summary>Writes the outcome: one JSON document on stdout with --json, else the
        /// error on stderr (the messages were written as they came).</summary>
        private static int Finish(Run run, Fields document, int code, Fields result, string errorKind, string errorMessage)
        {
            if (errorMessage != null)
                errorMessage = Redact(errorMessage);
            if (run.Json)
            {
                document.Set("schemaVersion", SchemaVersion);
                document.Set("command", run.Command);
                document.Set("ok", code == ExitCode.Success);
                document.Set("exitCode", code);
                document.Set("status", result == null ? (errorKind == null ? null : "error") : result.Get("status"));
                document.Set("installer", InstallerFields());
                document.Set("gameDir", run.Executable == null ? null : Path.GetDirectoryName(run.Executable));
                document.Set("dryRun", run.DryRun);
                if (result != null)
                    result.RemoveAll(pair => pair.Key == "status");
                document.Set("result", result);
                document.Set("messages", run.Messages);
                Fields error = null;
                if (errorMessage != null)
                {
                    error = new Fields();
                    error.Set("kind", errorKind);
                    error.Set("message", errorMessage);
                }
                document.Set("error", error);
                run.Out.Line(Json.Write(document));
            }
            else if (errorMessage != null)
            {
                run.Out.Error("Error (" + errorKind + "): " + errorMessage);
                if (code == ExitCode.InvalidArguments)
                    run.Out.Error("Run with --help for the commands and options.");
            }
            return code;
        }

        private static Fields InstallerFields()
        {
            Fields installer = new Fields();
            installer.Set("version", GoldPatch.PatchVersion);
            installer.Set("build", BuildStamp.Current.HasValue ? BuildStamp.Text(BuildStamp.Current.Value) : null);
            return installer;
        }

        /// <summary>A message for the screen and the log: the user profile's path is shown as
        /// %USERPROFILE%, so logs and output pasted into a bug report do not carry the
        /// player's account name.</summary>
        internal static string Redact(string text)
        {
            if (String.IsNullOrEmpty(text))
                return text;
            string profile = Environment.GetFolderPath(Environment.SpecialFolder.UserProfile);
            if (String.IsNullOrEmpty(profile) || profile.Length < 4)
                return text;
            return Regex.Replace(text, Regex.Escape(profile.TrimEnd('\\')) + "(?![\\w.-])", "%USERPROFILE%",
                RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
        }

        /// <summary>The report handed to the install and restore: each message to the screen
        /// (stderr with --json, which keeps stdout to the one document), into the result's
        /// messages, and into the game's install log as the window logs it.</summary>
        private static Action<string> Reporter(Run run, string logName)
        {
            return delegate(string message)
            {
                string shown = Redact(message);
                lock (run.Messages)
                    run.Messages.Add(shown);
                if (!run.Quiet)
                {
                    if (run.Json)
                        run.Out.Error(shown);
                    else
                        run.Out.Line(shown);
                }
                if (logName != null)
                {
                    try { PatchOperations.AppendLog(run.Executable, logName + ": " + shown); }
                    catch { }
                }
            };
        }

        private static void Say(Run run, string message)
        {
            Reporter(run, null)(message);
        }

        // ------------------------------------------------------------ parsing

        private static void Parse(string[] args, Run run)
        {
            string first = args[0];
            run.Command = first == "--help" || first == "-h" || first == "/?" ? "help" : first == "--version" ? "version" : first;
            if (Array.IndexOf(Commands, run.Command) < 0)
                throw new UsageError("Unknown command: " + first);
            for (int i = 1; i < args.Length; i++)
            {
                string arg = args[i];
                if (arg == "-h" || arg == "/?")
                    arg = "--help";
                if (!arg.StartsWith("--", StringComparison.Ordinal))
                {
                    if (run.Command == "help" && run.Positional.Count == 0)
                    {
                        run.Positional.Add(arg);
                        continue;
                    }
                    throw new UsageError("Unexpected argument: " + arg);
                }
                string name = arg.Substring(2), value = null;
                int equals = name.IndexOf('=');
                if (equals >= 0)
                {
                    value = name.Substring(equals + 1);
                    name = name.Substring(0, equals);
                }
                name = name.ToLowerInvariant();
                if (!Allowed(run.Command, name))
                    throw new UsageError(Known(name)
                        ? "--" + name + " does not apply to " + run.Command + "."
                        : "Unknown option: --" + name + ".");
                if (run.Options.ContainsKey(name))
                    throw new UsageError("--" + name + " is given twice.");
                if (Array.IndexOf(Switches, name) >= 0)
                {
                    if (value != null)
                        throw new UsageError("--" + name + " takes no value.");
                    run.Options[name] = "";
                    continue;
                }
                if (value == null)
                {
                    if (i + 1 >= args.Length || (args[i + 1].StartsWith("--", StringComparison.Ordinal)))
                        throw new UsageError("--" + name + " needs a value.");
                    value = args[++i];
                }
                if (value.Length == 0)
                    throw new UsageError("--" + name + " needs a value.");
                run.Options[name] = value;
            }
        }

        private static bool Known(string name)
        {
            return Array.IndexOf(Switches, name) >= 0 || IsFeature(name) ||
                Array.IndexOf(new[] { "game-dir", "exe", "preset", "config", "resolution" }, name) >= 0;
        }

        private static bool IsFeature(string name)
        {
            return Array.IndexOf(KpmEditionOperations.FeatureKeys(), name) >= 0;
        }

        /// <summary>Which options each command takes.</summary>
        private static bool Allowed(string command, string name)
        {
            if (name == "help")
                return true;
            bool game = name == "game-dir" || name == "exe";
            bool common = name == "json" || name == "quiet" || name == "non-interactive";
            bool choice = name == "preset" || name == "config" || IsFeature(name);
            switch (command)
            {
                case "detect": return game || common;
                case "install": return game || common || choice || name == "resolution" || name == "dry-run" || name == "force";
                case "verify": return game || common || choice;
                case "uninstall": return game || common || name == "dry-run";
                case "version": return name == "json";
                default: return false;
            }
        }

        /// <summary>The executable --game-dir or --exe names, as a full path. A path is the
        /// caller's and is not trusted: wildcards, device paths and anything but a folder or
        /// an .exe file are refused before anything reads it.</summary>
        private static string ResolveExecutable(Run run)
        {
            string folder, exe;
            bool hasFolder = run.Options.TryGetValue("game-dir", out folder);
            bool hasExe = run.Options.TryGetValue("exe", out exe);
            if (hasFolder == hasExe)
                throw new UsageError(hasFolder ? "Give --game-dir or --exe, not both." : "--game-dir or --exe is required.");
            string given = hasFolder ? folder : exe;
            if (given.IndexOfAny(new[] { '*', '?', '"', '<', '>', '|', '\0' }) >= 0 ||
                given.StartsWith("\\\\?\\", StringComparison.Ordinal) || given.StartsWith("\\\\.\\", StringComparison.Ordinal))
                throw new UsageError("The path is not one the installer accepts: " + given);
            string full;
            try { full = Path.GetFullPath(given.Trim()); }
            catch (Exception error) { throw new UsageError("The path is not valid (" + error.Message + "): " + given); }
            if (hasFolder)
            {
                full = full.TrimEnd('\\', '/');
                if (full.Length == 2 && full[1] == ':')
                    full += "\\";
                if (File.Exists(full))
                    throw new UsageError("--game-dir names a file; give the folder that holds swkotor.exe, or use --exe.");
                if (!Directory.Exists(full))
                    throw new UsageError("The game folder was not found: " + full);
                RefuseStoreEdition(full);
                string found = null;
                foreach (string path in Directory.GetFiles(full, "*.exe"))
                    if (String.Equals(Path.GetFileName(path), "swkotor.exe", StringComparison.OrdinalIgnoreCase))
                        found = path;
                if (found == null)
                    throw Failure.Tag(new FileNotFoundException("swkotor.exe was not found in the game folder.",
                        Path.Combine(full, "swkotor.exe")), FailureKind.MissingPrerequisite);
                return Path.GetFullPath(found);
            }
            if (!String.Equals(Path.GetExtension(full), ".exe", StringComparison.OrdinalIgnoreCase))
                throw new UsageError("--exe must name the game's .exe file.");
            if (Directory.Exists(full))
                throw new UsageError("--exe names a folder; use --game-dir.");
            RefuseStoreEdition(full);
            if (!File.Exists(full))
                throw Failure.Tag(new FileNotFoundException("The executable was not found.", full), FailureKind.MissingPrerequisite);
            return full;
        }

        /// <summary>A path in the Microsoft Store (Xbox) edition: exit 3, unsupported-executable,
        /// with the reason, rather than "swkotor.exe was not found" (StoreEdition, 2026-12-08).</summary>
        private static void RefuseStoreEdition(string path)
        {
            if (StoreEdition.Recognize(path) != null)
                throw Failure.Tag(new NotSupportedException(StoreEdition.Message), FailureKind.Unsupported);
        }

        // ------------------------------------------------------------ choices

        /// <summary>The settings this run uses: a preset, then the config file's features, then
        /// the feature options; set in KmrpSettings for this run only. Returns the settings that
        /// were named explicitly (config or option), with their values; High FPS Fix's "auto"
        /// is not among them. `forVerify`: no preset is assumed, so only what was named counts.</summary>
        private static Dictionary<string, bool> ApplyChoices(Run run, GameExecutable exe, bool forVerify,
            out bool presetGiven, out string resolution)
        {
            Config config = null;
            string configPath;
            if (run.Options.TryGetValue("config", out configPath))
                config = Config.Read(configPath);
            string preset;
            if (!run.Options.TryGetValue("preset", out preset))
                preset = config != null && config.Preset != null ? config.Preset : null;
            presetGiven = preset != null;
            if (preset == null)
                preset = "recommended";
            preset = preset.ToLowerInvariant();
            if (Array.IndexOf(Presets, preset) < 0)
                throw new UsageError("Unknown preset: " + preset + ". Use recommended, saved or installed.");
            switch (preset)
            {
                case "saved":
                    KmrpSettings.ForThisRunOnly();
                    break;
                case "installed":
                    Dictionary<string, bool> installed = KpmEditionOperations.InstalledFeatures(run.Executable);
                    if (installed == null)
                        throw new UsageError("--preset installed needs an installed KMRP that records its settings, " +
                            "and there is none here.");
                    KmrpSettings.UseDefaultsForThisRun();
                    foreach (KeyValuePair<string, bool> setting in installed)
                        if (IsFeature(setting.Key))
                            KpmEditionOperations.SetFeature(setting.Key, setting.Value);
                    break;
                default:
                    KmrpSettings.UseDefaultsForThisRun();
                    break;
            }

            Dictionary<string, bool> named = new Dictionary<string, bool>();
            Dictionary<string, bool?> chosen = new Dictionary<string, bool?>();
            if (config != null)
                foreach (KeyValuePair<string, bool?> feature in config.Features)
                    chosen[feature.Key] = feature.Value;
            foreach (string key in KpmEditionOperations.FeatureKeys())
            {
                string value;
                if (run.Options.TryGetValue(key, out value))
                    chosen[key] = ParseSwitch(key, value);
            }
            foreach (KeyValuePair<string, bool?> feature in chosen)
            {
                KpmEditionOperations.SetFeature(feature.Key, feature.Value);
                if (feature.Value.HasValue)
                    named[feature.Key] = feature.Value.Value;
                string leftOut = KpmEditionOperations.FeatureLeftOut(feature.Key, exe);
                if (leftOut != null && feature.Value == true && !forVerify)
                    throw new UsageError(KpmEditionOperations.FeatureName(feature.Key) + " (" + feature.Key + ") was asked " +
                        "for, and it cannot be installed here. " + leftOut + " Leave it out or set it off.");
            }

            if (!run.Options.TryGetValue("resolution", out resolution))
                resolution = config != null ? config.Resolution : null;
            if (forVerify && presetGiven)
            {
                Dictionary<string, bool> all = new Dictionary<string, bool>();
                foreach (string key in KpmEditionOperations.FeatureKeys())
                    all[key] = KpmEditionOperations.Feature(key);
                return all;
            }
            return named;
        }

        private static bool? ParseSwitch(string key, string value)
        {
            switch (value.ToLowerInvariant())
            {
                case "on": case "true": return true;
                case "off": case "false": return false;
                case "auto":
                    if (key == "high-fps")
                        return null;
                    break;
            }
            throw new UsageError("--" + key + " takes on or off" + (key == "high-fps" ? " or auto" : "") + ", not " + value + ".");
        }

        /// <summary>The size swkotor.ini starts the game at: "auto" (the default) is the
        /// window's choice, the display's current size where KMRP covers it
        /// (ResolutionSelection.Start); without a display the older --in-place switch's
        /// default. An install over KMRP keeps the size already in swkotor.ini either way.</summary>
        private static int[] ChooseResolution(Run run, string value)
        {
            if (value == null || String.Equals(value, "auto", StringComparison.OrdinalIgnoreCase))
            {
                int[] start = ResolutionSelection.Start();
                if (start != null)
                    return start;
                Say(run, "This PC reports no display size KMRP can use, so the game starts at " +
                    IniOperations.DefaultWidth.ToString(CultureInfo.InvariantCulture) + "x" +
                    IniOperations.DefaultHeight.ToString(CultureInfo.InvariantCulture) + "; it can be changed in the game.");
                return new[] { IniOperations.DefaultWidth, IniOperations.DefaultHeight };
            }
            int width, height;
            try { Program.ParseResolution(value, out width, out height); }
            catch (ArgumentException error) { throw new UsageError(error.Message); }
            catch (InvalidDataException error) { throw new UsageError(error.Message); }
            return new[] { width, height };
        }

        // ------------------------------------------------------------ commands

        private static int Version(Run run, Fields document)
        {
            if (run.Json)
            {
                document.Set("schemaVersion", SchemaVersion);
                document.Set("command", "version");
                document.Set("ok", true);
                document.Set("exitCode", ExitCode.Success);
                document.Set("installer", InstallerFields());
                run.Out.Line(Json.Write(document));
            }
            else
                run.Out.Line("KMRP " + GoldPatch.PatchVersion + (BuildStamp.Current.HasValue
                    ? " (build " + BuildStamp.Text(BuildStamp.Current.Value) + ")" : ""));
            return ExitCode.Success;
        }

        private static int Detect(Run run, out Fields result)
        {
            run.Executable = ResolveExecutable(run);
            result = KpmEditionOperations.Detect(run.Executable);
            string status = (string)result.Get("status");
            if (!run.Json && !run.Quiet)
                WriteDetect(run, result);
            return status == "not-found" ? ExitCode.MissingPrerequisite
                : status == "unsupported" ? ExitCode.UnsupportedExecutable : ExitCode.Success;
        }

        private static void WriteDetect(Run run, Fields result)
        {
            Fields exe = (Fields)result.Get("executable");
            run.Out.Line("Game folder: " + Redact(Path.GetDirectoryName(run.Executable)));
            run.Out.Line("Status: " + result.Get("status"));
            if (exe != null)
                run.Out.Line("Executable: " + (exe.Get("description") ?? "not one KMRP supports") +
                    (exe.Get("build") != null ? ", build " + exe.Get("build") : "") + ", SHA-256 " + exe.Get("sha256"));
            if (result.Get("route") != null)
                run.Out.Line("Route: " + result.Get("route") + (result.Get("kpmFile") != null
                    ? " (" + result.Get("kpmFile") + " is KOTOR Patch Manager's)" : ""));
            Fields installed = (Fields)result.Get("installed");
            if (installed != null && (string)installed.Get("kind") == "kmrp")
            {
                run.Out.Line("Installed: KMRP " + installed.Get("version") + ", build " + (installed.Get("build") ?? "undated") +
                    " (" + (installed.Get("comparedToInstaller") ?? "unknown") + " than or as this installer)");
                if (installed.Get("needsRepair") != null)
                    run.Out.Line("Needs repair: " + installed.Get("needsRepair"));
            }
            Fields blocked = (Fields)result.Get("installBlocked");
            if (blocked != null)
                run.Out.Line("An install would be refused (" + blocked.Get("kind") + "): " + Redact((string)blocked.Get("message")));
            object features = result.Get("features");
            if (features != null)
                foreach (object item in (List<object>)features)
                {
                    Fields feature = (Fields)item;
                    run.Out.Line("  " + ((string)feature.Get("key")).PadRight(22) + " default " +
                        Json.Text(feature.Get("default")).PadRight(6) + ((bool)feature.Get("available") ? "" : " not available") +
                        (feature.Get("note") != null ? "  " + feature.Get("note") : ""));
                }
            object warnings = result.Get("warnings");
            if (warnings != null)
                foreach (object warning in (List<object>)warnings)
                    run.Out.Line("Warning: " + warning);
        }

        private static int Install(Run run, out Fields result)
        {
            run.Executable = ResolveExecutable(run);
            GameExecutable exe = GameExecutable.Identify(run.Executable);
            bool presetGiven;
            string resolutionValue;
            ApplyChoices(run, exe, false, out presetGiven, out resolutionValue);
            int[] size = ChooseResolution(run, resolutionValue);
            bool force = run.Options.ContainsKey("force");

            if (run.DryRun)
            {
                result = KpmEditionOperations.PlanInstall(run.Executable, size[0], size[1], force);
                result.Set("status", "planned");
                if (!run.Json && !run.Quiet)
                    WritePlan(run, result);
                return ExitCode.Success;
            }

            // The checks the dry run makes, for the action's name; Install makes them again.
            string action = KpmEditionOperations.InstallAction(run.Executable, force);
            Action<string> report = Reporter(run, "Command line " + action);
            result = new Fields();
            result.Set("action", action);
            if (action == "unchanged")
            {
                Say(run, "This build of KMRP is already installed with these settings. Nothing was changed.");
                result.Set("status", "unchanged");
            }
            else if (action == "apply-settings")
            {
                PatchOperations.ApplySettings(run.Executable, report, null);
                result.Set("status", "settings-applied");
            }
            else
            {
                PatchOperations.ApplyInPlace(run.Executable, size[0], size[1], report, null);
                result.Set("status", "installed");
            }
            Fields detected = KpmEditionOperations.Detect(run.Executable);
            result.Set("route", detected.Get("route"));
            result.Set("installed", detected.Get("installed"));
            Fields verified = KpmEditionOperations.Verify(run.Executable, null);
            result.Set("verification", verified);
            if ((string)verified.Get("status") != "ok")
            {
                foreach (object problem in (List<object>)verified.Get("problems"))
                    run.Out.Error("Verification: " + Redact((string)problem));
                result.Set("status", "verification-failed");
                return ExitCode.VerificationFailed;
            }
            return ExitCode.Success;
        }

        private static void WritePlan(Run run, Fields plan)
        {
            run.Out.Line("Dry run: nothing was changed.");
            run.Out.Line("Action: " + plan.Get("action"));
            run.Out.Line("Route: " + plan.Get("route"));
            run.Out.Line("Starts at: " + plan.Get("resolution"));
            object patches = plan.Get("patches");
            if (patches != null)
                run.Out.Line("Patches: " + String.Join(", ", ((List<object>)patches).ConvertAll(p => (string)p).ToArray()));
            Fields features = (Fields)plan.Get("features");
            foreach (KeyValuePair<string, object> feature in features)
                run.Out.Line("  " + feature.Key.PadRight(22) + ((bool)feature.Value ? "on" : "off"));
            Fields writes = (Fields)plan.Get("writes");
            foreach (object write in (List<object>)writes.Get("gameFolder"))
                run.Out.Line("Writes: " + write);
            foreach (object write in (List<object>)writes.Get("outside"))
                run.Out.Line("Changes: " + write);
            foreach (object note in (List<object>)plan.Get("notes"))
                run.Out.Line("Note: " + Redact((string)note));
        }

        private static int Verify(Run run, out Fields result)
        {
            run.Executable = ResolveExecutable(run);
            bool presetGiven;
            string resolutionValue;
            Dictionary<string, bool> expected = null;
            if (run.Options.ContainsKey("preset") || run.Options.ContainsKey("config") ||
                Array.Exists(KpmEditionOperations.FeatureKeys(), key => run.Options.ContainsKey(key)))
                expected = ApplyChoices(run, GameExecutable.Identify(run.Executable), true, out presetGiven, out resolutionValue);
            result = KpmEditionOperations.Verify(run.Executable, expected);
            string status = (string)result.Get("status");
            if (!run.Json && !run.Quiet)
            {
                run.Out.Line("Verify: " + status);
                foreach (object problem in (List<object>)result.Get("problems"))
                    run.Out.Line("Problem: " + Redact((string)problem));
                foreach (object warning in (List<object>)result.Get("warnings"))
                    run.Out.Line("Warning: " + Redact((string)warning));
            }
            return status == "ok" ? ExitCode.Success : ExitCode.VerificationFailed;
        }

        private static int Uninstall(Run run, out Fields result)
        {
            run.Executable = ResolveExecutable(run);
            Fields plan = KpmEditionOperations.PlanRestore(run.Executable);
            string action = (string)plan.Get("action");
            if (run.DryRun || action == "not-installed")
            {
                result = plan;
                result.Set("status", action == "not-installed" ? "not-installed" : "planned");
                if (!run.Json && !run.Quiet)
                {
                    run.Out.Line((run.DryRun ? "Dry run: nothing was changed. " : "") + (action == "not-installed"
                        ? "KMRP is not installed in this game folder." : "Action: " + action));
                    if (run.DryRun && action == "restore")
                    {
                        foreach (object name in (List<object>)plan.Get("remove"))
                            run.Out.Line("Removes: " + name);
                        foreach (object name in (List<object>)plan.Get("keepChanged"))
                            run.Out.Line("Keeps (changed since install): " + name);
                        foreach (object name in (List<object>)plan.Get("putBack"))
                            run.Out.Line("Puts back: " + name);
                    }
                }
                return ExitCode.Success;
            }
            PatchOperations.Restore(run.Executable, Reporter(run, "Command line uninstall"), null);
            result = new Fields();
            result.Set("status", "restored");
            result.Set("action", action);
            Fields after = KpmEditionOperations.Detect(run.Executable);
            result.Set("after", after.Get("status"));
            return ExitCode.Success;
        }

        // ------------------------------------------------------------ help

        internal static string Help(string command)
        {
            string name = "KMRP-Windows-" + GoldPatch.PatchVersion + ".exe";
            StringBuilder text = new StringBuilder();
            switch (command)
            {
                case "detect":
                    text.AppendLine("Usage: " + name + " detect (--game-dir DIR | --exe FILE) [--json] [--quiet]");
                    text.AppendLine("Reports the executable, what is installed, the route and the features. Changes nothing.");
                    text.AppendLine("Exit codes: 0 supported, 3 unsupported executable (or the Microsoft Store edition),");
                    text.AppendLine("5 swkotor.exe not found, 2 bad arguments.");
                    return text.ToString().TrimEnd();
                case "install":
                    text.AppendLine("Usage: " + name + " install (--game-dir DIR | --exe FILE) [--preset recommended|saved|installed]");
                    text.AppendLine("       [--config FILE.json] [--FEATURE on|off ...] [--resolution auto|WxH] [--dry-run] [--force]");
                    text.AppendLine("       [--json] [--quiet] [--non-interactive]");
                    text.AppendLine("Installs, upgrades, repairs or applies changed settings, as the window's button does.");
                    text.AppendLine("Already installed with the same build and settings: nothing changes (--force installs again).");
                    text.AppendLine("Settings: the preset (default recommended), then the config file, then the options.");
                    text.AppendLine("They hold for this run only; the player's saved Advanced Settings are not changed.");
                    break;
                case "verify":
                    text.AppendLine("Usage: " + name + " verify (--game-dir DIR | --exe FILE) [--preset ...] [--config FILE.json]");
                    text.AppendLine("       [--FEATURE on|off ...] [--json] [--quiet]");
                    text.AppendLine("Checks that the install is whole; with a preset, a config or features, that it was made with them.");
                    text.AppendLine("Exit codes: 0 whole, 6 not whole or not installed.");
                    return text.ToString().TrimEnd();
                case "uninstall":
                    text.AppendLine("Usage: " + name + " uninstall (--game-dir DIR | --exe FILE) [--dry-run] [--json] [--quiet]");
                    text.AppendLine("Restores the original files, as Restore Original does. Nothing installed: exit 0.");
                    return text.ToString().TrimEnd();
                default:
                    text.AppendLine("KMRP " + GoldPatch.PatchVersion + " installer, command line");
                    text.AppendLine();
                    text.AppendLine("Usage: " + name + " COMMAND [options]");
                    text.AppendLine("  detect     what the game folder holds; changes nothing");
                    text.AppendLine("  install    install, upgrade, repair or apply settings");
                    text.AppendLine("  verify     check an install");
                    text.AppendLine("  uninstall  restore the original files");
                    text.AppendLine("  help [COMMAND], --help    this text, or a command's");
                    text.AppendLine("  version, --version        the installer's version");
                    text.AppendLine();
                    text.AppendLine("Common options: --game-dir DIR or --exe FILE, --json (one JSON document on stdout,");
                    text.AppendLine("messages on stderr), --quiet, --non-interactive (accepted; nothing ever asks).");
                    break;
            }
            text.AppendLine();
            text.AppendLine("Features (--FEATURE on|off; in a config file under \"features\" as true or false):");
            foreach (string key in KpmEditionOperations.FeatureKeys())
            {
                bool? shipped = KpmEditionOperations.FeatureDefault(key);
                text.AppendLine("  --" + key.PadRight(22) + KpmEditionOperations.FeatureName(key) + ", default " +
                    (shipped.HasValue ? (shipped.Value ? "on" : "off") : "auto (on above 60 Hz; on, off or auto)"));
            }
            text.AppendLine();
            text.AppendLine("Exit codes: 0 success, 1 installation error, 2 invalid arguments, 3 unsupported executable,");
            text.AppendLine("4 conflict, 5 missing prerequisite, 6 verification failed, 7 rollback incomplete.");
            // A player has the installer, not the repository: the page itself (2026-12-08).
            text.AppendLine("The guide, with examples for batch files, PowerShell and modpacks:");
            text.AppendLine("https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/blob/master/docs/headless-installer.md");
            return text.ToString().TrimEnd();
        }

        // ------------------------------------------------------------ config file

        /// <summary>The JSON config file (schema version 1, docs/headless-installer.md):
        /// schemaVersion, and optionally preset, resolution and features. Anything else, a
        /// duplicate name, a wrong type or a file over 64 KB is refused.</summary>
        private sealed class Config
        {
            internal string Preset;
            internal string Resolution;
            internal readonly List<KeyValuePair<string, bool?>> Features = new List<KeyValuePair<string, bool?>>();

            internal static Config Read(string path)
            {
                string full;
                try { full = Path.GetFullPath(path); }
                catch (Exception error) { throw new UsageError("The config path is not valid (" + error.Message + ")."); }
                if (!File.Exists(full))
                    throw new UsageError("The config file was not found: " + full);
                if (new FileInfo(full).Length > ConfigLimit)
                    throw new UsageError("The config file is larger than 64 KB.");
                string text;
                try { text = File.ReadAllText(full, new UTF8Encoding(false, true)); }
                catch (DecoderFallbackException) { throw new UsageError("The config file is not UTF-8."); }
                if (text.Length > 0 && text[0] == '\uFEFF')
                    text = text.Substring(1);
                object parsed;
                try { parsed = Json.Parse(text); }
                catch (FormatException error) { throw new UsageError("The config file is not valid JSON: " + error.Message); }
                Fields root = parsed as Fields;
                if (root == null)
                    throw new UsageError("The config file must hold one JSON object.");
                Config config = new Config();
                object version = root.Get("schemaVersion");
                if (!(version is long) || (long)version != SchemaVersion)
                    throw new UsageError("The config file needs \"schemaVersion\": " +
                        SchemaVersion.ToString(CultureInfo.InvariantCulture) + ".");
                foreach (KeyValuePair<string, object> pair in root)
                {
                    switch (pair.Key)
                    {
                        case "schemaVersion":
                            break;
                        case "preset":
                            config.Preset = Text(pair, "preset");
                            break;
                        case "resolution":
                            config.Resolution = Text(pair, "resolution");
                            break;
                        case "features":
                            Fields features = pair.Value as Fields;
                            if (features == null)
                                throw new UsageError("\"features\" in the config file must be an object.");
                            foreach (KeyValuePair<string, object> feature in features)
                            {
                                if (!IsFeature(feature.Key))
                                    throw new UsageError("Unknown feature in the config file: \"" + feature.Key + "\".");
                                if (feature.Value is bool)
                                    config.Features.Add(new KeyValuePair<string, bool?>(feature.Key, (bool)feature.Value));
                                else if (feature.Key == "high-fps" && "auto".Equals(feature.Value))
                                    config.Features.Add(new KeyValuePair<string, bool?>(feature.Key, null));
                                else
                                    throw new UsageError("\"" + feature.Key + "\" in the config file must be true or false" +
                                        (feature.Key == "high-fps" ? " or \"auto\"." : "."));
                            }
                            break;
                        default:
                            throw new UsageError("Unknown setting in the config file: \"" + pair.Key + "\".");
                    }
                }
                return config;
            }

            private static string Text(KeyValuePair<string, object> pair, string name)
            {
                string value = pair.Value as string;
                if (String.IsNullOrEmpty(value))
                    throw new UsageError("\"" + name + "\" in the config file must be a non-empty string.");
                return value;
            }
        }

        // ------------------------------------------------------------ JSON

        /// <summary>JSON written and read without a library. Written: Fields as objects,
        /// lists as arrays, everything outside ASCII as \u escapes, so the document is the
        /// same bytes in any console code page. Read strictly (RFC 8259): no comments, no
        /// trailing commas, no duplicate names, nothing after the value, at most 32 levels.
        /// Objects are read as Fields, arrays as List&lt;object&gt;, integers as long.</summary>
        internal static class Json
        {
            internal static string Write(object value)
            {
                StringBuilder text = new StringBuilder();
                Append(text, value);
                return text.ToString();
            }

            /// <summary>A value as it reads in a line of text: on, off, or the value.</summary>
            internal static string Text(object value)
            {
                if (value is bool)
                    return (bool)value ? "on" : "off";
                return value == null ? "null" : Convert.ToString(value, CultureInfo.InvariantCulture);
            }

            private static void Append(StringBuilder text, object value)
            {
                if (value == null)
                    text.Append("null");
                else if (value is bool)
                    text.Append((bool)value ? "true" : "false");
                else if (value is int || value is long)
                    text.Append(Convert.ToString(value, CultureInfo.InvariantCulture));
                else if (value is string)
                    AppendString(text, (string)value);
                else if (value is Fields)
                {
                    text.Append('{');
                    bool first = true;
                    foreach (KeyValuePair<string, object> pair in (Fields)value)
                    {
                        if (!first)
                            text.Append(',');
                        first = false;
                        AppendString(text, pair.Key);
                        text.Append(':');
                        Append(text, pair.Value);
                    }
                    text.Append('}');
                }
                else if (value is System.Collections.IEnumerable)
                {
                    text.Append('[');
                    bool first = true;
                    foreach (object item in (System.Collections.IEnumerable)value)
                    {
                        if (!first)
                            text.Append(',');
                        first = false;
                        Append(text, item);
                    }
                    text.Append(']');
                }
                else
                    AppendString(text, Convert.ToString(value, CultureInfo.InvariantCulture));
            }

            private static void AppendString(StringBuilder text, string value)
            {
                text.Append('"');
                foreach (char c in value)
                {
                    switch (c)
                    {
                        case '"': text.Append("\\\""); break;
                        case '\\': text.Append("\\\\"); break;
                        case '\n': text.Append("\\n"); break;
                        case '\r': text.Append("\\r"); break;
                        case '\t': text.Append("\\t"); break;
                        default:
                            if (c < 0x20 || c > 0x7E)
                                text.Append("\\u").Append(((int)c).ToString("x4", CultureInfo.InvariantCulture));
                            else
                                text.Append(c);
                            break;
                    }
                }
                text.Append('"');
            }

            internal static object Parse(string text)
            {
                int position = 0;
                object value = ParseValue(text, ref position, 0);
                SkipSpace(text, ref position);
                if (position != text.Length)
                    throw Error("unexpected text after the value", position);
                return value;
            }

            private static FormatException Error(string what, int position)
            {
                return new FormatException(what + " at character " + (position + 1).ToString(CultureInfo.InvariantCulture) + ".");
            }

            private static void SkipSpace(string text, ref int position)
            {
                while (position < text.Length &&
                       (text[position] == ' ' || text[position] == '\t' || text[position] == '\n' || text[position] == '\r'))
                    position++;
            }

            private static object ParseValue(string text, ref int position, int depth)
            {
                if (depth > 32)
                    throw Error("too deeply nested", position);
                SkipSpace(text, ref position);
                if (position >= text.Length)
                    throw Error("a value was expected", position);
                char c = text[position];
                if (c == '{')
                {
                    Fields fields = new Fields();
                    position++;
                    SkipSpace(text, ref position);
                    if (position < text.Length && text[position] == '}')
                    {
                        position++;
                        return fields;
                    }
                    while (true)
                    {
                        SkipSpace(text, ref position);
                        if (position >= text.Length || text[position] != '"')
                            throw Error("a name in quotes was expected", position);
                        string name = ParseString(text, ref position);
                        if (fields.Exists(pair => pair.Key == name))
                            throw Error("\"" + name + "\" is given twice", position);
                        SkipSpace(text, ref position);
                        if (position >= text.Length || text[position] != ':')
                            throw Error("':' was expected", position);
                        position++;
                        fields.Add(new KeyValuePair<string, object>(name, ParseValue(text, ref position, depth + 1)));
                        SkipSpace(text, ref position);
                        if (position < text.Length && text[position] == ',')
                        {
                            position++;
                            continue;
                        }
                        if (position < text.Length && text[position] == '}')
                        {
                            position++;
                            return fields;
                        }
                        throw Error("',' or '}' was expected", position);
                    }
                }
                if (c == '[')
                {
                    List<object> list = new List<object>();
                    position++;
                    SkipSpace(text, ref position);
                    if (position < text.Length && text[position] == ']')
                    {
                        position++;
                        return list;
                    }
                    while (true)
                    {
                        list.Add(ParseValue(text, ref position, depth + 1));
                        SkipSpace(text, ref position);
                        if (position < text.Length && text[position] == ',')
                        {
                            position++;
                            continue;
                        }
                        if (position < text.Length && text[position] == ']')
                        {
                            position++;
                            return list;
                        }
                        throw Error("',' or ']' was expected", position);
                    }
                }
                if (c == '"')
                    return ParseString(text, ref position);
                if (Literal(text, ref position, "true"))
                    return true;
                if (Literal(text, ref position, "false"))
                    return false;
                if (Literal(text, ref position, "null"))
                    return null;
                Match number = Regex.Match(text.Substring(position), "^-?(0|[1-9][0-9]*)(\\.[0-9]+)?([eE][+-]?[0-9]+)?");
                if (number.Success && number.Length > 0)
                {
                    position += number.Length;
                    long whole;
                    if (!number.Groups[2].Success && !number.Groups[3].Success &&
                        Int64.TryParse(number.Value, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out whole))
                        return whole;
                    return Double.Parse(number.Value, NumberStyles.Float, CultureInfo.InvariantCulture);
                }
                throw Error("a value was expected", position);
            }

            private static bool Literal(string text, ref int position, string word)
            {
                if (String.CompareOrdinal(text, position, word, 0, word.Length) != 0)
                    return false;
                position += word.Length;
                return true;
            }

            private static string ParseString(string text, ref int position)
            {
                StringBuilder value = new StringBuilder();
                position++;
                while (true)
                {
                    if (position >= text.Length)
                        throw Error("the string does not end", position);
                    char c = text[position++];
                    if (c == '"')
                        return value.ToString();
                    if (c < 0x20)
                        throw Error("a control character inside a string", position - 1);
                    if (c != '\\')
                    {
                        value.Append(c);
                        continue;
                    }
                    if (position >= text.Length)
                        throw Error("the string does not end", position);
                    char escape = text[position++];
                    switch (escape)
                    {
                        case '"': value.Append('"'); break;
                        case '\\': value.Append('\\'); break;
                        case '/': value.Append('/'); break;
                        case 'b': value.Append('\b'); break;
                        case 'f': value.Append('\f'); break;
                        case 'n': value.Append('\n'); break;
                        case 'r': value.Append('\r'); break;
                        case 't': value.Append('\t'); break;
                        case 'u':
                            int code;
                            if (position + 4 > text.Length || !Int32.TryParse(text.Substring(position, 4), NumberStyles.AllowHexSpecifier,
                                    CultureInfo.InvariantCulture, out code))
                                throw Error("a \\u escape needs four hex digits", position);
                            value.Append((char)code);
                            position += 4;
                            break;
                        default:
                            throw Error("an unknown escape \\" + escape, position - 1);
                    }
                }
            }
        }

        // ------------------------------------------------------------ console

        /// <summary>stdout and stderr for an installer that is a window program: a handle the
        /// caller redirected (a pipe or a file) is written as UTF-8; otherwise the console of
        /// the process that started it, attached for the run (AttachConsole), and written
        /// with WriteConsoleW so any path shows as it is. With neither, output goes nowhere,
        /// and the exit code still says how it went.</summary>
        internal sealed class Output : IDisposable
        {
            private const int StdOutput = -11, StdError = -12, AttachParent = -1;
            private const uint FileTypeChar = 2, FileTypeDisk = 1, FileTypePipe = 3;

            [DllImport("kernel32.dll", SetLastError = true)]
            private static extern IntPtr GetStdHandle(int which);
            [DllImport("kernel32.dll")]
            private static extern uint GetFileType(IntPtr handle);
            [DllImport("kernel32.dll", SetLastError = true)]
            private static extern bool AttachConsole(int processId);
            [DllImport("kernel32.dll", SetLastError = true)]
            private static extern bool FreeConsole();
            [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
            private static extern bool WriteConsoleW(IntPtr console, string text, int length, out int written, IntPtr reserved);
            [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
            private static extern IntPtr CreateFileW(string name, uint access, uint share, IntPtr security, uint disposition,
                uint flags, IntPtr template);
            [DllImport("kernel32.dll")]
            private static extern bool CloseHandle(IntPtr handle);

            private readonly object gate = new object();
            private Stream outStream, errorStream;
            private IntPtr console = IntPtr.Zero;
            private bool attached;

            internal static Output Open()
            {
                Output output = new Output();
                IntPtr outHandle = GetStdHandle(StdOutput), errorHandle = GetStdHandle(StdError);
                bool outRedirected = Redirected(outHandle), errorRedirected = Redirected(errorHandle);
                if (outRedirected)
                    output.outStream = new FileStream(new SafeFileHandle(outHandle, false), FileAccess.Write);
                if (errorRedirected)
                    output.errorStream = new FileStream(new SafeFileHandle(errorHandle, false), FileAccess.Write);
                if (!outRedirected || !errorRedirected)
                {
                    output.attached = AttachConsole(AttachParent);
                    if (output.attached)
                    {
                        const uint GenericWrite = 0x40000000, ShareWrite = 2, OpenExisting = 3;
                        output.console = CreateFileW("CONOUT$", GenericWrite, ShareWrite, IntPtr.Zero, OpenExisting, 0, IntPtr.Zero);
                        if (output.console == new IntPtr(-1))
                            output.console = IntPtr.Zero;
                    }
                }
                return output;
            }

            private static bool Redirected(IntPtr handle)
            {
                if (handle == IntPtr.Zero || handle == new IntPtr(-1))
                    return false;
                uint type = GetFileType(handle);
                return type == FileTypeDisk || type == FileTypePipe;
            }

            internal void Line(string text)
            {
                Write(outStream, text);
            }

            internal void Error(string text)
            {
                Write(errorStream, text);
            }

            private void Write(Stream stream, string text)
            {
                lock (gate)
                {
                    try
                    {
                        string line = (text ?? "").Replace("\r\n", "\n").Replace("\n", "\r\n") + "\r\n";
                        if (stream != null)
                        {
                            byte[] bytes = new UTF8Encoding(false).GetBytes(line);
                            stream.Write(bytes, 0, bytes.Length);
                            stream.Flush();
                        }
                        else if (console != IntPtr.Zero)
                        {
                            int written;
                            WriteConsoleW(console, line, line.Length, out written, IntPtr.Zero);
                        }
                    }
                    catch (IOException) { }
                    catch (ObjectDisposedException) { }
                }
            }

            public void Dispose()
            {
                lock (gate)
                {
                    if (outStream != null)
                        try { outStream.Dispose(); } catch { }
                    if (errorStream != null)
                        try { errorStream.Dispose(); } catch { }
                    if (console != IntPtr.Zero)
                        CloseHandle(console);
                    console = IntPtr.Zero;
                    if (attached)
                        FreeConsole();
                    attached = false;
                }
            }
        }
    }
}
