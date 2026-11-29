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
    $raw=Export-ScheduledTask -TaskName $name
    $raw|Set-Content (Join-Path $Evidence 'startup-task.xml')
    [xml]$xml=$raw
    $t=$xml.Task
    function Resolve-Sid([string]$identity){
        if($identity -match '^S-1-'){return ([Security.Principal.SecurityIdentifier]::new($identity)).Value}
        return ([Security.Principal.NTAccount]::new($identity)).Translate([Security.Principal.SecurityIdentifier]).Value
    }
    # Export-ScheduledTask may omit default RunLevel. Query the effective
    # registered principal through Task Scheduler's API instead.
    $service=New-Object -ComObject 'Schedule.Service'
    $service.Connect()
    $effectiveRunLevel=[int]$service.GetFolder('\').GetTask($name).Definition.Principal.RunLevel
    $actual=[ordered]@{
        effectiveRunLevel=$effectiveRunLevel
        triggerUser=[string]$t.Triggers.LogonTrigger.UserId
        delay=[string]$t.Triggers.LogonTrigger.Delay
        principalUser=[string]$t.Principals.Principal.UserId
        logonType=[string]$t.Principals.Principal.LogonType
        runLevel=[string]$t.Principals.Principal.RunLevel
        command=[string]$t.Actions.Exec.Command
        workingDirectory=[string]$t.Actions.Exec.WorkingDirectory
    }
    $actual|ConvertTo-Json -Compress|Write-Host
    if((Resolve-Sid $actual.triggerUser) -ne $sid -or ($actual.delay -and [Xml.XmlConvert]::ToTimeSpan($actual.delay).Ticks -ne 0) -or
       (Resolve-Sid $actual.principalUser) -ne $sid -or $actual.logonType -ne 'InteractiveToken' -or
       ($effectiveRunLevel -ne 0 -or ($actual.runLevel -and $actual.runLevel -ne 'LeastPrivilege')) -or $actual.command -ine $Exe -or
       $actual.workingDirectory -ine (Split-Path -Parent $Exe)){throw 'Incorrect startup task identity or policy'}
    Toggle '--startup-disable'
    if(Get-ScheduledTask -TaskName $name -ErrorAction SilentlyContinue){throw 'Startup task was not removed'}
    'AT_LOGON=PASS','CURRENT_USER_INTERACTIVE=PASS','LEAST_PRIVILEGE=PASS','EXECUTABLE_AND_CWD=PASS','IDEMPOTENCE=PASS','DISABLE=PASS'|Set-Content (Join-Path $Evidence 'startup-task.txt')
}finally{
    if(Get-ScheduledTask -TaskName $name -ErrorAction SilentlyContinue){Unregister-ScheduledTask -TaskName $name -Confirm:$false}
}