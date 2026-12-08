param(
    [Parameter(Mandatory)][string]$PackageDirectory,
    [Parameter(Mandatory)][string]$EvidenceDirectory,
    [Parameter(Mandatory)][string[]]$Destinations
)
$ErrorActionPreference='Stop'
$package=[IO.Path]::GetFullPath($PackageDirectory)
$evidence=[IO.Path]::GetFullPath($EvidenceDirectory)
if (Test-Path -LiteralPath $evidence) { throw 'Evidence directory must be new.' }
$null=New-Item -ItemType Directory -Path $evidence
$msi=Join-Path $package 'ARTestDevelopmentKit-0.5.0-evaluation-windows-x64.msi'
$binding=Get-Content -Raw (Join-Path $package 'installer-evidence.json') | ConvertFrom-Json
if ((Get-FileHash $msi).Hash.ToLowerInvariant() -cne $binding.installer) { throw 'Installer binding mismatch.' }
# Unpublished candidates share a ProductCode. Never run maintenance on a user's installation.
$wi=New-Object -ComObject WindowsInstaller.Installer
$db=$wi.OpenDatabase($msi,0)
$view=$db.OpenView("SELECT ``Value`` FROM ``Property`` WHERE ``Property``='ProductCode'")
try { $null=$view.Execute(); $code=$view.Fetch().StringData(1) } finally { $null=$view.Close() }
if ($code -cne '{043A5289-FCB5-6F65-2F12-015C1A7C698F}' -or $code -cne $binding.productCode) {
    throw 'Unexpected installer identity. No installation or removal attempted.'
}
[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($view)
[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($db)
function Assert-ProductAbsent {
    $state=$wi.ProductState($code)
    $registered=$false
    foreach ($hive in 'HKCU:', 'HKLM:') {
        foreach ($path in 'Software/Microsoft','Software/WOW6432Node/Microsoft') {
            if (Test-Path -LiteralPath "$hive/$path/Windows/CurrentVersion/Uninstall/$code") { $registered=$true }
        }
    }
    if ($state -ne -1 -or $registered) {
        throw "DEV017_PRODUCT_IN_USE: $code (state=$state, registration=$registered). Use a clean test machine. Preserve the existing SDK."
    }
}
function Invoke-Msi([string[]]$Arguments,[string]$Name,[int]$Expected=0) {
    $log=Join-Path $evidence "$Name.log"
    $process=Start-Process "$env:WINDIR/System32/msiexec.exe" -ArgumentList ($Arguments + @('/qn','/norestart','/l*v',('"'+$log+'"'))) -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(120000)) { throw "MSI did not finish within 120 s. Preserve the process/log and inspect: $log" }
    if ($process.ExitCode -ne $Expected) { throw "MSI $Name expected $Expected, got $($process.ExitCode). See $log" }
}
function Preferences {
    $key=[Microsoft.Win32.Registry]::CurrentUser.OpenSubKey('Software\ARTest\ARTestDev',$false)
    if ($null -eq $key) { return 'absent' }
    function Read-Tree($node) {
        # Preserve empty keys, value kinds and unexpanded strings. Persist only the digest.
        [ordered]@{
            key=$node.Name
            values=@(foreach($name in $node.GetValueNames() | Sort-Object) {
                [ordered]@{name=$name; kind=$node.GetValueKind($name).ToString(); value=$node.GetValue($name,$null,[Microsoft.Win32.RegistryValueOptions]::DoNotExpandEnvironmentNames)}
            })
        }
        foreach($child in $node.GetSubKeyNames() | Sort-Object) {
            $next=$node.OpenSubKey($child,$false)
            if (!$next) { throw 'Preference tree changed during inspection.' }
            try { Read-Tree $next } finally { $next.Dispose() }
        }
    }
    try { $snapshot=@(Read-Tree $key) } finally { $key.Dispose() }
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes(($snapshot | ConvertTo-Json -Depth 15 -Compress))))
}
# Inspection only: the gate must never create, replace or repair user preferences.
$before=Preferences
$results=@()
try {
foreach($destination in $Destinations) {
    Assert-ProductAbsent
    $destination=[IO.Path]::GetFullPath($destination)
    if(Test-Path -LiteralPath $destination) { throw "Choose an unused test destination: $destination" }
    $index=$results.Count
    $null=New-Item -ItemType Directory -Path "$destination/sdk"
    $sentinel="$destination/sdk/foreign.txt"
    'preserve occupied destination' | Set-Content -LiteralPath $sentinel
    $sentinelHash=(Get-FileHash $sentinel).Hash
    Invoke-Msi @('/i',('"'+$msi+'"'),('INSTALLROOT="'+$destination+'"')) "$index-occupied" 1603
    if((Get-FileHash $sentinel).Hash -ne $sentinelHash -or (Test-Path "$destination/sdk/ARTestDev.exe")) { throw 'Occupied destination was modified.' }
    # Exact test-owned file, verified immediately above; no recursive deletion.
    Remove-Item -LiteralPath $sentinel
    Assert-ProductAbsent
    Invoke-Msi @('/i',('"'+$msi+'"'),('INSTALLROOT="'+$destination+'"')) "$index-install"
    $descriptor="$destination/sdk/artest-authoring-sdk.json"
    if((Get-FileHash $descriptor).Hash.ToLowerInvariant() -cne $binding.payloadDescriptor) { throw 'Installed descriptor differs.' }
    $manifest=Get-Content -Raw $descriptor | ConvertFrom-Json
    foreach($file in $manifest.files) {
        if((Get-FileHash -LiteralPath (Join-Path "$destination/sdk" $file.path)).Hash.ToLowerInvariant() -cne $file.sha256) { throw "Installed mismatch: $($file.path)" }
    }
    if(@(Get-ChildItem "$destination/sdk" -Recurse -Force -File).Count -ne $manifest.files.Count+1) { throw 'Unexpected installed file.' }
    Invoke-Msi @('/i',('"'+$msi+'"')) "$index-repeat"
    $null=New-Item -ItemType Directory -Path "$destination/external project"
    'owned by user' | Set-Content -LiteralPath "$destination/external project/source.txt"
    'unknown SDK content must survive uninstall' | Set-Content -LiteralPath $sentinel
    $projectHash=(Get-FileHash "$destination/external project/source.txt").Hash
    $unknownHash=(Get-FileHash $sentinel).Hash
    if ($wi.ProductState($code) -ne 5 -or (Get-FileHash -LiteralPath $descriptor).Hash.ToLowerInvariant() -cne $binding.payloadDescriptor) {
        throw 'Cannot verify test installation before uninstall. Preserve it for inspection.'
    }
    Invoke-Msi @('/x',$code) "$index-uninstall"
    Assert-ProductAbsent
    if(Test-Path "$destination/sdk/ARTestDev.exe") { throw 'Uninstall left an owned executable.' }
    if((Get-FileHash "$destination/external project/source.txt").Hash -ne $projectHash -or (Get-FileHash $sentinel).Hash -ne $unknownHash -or (Preferences) -ne $before) { throw 'Uninstall changed user-owned data/preferences.' }
    $results += [ordered]@{destination=$destination; files=$manifest.files.Count; occupied='rejected'; install='pass'; repeat='pass'; uninstall='pass'; externalProject='preserved'; unknownFile='preserved'; preferences='preserved'}
}
} finally {
    $after=Preferences
    [ordered]@{before=$before; after=$after; unchanged=($before -ceq $after)} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $evidence 'preferences.json')
    if ($before -cne $after) { throw 'Preferences changed during the installer test interval.' }
}
[ordered]@{installerSha256=$binding.installer; descriptorSha256=$binding.payloadDescriptor; preferencesBefore=$before; results=$results; humanAcceptance='pending'; guiInstallerObservation='not performed by this silent gate'} | ConvertTo-Json -Depth 8 | Set-Content (Join-Path $evidence 'results.json')
$results | Format-Table
