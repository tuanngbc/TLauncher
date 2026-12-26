param([Parameter(Mandatory)][string]$Exe,[Parameter(Mandatory)][string]$Evidence)
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -ne 'true'){throw 'Hosted disposable shell-association fixture only'}
Add-Type @'
using System;using System.Text;using System.Threading;using System.Runtime.InteropServices;
public static class FolderShellRuntime {
 delegate void EventProc(IntPtr hook,uint ev,IntPtr hwnd,int obj,int child,uint thread,uint time);
 [DllImport("user32.dll")] static extern IntPtr SetWinEventHook(uint min,uint max,IntPtr mod,EventProc callback,uint pid,uint tid,uint flags);
 [DllImport("user32.dll")] static extern bool UnhookWinEvent(IntPtr h);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h,StringBuilder text,int length);
 [StructLayout(LayoutKind.Sequential)] struct Point {public int x,y;}
 [StructLayout(LayoutKind.Sequential)] struct Msg {public IntPtr hwnd;public uint message;public UIntPtr wParam;public IntPtr lParam;public uint time;public Point pt;public uint extra;}
 [DllImport("user32.dll")] static extern int GetMessage(out Msg m,IntPtr h,uint min,uint max);
 [DllImport("user32.dll")] static extern bool PeekMessage(out Msg m,IntPtr h,uint min,uint max,uint flags);
 [DllImport("user32.dll")] static extern bool PostThreadMessage(uint thread,uint msg,UIntPtr w,IntPtr l);
 [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
 [DllImport("shell32.dll",CharSet=CharSet.Unicode)] static extern IntPtr ShellExecute(IntPtr owner,string verb,string file,string args,string dir,int show);
 static Thread worker;static uint tid;static EventProc callback;static ManualResetEvent ready=new ManualResetEvent(false);static IntPtr hook;static int explorerShows;
 public static void Start(){worker=new Thread(()=>{tid=GetCurrentThreadId();Msg m;PeekMessage(out m,IntPtr.Zero,0,0,0);callback=(h,e,w,o,c,t,ms)=>{if(o!=0||w==IntPtr.Zero)return;var cls=new StringBuilder(128);GetClassName(w,cls,128);if(cls.ToString()=="CabinetWClass"||cls.ToString()=="ExploreWClass")Interlocked.Increment(ref explorerShows);};hook=SetWinEventHook(0x8002,0x8002,IntPtr.Zero,callback,0,0,0);ready.Set();while(GetMessage(out m,IntPtr.Zero,0,0)>0){}if(hook!=IntPtr.Zero)UnhookWinEvent(hook);});worker.IsBackground=true;worker.Start();if(!ready.WaitOne(5000)||hook==IntPtr.Zero)throw new Exception("Explorer visibility observer unavailable");}
 public static long Open(string path){return ShellExecute(IntPtr.Zero,null,path,null,null,1).ToInt64();}
 public static int Stop(){PostThreadMessage(tid,0x12,UIntPtr.Zero,IntPtr.Zero);if(!worker.Join(5000))throw new Exception("Observer did not stop");return explorerShows;}
}
'@
$profile=Join-Path $env:RUNNER_TEMP 'tlauncher-native-trial-file-manager-ci'
$folder=Join-Path $profile 'archive-fixture'
$command='"'+$Exe+'" --trial-dir "'+$profile+'" --file-manager "%1"'
$writes=@(
 @('Directory\shell','','TDesk.FileManager'),@('Folder\shell','','TDesk.FileManager'),
 @('Directory\shell\TDesk.FileManager\command','',$command),@('Folder\shell\TDesk.FileManager\command','',$command),
 @('Directory\shell\open\command','',$command),@('Directory\shell\open\command','DelegateExecute',''),
 @('Folder\shell\open\command','',$command),@('Folder\shell\open\command','DelegateExecute','')
)
$saved=[Collections.Generic.List[object]]::new();$process=$null;$observing=$false;$oldRenderer=$env:RUSTYFILES_RENDERER
try{
 foreach($row in $writes){
  $path='Software\Classes\'+$row[0];$key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($path)
  try{$present=$key.GetValueNames() -contains $row[1];$saved.Add(@{path=$path;name=$row[1];present=$present;value=$key.GetValue($row[1],$null,[Microsoft.Win32.RegistryValueOptions]::DoNotExpandEnvironmentNames);kind=$(if($present){$key.GetValueKind($row[1])}else{[Microsoft.Win32.RegistryValueKind]::String})});$key.SetValue($row[1],$row[2],[Microsoft.Win32.RegistryValueKind]::String)}finally{$key.Dispose()}
 }
 $env:RUSTYFILES_RENDERER='cpu'
 [FolderShellRuntime]::Start();$observing=$true
 if([FolderShellRuntime]::Open($folder) -le 32){throw 'Folder default shell dispatch failed'}
 $until=[DateTime]::UtcNow.AddSeconds(30)
 do{$process=@(Get-Process rustyfiles -ErrorAction SilentlyContinue|Where-Object {$_.MainWindowHandle -ne 0}|Select-Object -First 1);if($process.Count){break};Start-Sleep -Milliseconds 100}while([DateTime]::UtcNow -lt $until)
 if(!$process.Count){throw 'Default folder shell verb did not open the companion'}
 Start-Sleep -Milliseconds 1200
 $shows=[FolderShellRuntime]::Stop();$observing=$false
 "New Explorer window-show events: $shows"|Set-Content (Join-Path $Evidence 'file-manager-shell-diagnostic.txt')
 if($shows -ne 0){throw 'Explorer was shown before the direct file-manager shell dispatch'}
 $null=$process[0].CloseMainWindow();if(!$process[0].WaitForExit(15000)){throw 'Shell-launched file manager remained resident'}
 'ACTUAL_FOLDER_DEFAULT_SHELL_OPEN_WITHOUT_EXPLORER_WINDOW_SHOW=PASS'|Set-Content (Join-Path $Evidence 'file-manager-shell-runtime.txt')
}finally{
 if($observing){$null=[FolderShellRuntime]::Stop()}
 foreach($row in $saved){$key=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($row.path);try{if($row.present){$key.SetValue($row.name,$row.value,$row.kind)}else{$key.DeleteValue($row.name,$false)}}finally{$key.Dispose()}}
 $env:RUSTYFILES_RENDERER=$oldRenderer
 foreach($p in @($process)){if($p -and !$p.HasExited){$null=$p.CloseMainWindow();if(!$p.WaitForExit(3000)){Stop-Process -Id $p.Id -Force}}}
}
