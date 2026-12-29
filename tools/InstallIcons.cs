using System;
using System.IO;
using System.IO.Compression;
using System.Text;

class InstallIcons {
    static readonly string[] textures = {"dsense", "xbpad"};
    static readonly int[][] slots = {
        new int[] {16,17,18,19,24,25,26,27,28,29,30,31,14,15,127},
        new int[] {20,21,22,23,1,2,3,4,5,6,7,8}
    };

    static void PatchFont(ZipArchiveEntry font, ZipArchive output) {
        using (var buffer = new MemoryStream()) {
            using (var input = font.Open()) input.CopyTo(buffer);
            var data = buffer.ToArray();
            int size = (int)Math.Round(BitConverter.ToInt32(data,65*80)*1.38);
            float center = 0;
            foreach (int k in new int[] {91,93})
                center += (BitConverter.ToSingle(data,k*80+8) - BitConverter.ToInt32(data,k*80+24)/2f)/2f;
            using (var writer = new BinaryWriter(buffer)) {
                for (int j=0; j<slots.Length; j++) {
                    for (int i=0; i<slots[j].Length; i++) {
                        buffer.Position = slots[j][i]*80;
                        float x = i%4/4f, y = (i/4)/4f;
                        writer.Write(size);
                        writer.Write((size+3)&~3);
                        writer.Write(center+size/2f);
                        writer.Write(0f);
                        writer.Write(size+1f);
                        writer.Write(size);
                        writer.Write(size);
                        writer.Write(x);
                        writer.Write(y);
                        writer.Write(x+.25f);
                        writer.Write(y+.25f);
                        writer.Write(0);
                        writer.Write(Encoding.ASCII.GetBytes(("fonts/"+textures[j]+".tga").PadRight(32,'\0')));
                    }
                }
                using (var dest = output.CreateEntry(font.FullName).Open()) buffer.WriteTo(dest);
            }
        }
    }

    static int Main() { return Generate(false); }
    internal static int Generate(bool automatic) {
        Directory.SetCurrentDirectory(AppDomain.CurrentDomain.BaseDirectory);
        string temp = Path.GetRandomFileName();
        try {
            using (var game = ZipFile.OpenRead(@"main\pak5.pk3"))
            using (var output = ZipFile.Open(temp,ZipArchiveMode.Create)) {
                foreach (string id in textures)
                    output.CreateEntryFromFile(@"PavlovIcons\"+id+".tga","fonts/"+id+".tga");
                int count = 0;
                foreach (var font in game.Entries) {
                    if (!font.FullName.StartsWith("fonts/fontImage_") || !font.FullName.EndsWith(".dat")) continue;
                    PatchFont(font,output);
                    count++;
                }
                if (count==0) throw new InvalidDataException("No fonts found in main/pak5.pk3");
            }
            foreach (string dir in new string[] {"main","uo"}) {
                if (!Directory.Exists(dir)) continue;
                File.Copy(temp,Path.Combine(dir,"zzz_DualSense.pk3"),true);
                Console.WriteLine("Installed controller icons in "+dir);
            }
            return 0;
        } catch (Exception ex) {
            Console.Error.WriteLine(ex.Message);
            return 1;
        } finally {
            if (File.Exists(temp)) File.Delete(temp);
            if (!automatic && !Console.IsInputRedirected) { Console.WriteLine("Press Enter to close."); Console.ReadLine(); }
        }
    }
}
