param([Parameter(Mandatory)][string]$Evidence)
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted'){throw 'Hosted fixture only'}
$legacy=Join-Path $env:RUNNER_TEMP 'tdesk-legacy-fixture'
$trial=Join-Path $env:RUNNER_TEMP 'tlauncher-native-trial-production-migration'
$profile=Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'TDesk\Profile'
$key='HKCU:\Software\TDesk\Profile\Impostazioni'
$testKey='HKCU:\Software\TLauncher\NativeBase\Profiles\tlauncher-native-trial-production-migration'
if(Test-Path $profile){throw 'Fixture must start without production data'}
New-Item -ItemType Directory -Path $legacy,$trial -Force|Out-Null
Set-Content -LiteralPath (Join-Path $legacy 'settings.json') -Value '{"dock":{"iconSize":51,"position":"left","autoHide":false}}'
[IO.File]::WriteAllText((Join-Path $trial '.tlauncher-native-trial'),"tlauncher-native isolated profile v1"+[char]10)
Set-Content -LiteralPath (Join-Path $trial 'wallpaper-v1.ini') -Value "schema=1"
Set-Content -LiteralPath (Join-Path $trial 'runtime.log') -Value 'must not migrate'
New-Item "$testKey\Impostazioni" -Force|Out-Null
New-ItemProperty "$testKey\Impostazioni" -Name DockIcone -PropertyType DWord -Value 57 -Force|Out-Null
New-ItemProperty $testKey -Name StatoBarra -PropertyType DWord -Value 1 -Force|Out-Null
& ./tools/tdesk-migrate-production.ps1 -LegacyProfile $legacy -AcceptedTestProfile $trial
if((Get-ItemProperty $key).DockIcone -ne 57 -or (Get-ItemProperty $key).DockLato -ne 2){throw 'Native precedence/legacy mapping mismatch'}
if(!(Test-Path "$profile\wallpaper-v1.ini") -or (Test-Path "$profile\runtime.log") -or (Test-Path "$profile\.tlauncher-native-trial")){throw 'Incorrect file migration'}
if((Get-ItemProperty 'HKCU:\Software\TDesk\Profile').PSObject.Properties['StatoBarra']){throw 'Runtime registry marker copied'}
& ./tools/tdesk-migrate-production.ps1 -LegacyProfile $legacy -AcceptedTestProfile $trial
if((Get-ItemProperty $key).DockIcone -ne 57){throw 'Idempotence failed'}
& ./tools/tdesk-migrate-production.ps1 -Rollback
if((Test-Path $profile) -or (Test-Path $key)){throw 'Rollback failed'}
if(!(Test-Path "$trial\runtime.log") -or (Get-ItemProperty "$testKey\Impostazioni").DockIcone -ne 57){throw 'Source profile changed'}
'MIGRATION_LEGACY=PASS','ACCEPTED_TEST_PRECEDENCE=PASS','JOURNAL_EXCLUSION=PASS','IDEMPOTENCE=PASS','ROLLBACK=PASS'|Set-Content (Join-Path $Evidence 'production-migration.txt')