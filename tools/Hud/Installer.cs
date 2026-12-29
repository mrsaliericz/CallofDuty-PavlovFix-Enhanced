using System;
using System.IO;
using System.Diagnostics;
class Installer {
 public static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
 static void CheckClosed(){
 foreach(var name in new[]{"CoDSP","CoDUOSP","CoDMP","CoDUOMP"})
 if(Process.GetProcessesByName(name).Length>0)throw new IOException("Close Call of Duty before installing.");
 }
 internal static int Main(string[] args){
 string temp=Path.Combine(Path.GetTempPath(),"PavlovHUD-"+Guid.NewGuid());
 try{
 bool test=args.Length==2 && args[0]=="--preview";
 if(test)RootOverride=Path.GetFullPath(args[1]);
 if(!File.Exists(Path.Combine(Source,"main/pak5.pk3")))throw new IOException("Run InstallHUD.exe from the Call of Duty folder.");
 if(!test)CheckClosed();
 Directory.CreateDirectory(temp);Directory.SetCurrentDirectory(temp);
 Console.WriteLine("Building 4K HUD from your game files. Please wait a few minutes.");
 Compass.Generate();Meters.Generate();Details.Generate();
 if(!test)CheckClosed();
 foreach(string dir in new[]{"main","uo"}){
 if(!Directory.Exists(dir))continue;
 Directory.CreateDirectory(Path.Combine(Root,dir));
 foreach(string file in Directory.GetFiles(dir,"*.pk3")){
 string dst=Path.Combine(Root,file);
 if(File.Exists(dst+".off"))dst+=".off";
 File.Copy(file,dst,true);
 }}
 Console.WriteLine("Installed. Use Graphics > 4K HUD and restart the game.");
 return 0;
 }catch(Exception e){Console.Error.WriteLine(e.Message);if(!Console.IsInputRedirected && args.Length==0)Console.ReadLine();return 1;}
 finally{Directory.SetCurrentDirectory(Root);if(Directory.Exists(temp))Directory.Delete(temp,true);}
 }
 static string RootOverride;
 public static string Source{get{return RootOverride??Root;}}
}
