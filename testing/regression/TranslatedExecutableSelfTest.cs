// The installer's handling of a translation (issue 129), through its own code: the two
// translations' executables, the European build 514081, known by hash, with and without the 4 GB
// flag, as supported executables of their own (GameExecutable.European and .Russian, InstallCore.cs)
// that the original executable's files never pass for; what the installer's second step calls them;
// and the warning for a dialogf.tlk that does not belong with dialog.tlk (KpmEditionOperations
// .TalkTableMismatch). Test-TranslatedExecutable.py compiles this with the installer's sources and
// runs it in a throwaway folder; no game, no game file, none of the player's settings.
using System;
using System.IO;
using System.Text;

namespace Kmrp
{
    internal static class TranslatedExecutableSelfTest
    {
        private static int failures;

        private static void Check(bool ok, string what)
        {
            Console.WriteLine((ok ? "ok   " : "FAIL ") + what);
            if (!ok)
                failures++;
        }

        private static void WriteTalkTable(string path, uint language, uint count)
        {
            byte[] header = new byte[20];
            Encoding.ASCII.GetBytes("TLK V3.0").CopyTo(header, 0);
            BitConverter.GetBytes(language).CopyTo(header, 8);
            BitConverter.GetBytes(count).CopyTo(header, 12);
            BitConverter.GetBytes(20u + count * 40u).CopyTo(header, 16);
            File.WriteAllBytes(path, header);
        }

        private static string Pair(string root, string name, uint maleLanguage, uint maleCount,
                                   string femaleName, uint femaleLanguage, uint femaleCount)
        {
            string folder = Path.Combine(root, name);
            Directory.CreateDirectory(folder);
            WriteTalkTable(Path.Combine(folder, "dialog.tlk"), maleLanguage, maleCount);
            if (femaleName != null)
                WriteTalkTable(Path.Combine(folder, femaleName), femaleLanguage, femaleCount);
            return KpmEditionOperations.TalkTableMismatch(folder);
        }

        private static int Main(string[] args)
        {
            string root = args[0];
            Directory.CreateDirectory(root);

            // Identities: the four hashes are build 514081's, each file its own; the original
            // executable's five are not.
            Check(GameExecutable.ForHash(GameExecutable.European.Hash) == GameExecutable.European,
                  "the European 514081 executable (Polish translation, KGMP) is recognised");
            Check(GameExecutable.ForHash(GameExecutable.European.LargeAddressAwareHash) == GameExecutable.European,
                  "the European executable with the 4 GB flag is too");
            Check(GameExecutable.ForHash(GameExecutable.Russian.Hash) == GameExecutable.Russian,
                  "Allard's executable is the Russian translation's");
            Check(GameExecutable.ForHash(GameExecutable.Russian.LargeAddressAwareHash) == GameExecutable.Russian,
                  "Allard's executable with the 4 GB flag is too");
            Check(GameExecutable.European.Is514081 && GameExecutable.Russian.Is514081, "both are build 514081");
            Check(GameExecutable.European.Hash != GameExecutable.Russian.Hash &&
                  GameExecutable.European.LargeAddressAwareHash != GameExecutable.Russian.LargeAddressAwareHash,
                  "the two files are told apart");
            foreach (string original in new[] { GoldPatch.SourceHash, PeCompatibility.LargeAddressAwareSourceHash,
                                                GameExecutable.Gog.Hash, GameExecutable.Gog.LargeAddressAwareHash, GoldPatch.SteamHash })
            {
                GameExecutable exe = GameExecutable.ForHash(original);
                Check(exe != null && !exe.Is514081, original.Substring(0, 8) + " is the original executable's, not 514081's");
            }
            Check(GameExecutable.European.Length == GoldPatch.SourceLength && GameExecutable.Russian.Length == GoldPatch.SourceLength,
                  "both are the length of the CD and GOG files, which Identify reads");
            Check(GameExecutable.Identify(Path.Combine(root, "missing.exe")) == null, "a missing file is none");

            // What the installer's second step calls them.
            Check(GameExecutable.European.VersionName.Contains("KGMP") && GameExecutable.European.VersionName.Contains("Polish"),
                  "the European executable is named by the translation and the mod pack that install it");
            Check(GameExecutable.Russian.VersionName.Contains("Allard") && GameExecutable.Russian.VersionName.Contains("Russian"),
                  "Allard's executable is named as the Russian translation's");
            Check(GameExecutable.Gog.VersionName == "GOG version" && GameExecutable.Editable.VersionName == "editable 1.03 swkotor.exe",
                  "the original executable's names are as they were");

            // The talk tables.
            Check(Pair(root, "english", 0, 49265, null, 0, 0) == null, "no dialogf.tlk: nothing to say");
            Check(Pair(root, "polish", 5, 49265, "dialogF.TLK", 5, 49265) == null, "the Polish pair, any letter case: fine");
            Check(Pair(root, "russian-mods", 0, 50100, "dialogf.tlk", 0, 50039) == null,
                  "dialog.tlk with lines a mod added: fine");
            Check(Pair(root, "polish-verified", 0, 49265, "dialogF.TLK", 5, 49265) != null,
                  "the Polish dialogF beside the English dialog.tlk: warned");
            Check(Pair(root, "russian-verified", 0, 49265, "dialogf.tlk", 0, 50039) != null,
                  "Allard's dialogF beside the English dialog.tlk: warned");
            string broken = Path.Combine(root, "broken");
            Directory.CreateDirectory(broken);
            File.WriteAllText(Path.Combine(broken, "dialog.tlk"), "not a talk table");
            WriteTalkTable(Path.Combine(broken, "dialogf.tlk"), 5, 10);
            Check(KpmEditionOperations.TalkTableMismatch(broken) == null, "an unreadable dialog.tlk: nothing to say");

            Console.WriteLine(failures == 0 ? "PASS translated executables and talk tables" : failures + " failed");
            return failures == 0 ? 0 : 1;
        }
    }
}
