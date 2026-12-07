// OpenAL Soft's two files in KMRP's folder (KMRP\soft_oal.dll and its licence), through the
// installer's own code (KpmEdition.cs: WriteOwnedUnlessTheirs, the install journal, RemoveOwned,
// RollBack, IsRuntimeRecord), in a throwaway folder: written and recorded, a player's own kept
// and never removed, one replaced after install kept, a failed install undone, a file in use,
// and either install route leaving them to Restore Original. Test-OpenAlInstall.py compiles
// this with the installer's sources and runs it; no game, no settings of the player's.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;

namespace Kmrp
{
    internal static class OpenAlInstallSelfTest
    {
        private const BindingFlags Any = BindingFlags.NonPublic | BindingFlags.Public | BindingFlags.Static;
        private static readonly Type Ops = typeof(KpmEditionOperations);
        private static readonly Type JournalType = Ops.GetNestedType("InstallJournal", BindingFlags.NonPublic);
        private static int failures;
        private static readonly List<string> said = new List<string>();

        private static void Check(bool ok, string what)
        {
            if (!ok)
            {
                Console.WriteLine("FAIL " + what);
                failures++;
            }
        }

        private static object Call(string name, params object[] args)
        {
            try { return Ops.GetMethod(name, Any).Invoke(null, args); }
            catch (TargetInvocationException e) { throw e.InnerException; }
        }

        private static object NewJournal(string exe)
        {
            return Activator.CreateInstance(JournalType, BindingFlags.NonPublic | BindingFlags.Instance, null,
                new object[] { exe, 1920, 1080 }, null);
        }

        private static List<string[]> Rows(object journal)
        {
            return (List<string[]>)JournalType.GetField("Rows", BindingFlags.NonPublic | BindingFlags.Instance).GetValue(journal);
        }

        private static void Finish(object journal)
        {
            JournalType.GetMethod("Finish", BindingFlags.NonPublic | BindingFlags.Instance).Invoke(journal, null);
        }

        private static readonly Action<string> Report = line => said.Add(line);

        private static void WriteTheirs(string folder, string name, byte[] data, object journal)
        {
            Call("WriteOwnedUnlessTheirs", folder, name, data, journal, Report);
        }

        private static string Hash(byte[] data)
        {
            using (SHA256 sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "");
        }

        // Every file under FOLDER but the install's manifest, with its contents' hash.
        private static Dictionary<string, string> Snapshot(string folder)
        {
            Dictionary<string, string> files = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (string path in Directory.GetFiles(folder, "*", SearchOption.AllDirectories))
            {
                string name = path.Substring(folder.Length + 1);
                if (String.Equals(name, Path.Combine(KmrpFolder.Name, "kpm.manifest"), StringComparison.OrdinalIgnoreCase))
                    continue;
                files[name] = Hash(File.ReadAllBytes(path));
            }
            return files;
        }

        private static bool Same(Dictionary<string, string> a, Dictionary<string, string> b)
        {
            return a.Count == b.Count && a.All(p => b.ContainsKey(p.Key) && b[p.Key] == p.Value);
        }

        private static string[] RowOf(List<string[]> rows, string name)
        {
            return rows.Find(r => r[0] == "file" && String.Equals(r[1], name, StringComparison.OrdinalIgnoreCase));
        }

        private static string NewGame(string root, string name)
        {
            string game = Path.Combine(root, name);
            if (Directory.Exists(game))
                Directory.Delete(game, true);
            Directory.CreateDirectory(Path.Combine(game, KmrpFolder.Name));
            File.WriteAllBytes(Path.Combine(game, "swkotor.exe"), new byte[] { 0x4D, 0x5A });
            File.WriteAllText(Path.Combine(game, KmrpFolder.Name, "player-notes.txt"), "the player's own file");
            return game;
        }

