param([Parameter(Mandatory)][string]$Exe,[Parameter(Mandatory)][string]$Evidence)
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -ne 'true'){throw 'Hosted-only actual capture runtime verification'}
Add-Type @'
using System;using System.Runtime.InteropServices;
public static class CaptureRuntime {
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string cls,string title);
 public static IntPtr Window(string cls){return FindWindow(cls,null);}
 [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
 [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h,uint msg,IntPtr w,IntPtr l);
 [DllImport("user32.dll")] static extern void keybd_event(byte key,byte scan,uint flags,UIntPtr extra);
 public static void Shortcut(byte key){keybd_event(0x11,0,0,UIntPtr.Zero);keybd_event(0x10,0,0,UIntPtr.Zero);keybd_event(key,0,0,UIntPtr.Zero);keybd_event(key,0,2,UIntPtr.Zero);keybd_event(0x10,0,2,UIntPtr.Zero);keybd_event(0x11,0,2,UIntPtr.Zero);}
}
'@
$helper=Join-Path (Split-Path -Parent $Exe) 'TLauncherCapture.exe'
$base=Join-Path $env:RUNNER_TEMP 'tdesk-capture-runtime'
$trial=Join-Path $base 'tlauncher-native-trial-capture-runtime'
$local=Join-Path $base 'local'
New-Item -ItemType Directory -Path $trial,(Join-Path $local 'TDesk\Profile') -Force|Out-Null
[IO.File]::WriteAllText((Join-Path $trial '.tlauncher-native-trial'),"tlauncher-native isolated profile v1`n",[Text.UTF8Encoding]::new($false))
$oldTrial=$env:TLAUNCHER_NATIVE_TRIAL_DIR;$oldLocal=$env:LOCALAPPDATA;$oldDiagnostic=$env:TDESK_CAPTURE_DIAGNOSTIC
$env:TDESK_CAPTURE_DIAGNOSTIC=Join-Path $Evidence 'capture-helper-diagnostic.txt'
$hostProcess=$null;$children=[Collections.Generic.List[object]]::new();$results=[Collections.Generic.List[string]]::new()
function Wait-Selector([object]$ExpectedProcess){
 $until=[DateTime]::UtcNow.AddSeconds(25)
 do{
  $h=[CaptureRuntime]::Window('TLauncherCaptureSelection')
  if($h -ne [IntPtr]::Zero -and [CaptureRuntime]::IsWindowVisible($h)){
   [uint32]$childId=0;$null=[CaptureRuntime]::GetWindowThreadProcessId($h,[ref]$childId)
   $p=if($ExpectedProcess){$ExpectedProcess}else{Get-Process -Id $childId}
   if($ExpectedProcess -and $p.Id -ne $ExpectedProcess.Id){throw 'Unexpected selector process'}
   if($p.Id -ne $childId){throw 'Selector HWND belongs to a different process'}
   # Acquire a process handle before asking the window to exit. A Get-Process
   # wrapper discovered by HWND can otherwise lose its exit status in the race.
   $null=$p.Handle
   $children.Add($p)
   $null=[CaptureRuntime]::PostMessage($h,0x100,[IntPtr]0x1B,[IntPtr]::Zero)
   $exited=$p.WaitForExit(15000)
   if(!$exited -or $p.ExitCode -ne 0){throw "Capture selector did not gracefully cancel: exited=$exited code=$($p.ExitCode) pid=$($p.Id)"}
   return
  }
  if($ExpectedProcess -and $ExpectedProcess.HasExited){throw "Capture exited before showing its selector: $($ExpectedProcess.ExitCode)"}
  Start-Sleep -Milliseconds 100
 }while([DateTime]::UtcNow -lt $until)
 if(Test-Path $env:TDESK_CAPTURE_DIAGNOSTIC){Get-Content $env:TDESK_CAPTURE_DIAGNOSTIC|Write-Host}
 throw 'Actual capture selector did not appear'
}
try {
 foreach($isolated in @($false,$true)){
  $env:LOCALAPPDATA=$local;$env:TLAUNCHER_NATIVE_TRIAL_DIR=if($isolated){$trial}else{$null}
  foreach($mode in @('capture','record')){
   $p=Start-Process -FilePath $helper -ArgumentList "$mode 30 silent" -PassThru
   $children.Add($p);Wait-Selector $p
   $results.Add("CAPTURE_ACTUAL_SELECTOR_$($isolated.ToString().ToUpperInvariant())_${mode}=PASS")
   $results|Set-Content (Join-Path $Evidence 'capture-runtime.txt') -Encoding UTF8
  }
 }
 $env:LOCALAPPDATA=$oldLocal;$env:TLAUNCHER_NATIVE_TRIAL_DIR=$trial
 $hostProcess=Start-Process -FilePath $Exe -ArgumentList ('--trial-dir "'+$trial+'" --log') -PassThru
 $until=[DateTime]::UtcNow.AddSeconds(30)
 do{if($hostProcess.HasExited){throw 'Native host exited before capture hotkey test'};if([CaptureRuntime]::Window('TLauncher.Native.Messaggi') -ne [IntPtr]::Zero){break};Start-Sleep -Milliseconds 100}while([DateTime]::UtcNow -lt $until)
 Start-Sleep -Milliseconds 1200
 foreach($key in @([byte]83,[byte]82)){[CaptureRuntime]::Shortcut($key);Wait-Selector $null}
 $results.Add('NATIVE_REGISTERED_SCREENSHOT_AND_RECORDER_HOTKEY_DISPATCH=PASS')
 $quit=Start-Process -FilePath $Exe -ArgumentList ('--trial-dir "'+$trial+'" --quit') -PassThru
 if(!$quit.WaitForExit(10000) -or !$hostProcess.WaitForExit(20000)){throw 'Native host did not exit gracefully'}
 $results|Set-Content (Join-Path $Evidence 'capture-runtime.txt') -Encoding UTF8
}finally{
 $env:TLAUNCHER_NATIVE_TRIAL_DIR=$oldTrial;$env:LOCALAPPDATA=$oldLocal;$env:TDESK_CAPTURE_DIAGNOSTIC=$oldDiagnostic
 foreach($p in @($children.ToArray())+@($hostProcess)){if($p -and !$p.HasExited){$null=$p.CloseMainWindow();if(!$p.WaitForExit(3000)){Stop-Process -Id $p.Id -Force}}}
}
