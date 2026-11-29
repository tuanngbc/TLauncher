# Explicit, offline first-install migration. Never alter the source profiles.
[CmdletBinding()]
param(
    [string]$LegacyProfile=(Join-Path $env:USERPROFILE '.deskland-rs'),
    [string]$AcceptedTestProfile,
    [switch]$Rollback
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'legacy-uat-library.ps1') -LibraryOnly
. (Join-Path $PSScriptRoot 'native-profile-library.ps1')
$base=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'TDesk'
$destination=Join-Path $base 'Profile'
$key='HKCU:\Software\TDesk\Profile'
$journal=Join-Path $base 'migration-v1.json'
$stage=Join-Path $base 'migration-v1-staged-profile'
$pending=Join-Path $base 'migration-v1.pending'
$gate=[Threading.Mutex]::new($false,'Local\TDesk.Production.Migration')
$held=$false
function Assert-Vacant {
    if(@(Get-SessionProcesses).Count){throw 'Exit the running shell normally before migration.'}
    foreach($name in 'TuanpcDesk_Singleton','Local\TLauncher.Native.Istanza'){
        try{$mutex=[Threading.Mutex]::OpenExisting($name)}
        catch [Threading.WaitHandleCannotBeOpenedException]{continue}
        $mutex.Dispose()
        throw 'Wait for shell and Guardian cleanup before migration.'
    }
}
function Undo-Import {
    if(!(Test-Path -LiteralPath $journal)){return}
    Assert-NoReparse $journal
    $record=Get-Content -LiteralPath $journal -Raw|ConvertFrom-Json
    if($record.schema -ne 1 -or $record.destination -ine $destination){throw 'Invalid migration record.'}
    Assert-NoReparse $destination
    Assert-NoReparse $stage
    # Preserve migrated data for rollback and diagnosis; never silently delete it.
    if(Test-Path -LiteralPath $destination){
        $backup=Join-Path $base ('rollback-profile-'+[Guid]::NewGuid().ToString('N'))
        Move-Item -LiteralPath $destination -Destination $backup
    }
    if(Test-Path -LiteralPath $key){
        $backupKey='HKCU:\Software\TDesk\Rollback-'+[Guid]::NewGuid().ToString('N')
        Copy-Item -LiteralPath $key -Destination $backupKey -Recurse
        Remove-Item -LiteralPath $key -Recurse
    }
    if(Test-Path -LiteralPath $stage){
        Move-Item -LiteralPath $stage -Destination (Join-Path $base ('rollback-stage-'+[Guid]::NewGuid().ToString('N')))
    }
    if(Test-Path -LiteralPath $pending){Assert-NoReparse $pending;Remove-Item -LiteralPath $pending}
    Remove-Item -LiteralPath $journal
}
try{
    try{$held=$gate.WaitOne(0)}catch [Threading.AbandonedMutexException]{$held=$true}
    if(!$held){throw 'Another migration is active.'}
    Assert-Vacant
    Assert-NoReparse $base
    New-Item -Path $base -ItemType Directory -Force|Out-Null
    if($Rollback){Undo-Import;return}
    if(Test-Path -LiteralPath $journal){
        $record=Get-Content -LiteralPath $journal -Raw|ConvertFrom-Json
        if($record.state -eq 'committed' -and (Test-Path -LiteralPath $destination)){if(Test-Path -LiteralPath $pending){Assert-NoReparse $pending;Remove-Item -LiteralPath $pending};return}
        Undo-Import
    }
    if((Test-Path -LiteralPath $destination) -or (Test-Path -LiteralPath $key) -or (Test-Path -LiteralPath $stage)){
        throw 'Existing TDesk data is present. Migration will not overwrite it.'
    }
    $rows=[Collections.Generic.List[object]]::new()
    function Add-Setting([string]$Name,[int]$Value){
        $rows.Add([pscustomobject]@{key='Impostazioni';name=$Name;kind='DWord';value=$Value})
    }
    Assert-NoReparse $LegacyProfile
    $legacy=Join-Path $LegacyProfile 'settings.json'
    if(Test-Path -LiteralPath $legacy){
        Assert-NoReparse $legacy
        $cfg=Get-Content -LiteralPath $legacy -Raw|ConvertFrom-Json
        if($cfg.PSObject.Properties['dock']){
            $dock=$cfg.dock
            if($dock.PSObject.Properties['appearance']){$dock=$dock.appearance}
            foreach($pair in @(@('iconSize','DockIcone',32,64),@('spacing','DockDistanza',2,24))){
                if($dock.PSObject.Properties[$pair[0]]){
                    Add-Setting $pair[1] ([Math]::Max($pair[2],[Math]::Min($pair[3],[int]$dock.($pair[0]))))
                }
            }
            if($dock.PSObject.Properties['position']){
                $positions=@{bottom=0;top=1;left=2;right=3}
                if($positions.ContainsKey([string]$dock.position)){Add-Setting 'DockLato' $positions[[string]$dock.position]}
            }
            if($dock.PSObject.Properties['autoHide']){Add-Setting 'DockVisibility' ([int][bool]$dock.autoHide)}
            if($dock.PSObject.Properties['transparency']){Add-Setting 'DockOpacita' ([Math]::Max(20,100-[int]$dock.transparency))}
        }
    }
    $record=[ordered]@{schema=1;state='pending';destination=$destination}
    [IO.File]::WriteAllText($journal,($record|ConvertTo-Json),[Text.UTF8Encoding]::new($false))
    try{
        [IO.File]::WriteAllText($pending,'pending')
        New-Item -Path $stage -ItemType Directory|Out-Null
        if($AcceptedTestProfile){
            $AcceptedTestProfile=[IO.Path]::GetFullPath($AcceptedTestProfile)
            Assert-NoReparse $AcceptedTestProfile
            Assert-NativeProfileData $AcceptedTestProfile
            # Accepted native values take precedence when the same legacy setting exists.
            foreach($entry in @(Get-NativeRegistrySnapshot $AcceptedTestProfile)){
                if($entry.key -match '^(?:Runtime|Recovery|Guardian|Capture|Banner)(?:\\|$)' -or (!$entry.key -and $entry.name -in @('StatoBarra','SnapDaRimettere','CursoriAttivi','Appbar'))){continue}
                if($entry.kind -in @('String','ExpandString')){$entry.value=([string]$entry.value).Replace($AcceptedTestProfile,$destination)}
                if($entry.kind -eq 'MultiString'){$entry.value=[string[]]@($entry.value|ForEach-Object {$_.Replace($AcceptedTestProfile,$destination)})}
                $rows.Add($entry)
            }
            foreach($file in @(Get-NativePersistentFiles $AcceptedTestProfile)){
                $relative=$file.FullName.Substring($AcceptedTestProfile.TrimEnd('\').Length+1)
                if($relative -notmatch '^(?:wallpaper-v1\.ini(?:\.bak)?$|DockPins\\|assets\\|Cursori\\)'){continue}
                $target=Join-Path $stage $relative
                New-Item -Path (Split-Path -Parent $target) -ItemType Directory -Force|Out-Null
                [IO.File]::Copy($file.FullName,$target,$false)
            }
        }
        foreach($entry in $rows){
            if($entry.key -match '(?:^|\\)\.\.?(?:\\|$)' -or $entry.key.StartsWith('\')){throw 'Invalid settings path.'}
            $path='Software\TDesk\Profile';if($entry.key){$path+='\'+$entry.key}
            $rk=[Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($path)
            try{
                $kind=[Microsoft.Win32.RegistryValueKind]$entry.kind
                $value=$entry.value
                switch($entry.kind){
                    Binary {$value=[Convert]::FromBase64String([string]$value)}
                    None {$value=[Convert]::FromBase64String([string]$value)}
                    DWord {$value=[int]$value}
                    QWord {$value=[long]$value}
                    MultiString {$value=[string[]]@($value)}
                }
                $rk.SetValue($entry.name,$value,$kind)
            }finally{$rk.Dispose()}
        }
        Move-Item -LiteralPath $stage -Destination $destination
        $record.state='committed'
        $temp=$journal+'.new'
        [IO.File]::WriteAllText($temp,($record|ConvertTo-Json),[Text.UTF8Encoding]::new($false))
        $previous=Join-Path $base ('migration-v1-before-commit-'+[Guid]::NewGuid().ToString('N')+'.json')
        [IO.File]::Replace($temp,$journal,$previous)
        Remove-Item -LiteralPath $pending
    }catch{Undo-Import;throw}
}finally{
    if($held){$gate.ReleaseMutex()}
    $gate.Dispose()
}