        internal static int Main(string[] args)
        {
            string root = Path.GetFullPath(args[0]);
            Directory.CreateDirectory(root);
            byte[] dll = (byte[])Call("ReadResource", "Kmrp.openal.dll");
            byte[] licence = (byte[])Call("ReadResource", "Kmrp.openal.license");
            byte[] players = Encoding.ASCII.GetBytes("MZ a player's own OpenAL Soft build");
            string dllName = KmrpFolder.OpenAl, licenceName = KmrpFolder.OpenAlLicense;

            // 1. A fresh install: both written as shipped, recorded with their hashes, and the rows
            // valid in the manifest. Removing them leaves the folder as it was.
            {
                string game = NewGame(root, "fresh");
                string exe = Path.Combine(game, "swkotor.exe");
                Dictionary<string, string> before = Snapshot(game);
                object journal = NewJournal(exe);
                WriteTheirs(game, dllName, dll, journal);
                WriteTheirs(game, licenceName, licence, journal);
                Finish(journal);
                Check(Hash(File.ReadAllBytes(Path.Combine(game, dllName))) == Hash(dll), "fresh: soft_oal.dll as shipped");
                Check(Hash(File.ReadAllBytes(Path.Combine(game, licenceName))) == Hash(licence), "fresh: the licence as shipped");
                List<string[]> read = (List<string[]>)Call("ReadRecords", exe);
                string[] row = RowOf(read, dllName);
                Check(row != null && row[2] == GoldPatch.HashFile(Path.Combine(game, dllName)), "fresh: soft_oal.dll's row in the manifest");
                Check(RowOf(read, licenceName) != null, "fresh: the licence's row in the manifest");
                // Not KOTOR Patch Manager's runtime: Restore removes them even after KPM took the
                // runtime over (records.FindAll(r => !IsRuntimeRecord(r))), in either route.
                Check(!(bool)Call("IsRuntimeRecord", (object)row) && !(bool)Call("IsRuntimeRecord", (object)RowOf(read, licenceName)),
                    "fresh: not counted as KPM's runtime");
                said.Clear();
                Call("RemoveOwned", game, read, Report);
                Check(!File.Exists(Path.Combine(game, dllName)) && !File.Exists(Path.Combine(game, licenceName)), "fresh: both removed");
                Check(Same(before, Snapshot(game)), "fresh: the folder as it was before");
            }

            // 2. The player's own soft_oal.dll is there first: kept, said, not recorded, never removed.
            {
                string game = NewGame(root, "theirs");
                string exe = Path.Combine(game, "swkotor.exe");
                File.WriteAllBytes(Path.Combine(game, dllName), players);
                object journal = NewJournal(exe);
                said.Clear();
                WriteTheirs(game, dllName, dll, journal);
                WriteTheirs(game, licenceName, licence, journal);
                Check(Hash(File.ReadAllBytes(Path.Combine(game, dllName))) == Hash(players), "theirs: kept byte for byte");
                Check(said.Exists(s => s.Contains("Kept the " + dllName)), "theirs: the install says it kept it");
                Check(RowOf(Rows(journal), dllName) == null, "theirs: no row, so no restore removes it");
                Check(File.Exists(Path.Combine(game, licenceName)), "theirs: KMRP's licence still written");
                Finish(journal);
                Call("RemoveOwned", game, Rows(journal), Report);
                Check(Hash(File.ReadAllBytes(Path.Combine(game, dllName))) == Hash(players), "theirs: still there after removal");
                Check(!File.Exists(Path.Combine(game, licenceName)), "theirs: KMRP's licence removed");
            }

            // 3. KMRP's replaced by the player after install: Restore leaves it and says so; the
            // next install takes it for theirs.
            {
                string game = NewGame(root, "replaced");
                string exe = Path.Combine(game, "swkotor.exe");
                object journal = NewJournal(exe);
                WriteTheirs(game, dllName, dll, journal);
                Finish(journal);
                File.WriteAllBytes(Path.Combine(game, dllName), players);
                said.Clear();
                Call("RemoveOwned", game, Rows(journal), Report);
                Check(File.Exists(Path.Combine(game, dllName)), "replaced: left in place");
                Check(said.Exists(s => s.Contains("Left 1 file(s) in place")), "replaced: said");
                object again = NewJournal(exe);
                WriteTheirs(game, dllName, dll, again);
                Check(Hash(File.ReadAllBytes(Path.Combine(game, dllName))) == Hash(players) && RowOf(Rows(again), dllName) == null,
                    "replaced: the next install keeps it as theirs");
            }

            // 4. Written twice by one install (its row already there): rewritten, never refused.
            {
                string game = NewGame(root, "twice");
                object journal = NewJournal(Path.Combine(game, "swkotor.exe"));
                WriteTheirs(game, dllName, dll, journal);
                bool refused = false;
                try { WriteTheirs(game, dllName, dll, journal); }
                catch (IOException) { refused = true; }
                Check(!refused, "twice: the install's own file is written over");
            }

            // 5. A failed install after these were written is undone: both gone, the manifest too.
            {
                string game = NewGame(root, "rollback");
                string exe = Path.Combine(game, "swkotor.exe");
                Dictionary<string, string> before = Snapshot(game);
                object journal = NewJournal(exe);
                WriteTheirs(game, dllName, dll, journal);
                WriteTheirs(game, licenceName, licence, journal);
                string left = (string)Call("RollBack", exe, Rows(journal), null, null);
                Check(left == null, "rollback: nothing left to do (" + left + ")");
                Check(!File.Exists(Path.Combine(game, dllName)) && !File.Exists(Path.Combine(game, licenceName)), "rollback: both removed");
                Check(!File.Exists(Path.Combine(game, KmrpFolder.Name, "kpm.manifest")), "rollback: the manifest removed");
                Check(Same(before, Snapshot(game)), "rollback: the folder as it was before");
            }

            // 6. soft_oal.dll in use (the game running) at removal: the rest still goes, the refusal
            // is said once; once it is free, a second removal finishes.
            {
                string game = NewGame(root, "in-use");
                object journal = NewJournal(Path.Combine(game, "swkotor.exe"));
                WriteTheirs(game, dllName, dll, journal);
                WriteTheirs(game, licenceName, licence, journal);
                bool blocked = false;
                using (new FileStream(Path.Combine(game, dllName), FileMode.Open, FileAccess.Read, FileShare.None))
                {
                    try { Call("RemoveOwned", game, Rows(journal), Report); }
                    catch (IOException) { blocked = true; }
                }
                Check(blocked, "in use: the removal says it could not finish");
                Check(!File.Exists(Path.Combine(game, licenceName)), "in use: the licence still removed");
                Call("RemoveOwned", game, Rows(journal), Report);
                Check(!File.Exists(Path.Combine(game, dllName)), "in use: removed once free");
            }

            Console.WriteLine(failures == 0 ? "OpenAL install: all passed" : "OpenAL install: FAILED");
            return failures == 0 ? 0 : 1;
        }
    }
}
