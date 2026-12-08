param(
 [Parameter(Mandatory)][string]$PackageDirectory,
 [Parameter(Mandatory)][string]$TestBinaryDirectory,
 [Parameter(Mandatory)][string]$ExternalRoot,
 [Parameter(Mandatory)][string]$Python,
 [string]$CliDirectory,
 [string]$NativeRuntimeDirectory,
 [string]$Msbuild
)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$root=[IO.Path]::GetFullPath($ExternalRoot)
if($root.StartsWith($repo,[StringComparison]::OrdinalIgnoreCase) -or (Test-Path $root)) { throw 'Choose a fresh external directory outside the checkout.' }
$null=New-Item -ItemType Directory -Path $root
$archive=Join-Path ([IO.Path]::GetFullPath($PackageDirectory)) 'ARTestDevelopmentKit-0.5.0-evaluation-windows-x64.zip'
$binding=Get-Content -Raw (Join-Path $PackageDirectory 'package-evidence.json') | ConvertFrom-Json
if((Get-FileHash $archive).Hash.ToLowerInvariant() -cne $binding.archiveSha256) { throw 'Archive binding mismatch.' }
$zip=[IO.Compression.ZipFile]::OpenRead($archive)
$seen=@{}
try {
 foreach($entry in $zip.Entries) {
  $path=$entry.FullName
  if(!$path -or $path -match '(^/|\\|:|(^|/)\.\.?(/|$))' -or $seen.ContainsKey($path) -or (($entry.ExternalAttributes -shr 16) -band 0xF000) -eq 0xA000) { throw "Unsafe archive entry: $path" }
  $seen[$path]=$true
 }
} finally { $zip.Dispose() }
$sdk=Join-Path $root 'SDK with spaces'
[IO.Compression.ZipFile]::ExtractToDirectory($archive,$sdk)
$harness=Join-Path $root 'harness'
$null=New-Item -ItemType Directory -Path $harness
foreach($name in 'ARTestDevAuthoringTests.exe','ARTestDevEditorProbe.exe','Qt6Test.dll') { Copy-Item -LiteralPath (Join-Path $TestBinaryDirectory $name) -Destination $harness }
foreach($name in 'Qt6Core.dll','Qt6Concurrent.dll','msvcp140.dll','msvcp140_1.dll','msvcp140_2.dll','vcruntime140.dll','vcruntime140_1.dll') { Copy-Item -LiteralPath (Join-Path $sdk $name) -Destination $harness }
if ($CliDirectory) {
 if (!$NativeRuntimeDirectory -or !$Msbuild) { throw 'Integration requires explicit native runtime and MSBuild inputs.' }
 $cli=Join-Path $root 'Independent CLI'
 $null=New-Item -ItemType Directory -Path $cli
 foreach($name in 'ARTestCLI.exe','ARTestEngine.dll') { Copy-Item -LiteralPath (Join-Path $CliDirectory $name) -Destination $cli }
 foreach($name in 'msvcp140.dll','msvcp140_atomic_wait.dll','vcruntime140.dll','vcruntime140_1.dll') { Copy-Item -LiteralPath (Join-Path $NativeRuntimeDirectory $name) -Destination $cli }
 foreach($name in 'ARTestDevIntegrationTests.exe','ARTestDevIncompatiblePython.exe') { Copy-Item -LiteralPath (Join-Path $TestBinaryDirectory $name) -Destination $harness }
 $env:ARTESTDEV_TEST_CLI=Join-Path $cli 'ARTestCLI.exe'
 $env:ARTESTDEV_TEST_CONFIGURATION='Release'
 $env:ARTESTDEV_TEST_MSBUILD=$Msbuild
 $env:QTEST_FUNCTION_TIMEOUT='1800000'
}
$env:ARTESTDEV_TEST_STAGING=$sdk
$env:ARTESTDEV_TEST_PYTHON=$Python
$locks=[Collections.Generic.List[IO.FileStream]]::new()
$tracked=@(& git -C $repo ls-files) # Resolve the Git inventory before restricting PATH.
$env:PATH="$env:WINDIR/System32;$env:WINDIR"
if(!$tracked.Count) { throw 'No checkout source inventory.' }
try {
 foreach($relative in $tracked) {
  $path=Join-Path $repo $relative
  if(Test-Path -LiteralPath $path -PathType Leaf) { $locks.Add([IO.File]::Open($path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::None)) }
 }
 $denied=$false
 try { $probe=[IO.File]::OpenRead((Join-Path $repo 'source/ARTestDev/Authoring.cpp')); $probe.Dispose() } catch [IO.IOException] { $denied=$true }
 if(!$denied) { throw 'Checkout denial probe failed.' }
 $previousIntegrationRoot=$env:ARTESTDEV_TEST_INTEGRATION_ROOT
 Push-Location $root
 try {
  $env:ARTESTDEV_TEST_INTEGRATION_ROOT=$root
  & "$harness/ARTestDevAuthoringTests.exe" -o "$root/authoring.txt,txt"
  if($LASTEXITCODE) { throw "External authoring exit $LASTEXITCODE" }
  $env:ARTESTDEV_TEST_PYTHON=''
  $pythonLock=[IO.File]::Open($Python,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::None)
  try {
   & "$harness/ARTestDevAuthoringTests.exe" variants:cpp/driver-command variants:cpp/driver-only variants:cpp/command-only -o "$root/native-with-python-locked.txt,txt"
   if($LASTEXITCODE) { throw "Native-only exit $LASTEXITCODE" }
   if ($CliDirectory) {
    & "$harness/ARTestDevIntegrationTests.exe" realIntegration:cpp-driver-only realIntegration:cpp-command-only realIntegration:cpp-driver-command -o "$root/native-integration.txt,txt"
    if($LASTEXITCODE) { throw "External native integration exit $LASTEXITCODE" }
   }
  } finally { $pythonLock.Dispose() }
  if ($CliDirectory) {
   $env:ARTESTDEV_TEST_PYTHON=$Python
   $compilerLock=[IO.File]::Open($Msbuild,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::None)
   try {
    & "$harness/ARTestDevIntegrationTests.exe" realIntegration:python-driver-only realIntegration:python-command-only realIntegration:python-driver-command -o "$root/python-integration.txt,txt"
    if($LASTEXITCODE) { throw "External Python integration exit $LASTEXITCODE" }
   } finally { $compilerLock.Dispose() }
  }
 } finally {
  $env:ARTESTDEV_TEST_INTEGRATION_ROOT=$previousIntegrationRoot
  Pop-Location
 }
 [ordered]@{archiveSha256=$binding.archiveSha256; descriptorSha256=$binding.payloadDescriptorSha256; lockedCheckoutFiles=$locks.Count; checkoutDeniedProbe=$denied; sdk=$sdk; workingDirectory=$root; authoring='pass'; nativeWithPythonLocked='pass'; integration=([bool]$CliDirectory); pythonWithMsbuildLocked=([bool]$CliDirectory); human='pending'} | ConvertTo-Json | Set-Content "$root/results.json"
} finally { foreach($handle in $locks) { $handle.Dispose() } }
Write-Output "External evidence: $root"
