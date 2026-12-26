param([Parameter(Mandatory)][string]$Exe,[Parameter(Mandatory)][string]$Evidence)
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -ne 'true'){throw 'Hosted-only companion verification'}
$profile=Join-Path $env:RUNNER_TEMP 'tlauncher-native-trial-file-manager-ci'
$folder=Join-Path $profile 'archive-fixture'
New-Item -ItemType Directory -Path $folder -Force|Out-Null
[IO.File]::WriteAllText((Join-Path $profile '.tlauncher-native-trial'),"tlauncher-native isolated profile v1`n",[Text.UTF8Encoding]::new($false))
'Archive extraction fixture'|Set-Content (Join-Path $folder 'sample.txt')
Compress-Archive -LiteralPath (Join-Path $folder 'sample.txt') -DestinationPath (Join-Path $profile 'sample.zip') -Force
$oldRenderer=$env:RUSTYFILES_RENDERER
$env:RUSTYFILES_RENDERER='cpu'
$companion=@()
try {
 $start=Start-Process -FilePath $Exe -ArgumentList ('--trial-dir "'+$profile+'" --file-manager "'+$folder+'"') -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
 if(!$start.WaitForExit(15000) -or $start.ExitCode -ne 0){throw 'TDesk on-demand file-manager dispatch failed'}
 $until=[DateTime]::UtcNow.AddSeconds(30)
 do {
  $companion=@(Get-CimInstance Win32_Process -Filter "Name='rustyfiles.exe'"|Where-Object {$_.ExecutablePath -and $_.ExecutablePath.StartsWith((Split-Path -Parent $Exe)+'\',[StringComparison]::OrdinalIgnoreCase)})
  $window=@($companion|ForEach-Object {Get-Process -Id $_.ProcessId -ErrorAction SilentlyContinue}|Where-Object {$_.MainWindowHandle -ne 0}|Select-Object -First 1)
  if($window.Count){break};Start-Sleep -Milliseconds 250
 }while([DateTime]::UtcNow -lt $until)
 if(!$window.Count){throw 'The actual portable file-manager window did not open on the hosted runner'}
 $window[0].Refresh()
 $resources=@{renderer='hosted CPU fallback';workingSetBytes=$window[0].WorkingSet64;privateBytes=$window[0].PrivateMemorySize64;physicalOwnerGpuMeasured=$false}
 $resources|ConvertTo-Json|Set-Content (Join-Path $Evidence 'file-manager-resources.json') -Encoding UTF8
 if(@($companion|Where-Object {$_.CommandLine -match '\s--(?:dock|shell|desktop-preview)(?:\s|$)'}).Count){throw 'Companion must not start a second desktop shell'}
 $prefs=Join-Path $profile 'companions\rustyfiles\settings.toml'
 if(!(Test-Path $prefs) -or (Get-Content $prefs -Raw) -notmatch 'dock_enabled\s*=\s*false'){throw 'Companion preferences are not isolated with Dock disabled'}
 if((Get-Content $prefs -Raw) -notmatch 'run_in_background\s*=\s*false'){throw 'On-demand companion must not enable resident background mode'}
 foreach($key in @('directlook_enabled','quick_search')){if((Get-Content $prefs -Raw) -notmatch ($key+'\s*=\s*false')){throw "Unrequested background utility is enabled: $key"}}
 if(@($companion|Where-Object {$_.CommandLine -match '--directlook|--quick-search'}).Count){throw 'Unrequested preview/search companion process was started'}
 if(!$window[0].CloseMainWindow()){throw 'Companion graceful close request failed'}
 if(!$window[0].WaitForExit(15000)){throw 'Companion remains resident after closing its last window'}
 @('RUSTYFILES_ACTUAL_PORTABLE_WINDOW=PASS','RUSTYFILES_ISOLATED_PREFERENCES=PASS','RUSTYFILES_NO_SECOND_DESKTOP_SHELL=PASS','RUSTYFILES_GRACEFUL_CLOSE_NO_RESIDENT_WINDOW_PROCESS=PASS','ARCHIVE_EXTRACTION_VISUAL_OWNER_UAT=PENDING')|Set-Content (Join-Path $Evidence 'file-manager-runtime.txt') -Encoding UTF8
}finally {
 $env:RUSTYFILES_RENDERER=$oldRenderer
 foreach($process in $companion){$p=Get-Process -Id $process.ProcessId -ErrorAction SilentlyContinue;if($p){$null=$p.CloseMainWindow();if(!$p.WaitForExit(3000)){Stop-Process -Id $p.Id -Force}}}
}
