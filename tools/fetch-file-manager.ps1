[CmdletBinding()]
param([string]$Destination='native-build/file-manager',[string]$Cache=(Join-Path $env:RUNNER_TEMP 'tdesk-rustyfiles-1.3.4'))
$ErrorActionPreference='Stop'
if($env:GITHUB_ACTIONS -ne 'true'){throw 'Companion preparation runs exclusively on GitHub-hosted Actions.'}
$version='1.3.4'
$expected='df9e23ec6139bce9f3d00a5c3ec3bb52beb0b404459f56f264f1d1ea6ea5076e'
$url='https://github.com/gelenmedya/rustyfiles/releases/download/v1.3.4/rustyfiles-win-Portable.zip'
New-Item -ItemType Directory -Path $Cache -Force|Out-Null
$zip=Join-Path $Cache 'rustyfiles-win-Portable.zip'
if(!(Test-Path -LiteralPath $zip) -or (Get-FileHash $zip).Hash -ine $expected){Invoke-WebRequest $url -OutFile $zip}
if((Get-FileHash $zip).Hash -ine $expected){throw 'Pinned RustyFiles portable checksum mismatch'}
$destinationPath=[IO.Path]::GetFullPath($Destination).TrimEnd('\')
if(Test-Path -LiteralPath $destinationPath){throw 'Companion destination must be vacant'}
New-Item -ItemType Directory -Path $destinationPath -Force|Out-Null
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive=[IO.Compression.ZipFile]::OpenRead($zip)
try {
 $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase);$bytes=0L
 foreach($entry in $archive.Entries){
  $path=$entry.FullName.Replace('\','/').TrimEnd('/')
  if(!$path){continue}
  if($path.StartsWith('/') -or $path.Split('/') -match '^(?:\.|\.\.)$|[:<>|?*"]|[. ]$' -or (($entry.ExternalAttributes-shr 16)-band 0xf000) -eq 0xa000){throw 'Unsafe companion archive member'}
  $target=[IO.Path]::GetFullPath((Join-Path $destinationPath $path))
  if(!$target.StartsWith($destinationPath+'\',[StringComparison]::OrdinalIgnoreCase) -or !$seen.Add($target)){throw 'Uncontained or duplicate companion member'}
  $bytes+=$entry.Length;if($bytes -gt 512MB){throw 'Companion expansion exceeds bound'}
  if($entry.FullName.EndsWith('/')){New-Item -ItemType Directory -Path $target -Force|Out-Null}
  else {New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force|Out-Null;[IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$target,$false)}
 }
}finally{$archive.Dispose()}
$exe=Get-ChildItem -LiteralPath $destinationPath -Recurse -File -Filter 'rustyfiles.exe'|Sort-Object Length -Descending|Select-Object -First 1
if(!$exe){throw 'RustyFiles main executable missing'}
$entry=$exe.FullName.Substring($destinationPath.Length+1)
[IO.File]::WriteAllText((Join-Path $destinationPath 'entry.txt'),$entry+[char]10,[Text.Encoding]::ASCII)
Invoke-WebRequest 'https://raw.githubusercontent.com/gelenmedya/rustyfiles/v1.3.4/LICENSE' -OutFile (Join-Path $destinationPath 'RUSTYFILES-LICENSE.txt')
@{version=$version;source='https://github.com/gelenmedya/rustyfiles';download=$url;archiveSha256=$expected;executable=$entry;executableSha256=(Get-FileHash $exe.FullName).Hash.ToLowerInvariant()}|ConvertTo-Json|Set-Content (Join-Path $destinationPath 'COMPANION.json') -Encoding UTF8
'RUSTYFILES_PORTABLE_PINNED_SHA256=PASS'
'RUSTYFILES_IS_ON_DEMAND_NOT_A_TDESK_STARTUP_PROCESS=YES'
