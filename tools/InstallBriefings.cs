using System;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Security.Cryptography;

class InstallBriefings {
    const string Csv = "soundaliases/iw_voiceovers.csv";
    const string Map = "maps/ru_stalingrad.gsc";
    const string Voice = "sound/voiceovers/ru/stalingrad/stalingrad_briefing.wav";
    const string Output = "main/zzz_PavlovBriefings.pk3";
    static readonly Encoding Bytes = Encoding.GetEncoding(28591);
    static readonly Dictionary<string,string> Groups = new Dictionary<string,string> {
        {"us_introbrief_foley","US_INTROBRIEF"}, {"us_midbrief_foley","US_MIDBRIEF"},
        {"uk_brief_price","UKAIRBORNE_BRIEF"}, {"uk_brief_waters","UKSAS_BRIEF"},
        {"allied_brief_narrator","ALLIEDBRIEF"}
    };

    static bool Matches(byte[] data,string expected) {
        if (data == null) return false;
        using (var sha=SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","").ToLowerInvariant()==expected;
    }

    // Read only the required entries. Never redistribute game data.
    static Dictionary<string,byte[]> ReadGame() {
        var result=new Dictionary<string,byte[]>();
        var paths=Directory.GetFiles("main","*.pk3");
        Array.Sort(paths,StringComparer.OrdinalIgnoreCase);
        var locales=new HashSet<string>();
        foreach (var path in paths) {
            var name=Path.GetFileName(path).ToLowerInvariant();
            if (!Regex.IsMatch(name,@"^(localized_\w+_)?pak[0-9a-z]+\.pk3$")) continue;
            using (var archive=ZipFile.OpenRead(path)) {
                foreach (var entry in archive.Entries) {
                    var key=entry.FullName.ToLowerInvariant();
                    if (Regex.IsMatch(key,@"^localizedstrings/[^/]+/subtitle\.str$")) {
                        locales.Add(key);
                        key="strings";
                    }
                    if (key!=Csv && key!=Map && key!=Voice && key!="strings") continue;
                    if (entry.Length>16000000) throw new InvalidDataException("Unexpected file size in "+name);
                    using (var input=entry.Open())
                    using (var buffer=new MemoryStream()) {
                        input.CopyTo(buffer);
                        result[key]=buffer.ToArray();
                    }
                }
            }
        }
        if (locales.Count!=1 || !result.ContainsKey(Csv))
            throw new InvalidDataException("Expected one game localization and the original voice aliases. No changes made.");
        return result;
    }

    static void AddNarration(Dictionary<string,byte[]> files,byte[] wav,byte[] map,List<string> lines,string[] row) {
        // Silence boundaries in the verified mono 22050 Hz PCM recording.
        int[] cuts={0,195142,495022,926100,1305436};
        string script=Bytes.GetString(map).Replace("self playsound(\"stalingrad_briefing\", \"sounddone\");","self thread pavlov_narration();");
        script+="\r\npavlov_narration()\r\n{\r\n\tself endon(\"briefingskip\");\r\n\tself endon(\"briefingend\");\r\n";
        for (int i=1;i<=4;i++) {
            int length=(cuts[i]-cuts[i-1])*2;
            byte[] part=new byte[44+length];
            Buffer.BlockCopy(wav,0,part,0,44);
            Buffer.BlockCopy(wav,44+2*cuts[i-1],part,44,length);
            BitConverter.GetBytes(length+36).CopyTo(part,4);
            BitConverter.GetBytes(length).CopyTo(part,40);
            row[0]="pavlov_ru_brief_"+i;
            row[2]="voiceovers/ru/stalingrad/pavlov_"+i+".wav";
            row[15]="SUBTITLE_RUSSIA_BRIEF_"+i;
            lines.Add(String.Join(",",row));
            files.Add("sound/"+row[2],part);
            script+="\tself playsound(\""+row[0]+"\", \"pavlov_done\");\r\n\tself waittill(\"pavlov_done\");\r\n";
        }
        files.Add(Map,Bytes.GetBytes(script+"}\r\n"));
    }

    // Write stored ZIP entries so the game can seek in streamed audio.
    static void Save(string path,Dictionary<string,byte[]> files) {
        using (var w=new BinaryWriter(new FileStream(path,FileMode.CreateNew))) {
            var offsets=new Dictionary<string,int>();
            var checksums=new Dictionary<string,uint>();
            int central=0;
            for (int pass=0;pass<2;pass++) {
                if (pass==1) central=(int)w.BaseStream.Position;
                foreach (var item in files) {
                    var name=Encoding.ASCII.GetBytes(item.Key);
                    var data=item.Value;
                    if (pass==0) {
                        offsets[item.Key]=(int)w.BaseStream.Position;
                        uint crc=0xffffffff;
                        foreach (byte value in data) {
                            crc^=value;
                            for (int b=0;b<8;b++) crc=(crc>>1)^((crc&1)!=0?0xedb88320u:0u);
                        }
                        checksums[item.Key]=~crc;
                        w.Write(0x04034b50);
                    } else { w.Write(0x02014b50); w.Write((short)20); }
                    w.Write((short)20); w.Write(0); w.Write(0x58210000);
                    w.Write(checksums[item.Key]); w.Write(data.Length); w.Write(data.Length);
                    w.Write((short)name.Length); w.Write((short)0);
                    if (pass==1) { w.Write(0); w.Write((short)0); w.Write(0); w.Write(offsets[item.Key]); }
                    w.Write(name);
                    if (pass==0) w.Write(data);
                }
            }
            int size=(int)w.BaseStream.Position-central;
            w.Write(0x06054b50); w.Write(0); w.Write((short)files.Count); w.Write((short)files.Count);
            w.Write(size); w.Write(central); w.Write((short)0);
        }
    }

    static int Main() { return Generate(false); }
    internal static int Generate(bool automatic) {
        Directory.SetCurrentDirectory(AppDomain.CurrentDomain.BaseDirectory);
        string temp=Path.Combine("main",Guid.NewGuid().ToString()+".tmp");
        try {
            var game=ReadGame();
            var refs=new HashSet<string>();
            foreach (Match m in Regex.Matches(Bytes.GetString(game["strings"]),@"REFERENCE\s+(\w+)")) refs.Add(m.Groups[1].Value);
            byte[] wav,map;
            game.TryGetValue(Voice,out wav);
            game.TryGetValue(Map,out map);
            bool timed=Matches(wav,"c69d5f7fc92d45285ba876c68c43143439190ab0b63890b9af5fc1d99c46b743")
                && Matches(map,"5c88da75290a5c92386d7b8fd4aa6eba57b8284545dee561d911260140427368");
            for (int i=1;i<=4;i++) timed &= refs.Contains("RUSSIA_BRIEF_"+i);
            var files=new Dictionary<string,byte[]>();
            var lines=new List<string>();
            int count=0;
            foreach (string line in Regex.Split(Bytes.GetString(game[Csv]),"\r?\n")) {
                var row=line.Split(',');
                lines.Add(line);
                if (row.Length!=15 && (row.Length!=16 || row[15]!="")) continue;
                Array.Resize(ref row,16);
                if (row[0]=="stalingrad_briefing" && timed) {
                    AddNarration(files,wav,map,lines,row);
                    count+=4;
                    continue;
                }
                foreach (var group in Groups) {
                    if (!row[0].StartsWith(group.Key,StringComparison.Ordinal)) continue;
                    var key=group.Value+"_"+row[0].Substring(group.Key.Length);
                    if (!refs.Contains(key)) continue;
                    row[15]="SUBTITLE_"+key;
                    lines[lines.Count-1]=String.Join(",",row);
                    count++;
                    break;
                }
            }
            if (count==0) throw new InvalidDataException("No matching subtitle entries. No changes made.");
            files.Add(Csv,Bytes.GetBytes(String.Join("\r\n",lines.ToArray())));
            Save(temp,files);
            if (File.Exists(Output)) File.Replace(temp,Output,null);
            else File.Move(temp,Output);
            Console.WriteLine("Installed {0} subtitle links. Enable subtitles in Call of Duty.",count);
            if (!files.ContainsKey(Map)) Console.WriteLine("Stalingrad left unchanged. Recording, script or subtitles differ.");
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
