param(
    [Parameter(Mandatory)][string]$PackageDirectory,
    [Parameter(Mandatory)][string]$InstallGuard
)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($PackageDirectory)
$payload = Join-Path $root 'sdk'
function Assert-Ordinary([string]$Path) {
    $cursor = [IO.Path]::GetFullPath($Path)
    while ($cursor) {
        if ((Test-Path -LiteralPath $cursor) -and ((Get-Item -Force -LiteralPath $cursor).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Reparse input: $cursor" }
        $cursor = [IO.Path]::GetDirectoryName($cursor)
    }
}
function Ordinary-Files([string]$Path) {
    Assert-Ordinary $Path
    foreach ($entry in Get-ChildItem -LiteralPath $Path -Force) {
        Assert-Ordinary $entry.FullName
        if ($entry.PSIsContainer) { Ordinary-Files $entry.FullName } else { $entry }
    }
}
Assert-Ordinary $InstallGuard
$files = @(Ordinary-Files $payload | Sort-Object FullName)
$manifestPath = Join-Path $payload 'artest-authoring-sdk.json'
$manifest = Get-Content -Raw -LiteralPath $manifestPath | ConvertFrom-Json
if ($manifest.schema -ne 'artest.schema.authoring-sdk.v1' -or $manifest.kitVersion -ne '0.5.0' -or $manifest.configuration -ne 'Release') { throw 'Unsupported package declaration.' }
$packageBinding = Get-Content -Raw -LiteralPath (Join-Path $root 'package-evidence.json') | ConvertFrom-Json
if ((Get-FileHash -LiteralPath $manifestPath).Hash.ToLowerInvariant() -cne $packageBinding.payloadDescriptorSha256) { throw 'Package evidence does not match the payload descriptor.' }
$msi = Join-Path $root 'ARTestDevelopmentKit-0.5.0-evaluation-windows-x64.msi'
if (Test-Path -LiteralPath $msi) { throw 'Preserve previous installer; use a fresh candidate directory.' }
$engine = Join-Path $env:WINDIR 'System32/msi.dll'
$authority = Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot '../source/ARTest.SDK/development-kit/authoring-kit-version.json') | ConvertFrom-Json -AsHashtable
$engineVersion = (Get-Item -LiteralPath $engine).VersionInfo.FileVersion
$engineHash = (Get-FileHash -LiteralPath $engine).Hash.ToLowerInvariant()
if (!$engineVersion -or $authority.installerEngineSha256[$engineVersion] -cne $engineHash) {
    throw "Unrecognized Windows Installer engine: $engineVersion ($engineHash). Review the exact version and SHA-256 before packaging."
}
$wi = New-Object -ComObject WindowsInstaller.Installer
$seen = @{}
foreach ($entry in $manifest.files) {
    if (!$entry.path -or $entry.path -match '[\\:<>"|?*\x00-\x1f]' -or $entry.path.StartsWith('/') -or
        @($entry.path.Split('/') | Where-Object { !$_ -or $_ -in '.', '..' -or $_.EndsWith('.') -or $_.EndsWith(' ') }).Count -or
        $seen.ContainsKey($entry.path)) { throw 'Unsafe/duplicate package entry.' }
    $seen[$entry.path] = $true
    if ((Get-FileHash -LiteralPath (Join-Path $payload $entry.path)).Hash.ToLowerInvariant() -cne $entry.sha256) { throw "Corrupt package: $($entry.path)" }
}
if ($files.Count -ne $seen.Count + 1) { throw 'Unexpected package files.' }
$work = Join-Path $root ('installer-build-' + [Guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $work
$db = $wi.OpenDatabase($msi, 3)
function Sql([string]$query) {
    try { $view = $db.OpenView($query); try { $null = $view.Execute() } finally { $null = $view.Close() } }
    catch { throw "MSI SQL failed: $query / $_" }
}
function Table([string]$name, [string]$columns, [string]$keys) { Sql ('CREATE TABLE `' + $name + '` (' + $columns + ' PRIMARY KEY ' + $keys + ')') }
function Row([string]$table, [object[]]$values) {
    $view = $db.OpenView('SELECT * FROM `' + $table + '`')
    try {
        $null = $view.Execute(); $record = $wi.CreateRecord($values.Count)
        for ($i=0; $i -lt $values.Count; $i++) {
            if ($null -eq $values[$i]) { continue }
            if ($values[$i] -is [int]) { $record.IntegerData($i+1) = $values[$i] }
            else { $record.StringData($i+1) = [string]$values[$i] }
        }
        $null = $view.Modify(1, $record)
    } finally { $null = $view.Close() }
}
function Stream([string]$table,[string]$name,[string]$path) {
    $view=$db.OpenView('INSERT INTO `' + $table + '` (`Name`, `Data`) VALUES (?, ?)')
    try { $r=$wi.CreateRecord(2); $r.StringData(1)=$name; $r.SetStream(2,$path); $null = $view.Execute($r) } finally { $null = $view.Close() }
}
function Id([string]$value) { $bytes=[Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes('ARTestDEV017/'+$value)); '{'+([Guid]::new([byte[]]$bytes[0..15])).ToString().ToUpperInvariant()+'}' }
Table Property '`Property` CHAR(72) NOT NULL, `Value` CHAR(0) NOT NULL LOCALIZABLE' '`Property`'
$product = Id 'product/0.5.0'
foreach ($pair in @(
 @('ProductCode',$product), @('ProductName','ARTest Authoring SDK 0.5.0 (evaluation)'),
 @('ProductVersion','0.5.0'), @('ProductLanguage','1033'), @('Manufacturer','ARTest'),
 @('UpgradeCode',(Id 'upgrade')), @('INSTALLLEVEL','1'), @('DefaultUIFont','DefaultFont'),
 @('ARPNOMODIFY','1'),
 @('SecureCustomProperties','INSTALLROOT;SDKROOT'), @('REBOOT','ReallySuppress')
)) { Row Property $pair }
Table Directory '`Directory` CHAR(72) NOT NULL, `Directory_Parent` CHAR(72), `DefaultDir` CHAR(255) NOT NULL LOCALIZABLE' '`Directory`'
Row Directory @('TARGETDIR',$null,'SourceDir')
Row Directory @('LocalAppDataFolder','TARGETDIR','.')
Row Directory @('ProgramsDir','LocalAppDataFolder','Programs')
Row Directory @('VendorDir','ProgramsDir','ARTest')
Row Directory @('INSTALLROOT','VendorDir','SDK050|Authoring SDK 0.5.0')
Row Directory @('SDKROOT','INSTALLROOT','sdk')
$dirs=@{''='SDKROOT'}
function DirectoryId([string]$relative) {
    if ($dirs.ContainsKey($relative)) { return $dirs[$relative] }
    $parent=[IO.Path]::GetDirectoryName($relative).Replace('\','/')
    $parentId=DirectoryId $parent
    $id='D'+$dirs.Count; $dirs[$relative]=$id
    $leaf=[IO.Path]::GetFileName($relative)
    Row Directory @($id,$parentId,('D'+$dirs.Count+'|'+$leaf))
    return $id
}
Table Feature '`Feature` CHAR(38) NOT NULL, `Feature_Parent` CHAR(38), `Title` CHAR(64) LOCALIZABLE, `Description` CHAR(255) LOCALIZABLE, `Display` SHORT, `Level` SHORT NOT NULL, `Directory_` CHAR(72), `Attributes` SHORT NOT NULL' '`Feature`'
Row Feature @('Authoring',$null,'Authoring SDK','ARTestDev and Python/C++ authoring resources',1,1,'SDKROOT',0)
Table Component '`Component` CHAR(72) NOT NULL, `ComponentId` CHAR(38), `Directory_` CHAR(72) NOT NULL, `Attributes` SHORT NOT NULL, `Condition` CHAR(255), `KeyPath` CHAR(72)' '`Component`'
Table FeatureComponents '`Feature_` CHAR(38) NOT NULL, `Component_` CHAR(72) NOT NULL' '`Feature_`, `Component_`'
Table File '`File` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL LOCALIZABLE, `FileSize` LONG NOT NULL, `Version` CHAR(72), `Language` CHAR(20), `Attributes` SHORT, `Sequence` LONG NOT NULL' '`File`'
$ddf = [Collections.Generic.List[string]]::new()
foreach ($line in @('.OPTION EXPLICIT','.Set Cabinet=on','.Set Compress=on','.Set CompressionType=MSZIP','.Set CabinetNameTemplate=payload.cab',('.Set DiskDirectoryTemplate="'+$work+'"'),'.Set MaxDiskSize=0')) { $ddf.Add($line) }
$n=0
foreach ($file in $files) {
    $n++; $key='F'+$n
    $relative=[IO.Path]::GetRelativePath($payload,$file.FullName).Replace('\','/')
    $directory=DirectoryId ([IO.Path]::GetDirectoryName($relative).Replace('\','/'))
    Row Component @($key,(Id ('component/0.5.0/'+$relative)),$directory,256,$null,$key)
    Row FeatureComponents @('Authoring',$key)
    Row File @($key,$key,('F'+$n+'|'+$file.Name),[int]$file.Length,$null,$null,16384,$n)
    $ddf.Add('"'+$file.FullName+'" '+$key)
}
$ddfPath=Join-Path $work 'payload.ddf'
$ddf | Set-Content -LiteralPath $ddfPath -Encoding ascii
Push-Location $work
try { & "$env:WINDIR/System32/makecab.exe" /F $ddfPath > (Join-Path $work 'makecab.log'); if ($LASTEXITCODE) { throw "makecab exit $LASTEXITCODE" } } finally { Pop-Location }
Table Media '`DiskId` SHORT NOT NULL, `LastSequence` LONG NOT NULL, `DiskPrompt` CHAR(64) LOCALIZABLE, `Cabinet` CHAR(255), `VolumeLabel` CHAR(32), `Source` CHAR(72)' '`DiskId`'
Row Media @(1,$n,$null,'#payload.cab',$null,$null)
Stream '_Streams' 'payload.cab' (Join-Path $work 'payload.cab')
Table Binary '`Name` CHAR(72) NOT NULL, `Data` OBJECT NOT NULL' '`Name`'
Stream 'Binary' 'InstallGuard' ([IO.Path]::GetFullPath($InstallGuard))
Table CustomAction '`Action` CHAR(72) NOT NULL, `Type` SHORT NOT NULL, `Source` CHAR(72), `Target` CHAR(255)' '`Action`'
Row CustomAction @('CheckDestination',1,'InstallGuard','CheckDestination')
Table LaunchCondition '`Condition` CHAR(255) NOT NULL, `Description` CHAR(255) NOT NULL LOCALIZABLE' '`Condition`'
Row LaunchCondition @('VersionNT64 AND NOT VersionNTARM64','This evaluation SDK requires Windows x64.')
foreach ($table in 'InstallExecuteSequence','InstallUISequence') {
 Table $table '`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT' '`Action`'
 foreach ($action in @(@('LaunchConditions',100),@('CostInitialize',800),@('FileCost',900),@('CostFinalize',1000))) { Row $table @($action[0],$null,$action[1]) }
}
foreach ($action in @(
 @('CheckDestination',1100),@('InstallValidate',1400),@('InstallInitialize',1500),
 @('ProcessComponents',1600),@('UnpublishFeatures',1800),@('RemoveFiles',3500),
 @('InstallFiles',4000),@('RegisterUser',6000),@('RegisterProduct',6100),
 @('PublishFeatures',6300),@('PublishProduct',6400),@('InstallFinalize',6600)
)) { Row InstallExecuteSequence @($action[0],$null,$action[1]) }
Row InstallUISequence @('Destination','NOT Installed',1230)
Row InstallUISequence @('Maintenance','Installed',1240)
Row InstallUISequence @('ExecuteAction',$null,1300)
Table TextStyle '`TextStyle` CHAR(72) NOT NULL, `FaceName` CHAR(32) NOT NULL, `Size` SHORT NOT NULL, `Color` LONG, `StyleBits` SHORT' '`TextStyle`'
Row TextStyle @('DefaultFont','Segoe UI',9,0,0)
Table Dialog '`Dialog` CHAR(72) NOT NULL, `HCentering` SHORT NOT NULL, `VCentering` SHORT NOT NULL, `Width` SHORT NOT NULL, `Height` SHORT NOT NULL, `Attributes` LONG NOT NULL, `Title` CHAR(128) LOCALIZABLE, `Control_First` CHAR(50), `Control_Default` CHAR(50), `Control_Cancel` CHAR(50)' '`Dialog`'
Table Control '`Dialog_` CHAR(72) NOT NULL, `Control` CHAR(50) NOT NULL, `Type` CHAR(20) NOT NULL, `X` SHORT NOT NULL, `Y` SHORT NOT NULL, `Width` SHORT NOT NULL, `Height` SHORT NOT NULL, `Attributes` LONG, `Property` CHAR(50), `Text` CHAR(0) LOCALIZABLE, `Control_Next` CHAR(50), `Help` CHAR(50) LOCALIZABLE' '`Dialog_`, `Control`'
Table ControlEvent '`Dialog_` CHAR(72) NOT NULL, `Control_` CHAR(50) NOT NULL, `Event` CHAR(50) NOT NULL, `Argument` CHAR(255) NOT NULL, `Condition` CHAR(255), `Ordering` SHORT' '`Dialog_`, `Control_`, `Event`, `Argument`, `Condition`'
function Control([string]$dialog,[string]$id,[string]$type,[int]$x,[int]$y,[int]$w,[int]$h,[string]$property,[string]$text,[string]$next) {
 Row Control @($dialog,$id,$type,$x,$y,$w,$h,3,$property,$text,$next,$null)
}
function Event([string]$dialog,[string]$control,[string]$event,[string]$argument,[int]$order) { Row ControlEvent @($dialog,$control,$event,$argument,'1',$order) }
Row Dialog @('Destination',50,50,390,230,3,'ARTest Authoring SDK 0.5.0','Path','Install','Cancel')
Control Destination Intro Text 15 15 360 45 $null 'Choose a local drive and folder. SDK files go in its sdk subfolder. Projects and preferences are kept separately. No prerequisites are downloaded or installed.' $null
Control Destination Path PathEdit 15 70 360 20 INSTALLROOT $null Install
Control Destination Guide Text 15 105 360 65 $null 'Enter an absolute path, for example D:\Tools\ARTest SDK. Choose an empty sdk folder. After installation open sdk\ARTestDev.exe. FIRST_USE.md explains manual Python / Visual Studio / ARTestCLI prerequisites.' $null
Control Destination Install PushButton 205 195 80 23 $null Install Cancel
Control Destination Cancel PushButton 295 195 80 23 $null Cancel Path
Event Destination Install SetTargetPath INSTALLROOT 1
Event Destination Install EndDialog Return 2
Event Destination Cancel EndDialog Exit 1
Row Dialog @('Maintenance',50,50,390,180,3,'ARTest SDK maintenance','Remove','Cancel','Cancel')
Control Maintenance Intro Text 15 20 360 65 $null 'This SDK version is already installed. Remove it to reinstall at another location. External projects and user preferences are preserved. Keep older SDKs while projects still reference them.' $null
Control Maintenance Remove PushButton 205 140 80 23 $null Remove Cancel
Control Maintenance Cancel PushButton 295 140 80 23 $null Cancel Remove
Event Maintenance Remove '[REMOVE]' ALL 1
Event Maintenance Remove EndDialog Return 2
Event Maintenance Cancel EndDialog Exit 1
$summary=$db.SummaryInformation(20)
$summary.Property(2)='ARTest Authoring SDK'
$summary.Property(3)='Local evaluation authoring resources'
$summary.Property(4)='ARTest'
$summary.Property(7)='x64;1033'
$summary.Property(9)='{'+[Guid]::NewGuid().ToString().ToUpperInvariant()+'}'
$summary.Property(14)=500
$summary.Property(15)=10
$summary.Persist(); $db.Commit()
[Runtime.InteropServices.Marshal]::FinalReleaseComObject($summary) | Out-Null
[Runtime.InteropServices.Marshal]::FinalReleaseComObject($db) | Out-Null
[GC]::Collect(); [GC]::WaitForPendingFinalizers()
[ordered]@{
 productCode=$product
 installer=(Get-FileHash -LiteralPath $msi).Hash.ToLowerInvariant()
 payloadDescriptor=(Get-FileHash -LiteralPath $manifestPath).Hash.ToLowerInvariant()
 builder=(Get-FileHash -LiteralPath $PSCommandPath).Hash.ToLowerInvariant()
 guard=(Get-FileHash -LiteralPath $InstallGuard).Hash.ToLowerInvariant()
 msiEngine=[ordered]@{version=$engineVersion; sha256=$engineHash}
 makecabSha256=(Get-FileHash "$env:WINDIR/System32/makecab.exe").Hash.ToLowerInvariant()
} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $root 'installer-evidence.json') -Encoding utf8
Write-Output "Installer: $msi"
