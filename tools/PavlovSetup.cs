using System;
using System.IO;
using System.Diagnostics;
using System.Threading;

class PavlovSetup {
    static bool GamesClosed(int caller) {
        foreach (var name in new[]{"CoDSP","CoDUOSP","CoDMP","CoDUOMP"})
            foreach (var process in Process.GetProcessesByName(name))
                using(process) if (process.Id != caller) return false;
        return true;
    }

    static int Run(int caller) {
        string root = AppDomain.CurrentDomain.BaseDirectory;
        Directory.SetCurrentDirectory(root);
        if (!File.Exists("main/pak5.pk3") || !Directory.Exists("plugins"))
            throw new IOException("Extract the entire ZIP beside CoDSP.exe first.");
        if (!GamesClosed(caller)) throw new IOException("Close the other game before setup.");
        string stamp = Directory.Exists("uo") ? "plugins/Enhanced-1.2.1-uo.done" : "plugins/Enhanced-1.2.1-main.done";
        using (var log = new StreamWriter("plugins/Enhanced-setup.log",false)) {
            Console.WriteLine("Pavlov Fix Enhanced  |  First-time setup");
            Console.WriteLine("Creating local files. Please keep this window open for a few minutes.");
            Console.WriteLine("The game will continue automatically.");
            var status = Console.Out;
            log.AutoFlush = true;
            Console.SetOut(log);
            Console.SetError(log);
            try {
                if (caller != 0 && File.Exists(stamp)) return 0;
                Console.WriteLine("Preparing Pavlov Fix Enhanced 1.2.1");
                status.WriteLine("[1/3] Controller icons");
                if (InstallIcons.Generate(true)!=0) return 1;
                // Unsupported localizations can still use the remaining features.
                status.WriteLine("[2/3] Briefing captions");
                if (InstallBriefings.Generate(true)!=0)
                    Console.WriteLine("Optional briefing captions unavailable.");
                if (!GamesClosed(caller)) return 1;
                status.WriteLine("[3/3] Drawing the 4K HUD and preparing fonts...");
                if (Installer.Main(new[]{"--preview",root})!=0) return 1;
                File.WriteAllText(stamp,"Prepared on "+DateTime.UtcNow.ToString("u"));
                return 0;
            } catch(Exception ex) { log.WriteLine(ex); return 1; }
        }
    }

    static int Main(string[] args) {
        int caller=0;
        try {
            if (args.Length != 0) {
                if (args.Length!=2 || args[0]!="--startup" || !int.TryParse(args[1],out caller) || caller<=0) return 2;
                using (var p=Process.GetProcessById(caller)) {
                    string exe=p.MainModule.FileName;
                    if (!(p.ProcessName.Equals("CoDSP",StringComparison.OrdinalIgnoreCase) ||
                        p.ProcessName.Equals("CoDUOSP",StringComparison.OrdinalIgnoreCase)) ||
                        !String.Equals(Path.GetDirectoryName(exe),AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'),StringComparison.OrdinalIgnoreCase)) return 2;
                }
            }
            bool created;
            using (var guard=new Mutex(true,@"Local\PavlovEnhancedSetup",out created)) {
                if (!created) return 3;
                try { return Run(caller); } finally {guard.ReleaseMutex();}
            }
        } catch(Exception ex) {
            if (caller==0) Console.Error.WriteLine(ex.Message);
            return 1;
        }
    }
}
