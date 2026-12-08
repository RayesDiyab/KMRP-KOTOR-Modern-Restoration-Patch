// The installers' recognition of the Microsoft Store (Xbox) edition of KOTOR (StoreEdition,
// InstallCore.cs), through their own code: the edition is told by its package description in the
// folder chosen, a folder above it or its Content folder; another Store game's description, an
// oversized file and an empty folder are not it; and the command line refuses it with exit 3
// rather than "swkotor.exe was not found". Test-StoreEdition.py compiles this with the
// installer's sources and runs it in a throwaway folder: the descriptions are written here, in
// the shape of the real one, and no game file is read.
using System;
using System.IO;
using System.Text;

namespace Kmrp
{
    internal static class StoreEditionSelfTest
    {
        private static int failures;

        private static void Check(bool ok, string what)
        {
            Console.WriteLine((ok ? "ok   " : "FAIL ") + what);
            if (!ok)
                failures++;
        }

        private static string Description(string name, string titleId, string storeId)
        {
            return "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n" +
                "<Game configVersion=\"1\">\r\n" +
                "  <Identity Name=\"" + name + "\"\r\n" +
                "            Publisher=\"CN=Test\" Version=\"1.0.0.0\" />\r\n" +
                "  <TitleId>" + titleId + "</TitleId>\r\n" +
                "  <StoreId>" + storeId + "</StoreId>\r\n" +
                "</Game>\r\n";
        }

        /// <summary>A Store install: top\Content with the given description file, and the
        /// folders the real one has.</summary>
        private static string Install(string root, string name, string file, string text)
        {
            string top = Path.Combine(root, name);
            string content = Path.Combine(top, "Content");
            Directory.CreateDirectory(Path.Combine(content, "Game"));
            Directory.CreateDirectory(Path.Combine(content, "EmuMenu"));
            File.WriteAllText(Path.Combine(content, file), text);
            File.WriteAllBytes(Path.Combine(content, "Emu.exe"), new byte[] { 0x4D, 0x5A });
            return top;
        }

        private static bool Same(string a, string b)
        {
            return a != null && b != null &&
                String.Equals(Path.GetFullPath(a).TrimEnd('\\'), Path.GetFullPath(b).TrimEnd('\\'),
                    StringComparison.OrdinalIgnoreCase);
        }

        private static int Main(string[] args)
        {
            string root = Path.GetFullPath(args[0]);
            Directory.CreateDirectory(root);

            string kotor = Install(root, "STAR WARS- - Knights of the Old Republic", "MicrosoftGame.config",
                Description(StoreEdition.PackageName, StoreEdition.TitleId, StoreEdition.StoreId));
            string content = Path.Combine(kotor, "Content");

            Check(Same(StoreEdition.Recognize(kotor), content), "the install folder is the Store edition");
            Check(Same(StoreEdition.Recognize(Path.Combine(kotor, "swkotor.exe")), content),
                  "so is swkotor.exe in it, a file that is not there (what step 1 makes of a folder)");
            Check(Same(StoreEdition.Recognize(content), content), "its Content folder");
            Check(Same(StoreEdition.Recognize(Path.Combine(content, "Emu.exe")), content), "a file in Content");
            Check(Same(StoreEdition.Recognize(Path.Combine(content, "Game", "Data", "x.bin")), content),
                  "a path deeper in Content");

            // Each of the three marks on its own, and the other description file.
            string titleOnly = Install(root, "title only", "MicrosoftGame.config",
                Description("Some.OtherName", " " + StoreEdition.TitleId.ToLowerInvariant() + " ", "XXXXXXXXXXXX"));
            Check(StoreEdition.Recognize(titleOnly) != null, "the Title ID alone, in lower case with spaces");
            string storeOnly = Install(root, "store only", "MicrosoftGame.config",
                Description("Some.OtherName", "00000000", StoreEdition.StoreId));
            Check(StoreEdition.Recognize(storeOnly) != null, "the Store ID alone");
            string manifest = Install(root, "manifest", "appxmanifest.xml",
                "<Package><Identity Name=\"" + StoreEdition.PackageName + "\" /></Package>");
            Check(StoreEdition.Recognize(manifest) != null, "appxmanifest.xml with the package name");

            // Not it.
            string other = Install(root, "another game", "MicrosoftGame.config",
                Description("Xbox360BackwardCompatibil.PrimaryAnotherGame0000", "4D5307E6", "9NBLGGH10000"));
            Check(StoreEdition.Recognize(other) == null, "another Store game is not KOTOR");
            string large = Install(root, "oversized", "MicrosoftGame.config",
                Description(StoreEdition.PackageName, StoreEdition.TitleId, StoreEdition.StoreId) +
                new string(' ', 300 * 1024));
            Check(StoreEdition.Recognize(large) == null, "a description far larger than one is not read");
            string pc = Path.Combine(root, "pc game");
            Directory.CreateDirectory(pc);
            Check(StoreEdition.Recognize(pc) == null, "a folder with no description is not it");
            Check(StoreEdition.Recognize(Path.Combine(pc, "swkotor.exe")) == null, "nor swkotor.exe in it");
            Check(StoreEdition.Recognize(null) == null && StoreEdition.Recognize("  ") == null, "nor no path");
            Check(StoreEdition.Recognize(Path.Combine(root, "not there", "swkotor.exe")) == null,
                  "nor a folder that does not exist");

            // The command line: exit 3 with the reason, where a folder with no swkotor.exe is 5.
            int storeDir = CommandLine.Execute(new[] { "detect", "--game-dir", kotor, "--quiet" });
            Check(storeDir == CommandLine.ExitCode.UnsupportedExecutable, "detect --game-dir on it exits 3, got " + storeDir);
            int storeExe = CommandLine.Execute(new[] { "detect", "--exe", Path.Combine(content, "Emu.exe"), "--quiet" });
            Check(storeExe == CommandLine.ExitCode.UnsupportedExecutable, "detect --exe on its Emu.exe exits 3, got " + storeExe);
            int missing = CommandLine.Execute(new[] { "detect", "--game-dir", pc, "--quiet" });
            Check(missing == CommandLine.ExitCode.MissingPrerequisite, "a folder with no swkotor.exe still exits 5, got " + missing);

            Console.WriteLine(failures == 0 ? "All Store edition checks passed." : failures + " check(s) failed.");
            return failures == 0 ? 0 : 1;
        }
    }
}
