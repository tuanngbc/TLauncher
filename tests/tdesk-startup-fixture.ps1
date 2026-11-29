param([Parameter(Mandatory)][string]$Exe,[Parameter(Mandatory)][string]$Evidence)
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted'){throw 'Hosted fixture only'}
Remove-Item Env:TLAUNCHER_NATIVE_TRIAL_DIR -ErrorAction SilentlyContinue
$sid=[Security.Principal.WindowsIdentity]::GetCurrent().User.Value
$name='TDesk-Logon-'+$sid
if(Get-ScheduledTask -TaskName $name -ErrorAction SilentlyContinue){throw 'Startup fixture requires an unused task identity'}
function Toggle([string]$Argument){
    $p=Start-Process -FilePath $Exe -ArgumentList $Argument -Wait -PassThru
    if($p.ExitCode -ne 0){throw "Startup operation returned $($p.ExitCode)"}
}
try{
    Toggle '--startup-enable'
    Toggle '--startup-enable'
    $tasks=@(Get-ScheduledTask -TaskName $name)
    if($tasks.Count -ne 1){throw 'Duplicate startup task'}
    [xml]$xml=Export-ScheduledTask -TaskName $name
    $t=$xml.Task
    if($t.Triggers.LogonTrigger.UserId -ne $sid -or $t.Triggers.LogonTrigger.Delay -or
       $t.Principals.Principal.UserId -ne $sid -or $t.Principals.Principal.LogonType -ne 'InteractiveToken' -or
       $t.Principals.Principal.RunLevel -ne 'LeastPrivilege' -or $t.Actions.Exec.Command -ine $Exe -or
       $t.Actions.Exec.WorkingDirectory -ine (Split-Path -Parent $Exe)){throw 'Incorrect startup task identity or policy'}
    Toggle '--startup-disable'
    if(Get-ScheduledTask -TaskName $name -ErrorAction SilentlyContinue){throw 'Startup task was not removed'}
    'AT_LOGON=PASS','CURRENT_USER_INTERACTIVE=PASS','LEAST_PRIVILEGE=PASS','EXECUTABLE_AND_CWD=PASS','IDEMPOTENCE=PASS','DISABLE=PASS'|Set-Content (Join-Path $Evidence 'startup-task.txt')
}finally{
    if(Get-ScheduledTask -TaskName $name -ErrorAction SilentlyContinue){Unregister-ScheduledTask -TaskName $name -Confirm:$false}
}