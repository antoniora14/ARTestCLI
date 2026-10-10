param(
    [Parameter(Mandatory)][string]$Executable,
    [Parameter(Mandatory)][string]$QtRoot,
    [Parameter(Mandatory)][string]$Wheelhouse,
    [Parameter(Mandatory)][string]$CrtRoot,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$output = [IO.Path]::GetFullPath($OutputDirectory)
$artifactRoot = Join-Path $repo 'artifacts/sdk-packages'
if (!$output.StartsWith($artifactRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) { throw 'Package outputs must be inside artifacts/sdk-packages.' }
if (Test-Path -LiteralPath $output) { throw 'Choose a fresh output directory; historical candidates are never overwritten.' }
$ancestor = $output
while ($ancestor) {
    if ((Test-Path -LiteralPath $ancestor) -and ((Get-Item -Force -LiteralPath $ancestor).Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Reparse output ancestor: $ancestor" }
    $ancestor = [IO.Path]::GetDirectoryName($ancestor)
}
$kitVersionAuthority = Get-Content -Raw (Join-Path $repo 'source/ARTest.SDK/development-kit/authoring-kit-version.json') | ConvertFrom-Json
if ($kitVersionAuthority.kitVersion -ne '0.5.0' -or $kitVersionAuthority.platform -ne 'windows-x64') { throw 'Review distribution compatibility before changing version.' }
$null = New-Item -ItemType Directory -Path $output
$payload = Join-Path $output 'sdk'
. (Join-Path $repo 'source/ARTestDev/StageDevelopment.ps1') -Executable $Executable -QtRoot $QtRoot -Destination $payload -Wheelhouse $Wheelhouse -Configuration Release
$staging = Join-Path $payload 'artestdev-staging.json'
$manifest = Get-Content -Raw $staging | ConvertFrom-Json
$extras = [ordered]@{
    'FIRST_USE.md' = 'FIRST_USE.md'
    'notices/DISTRIBUTION-NOTICES.md' = 'DISTRIBUTION-NOTICES.md'
    'notices/LGPL-3.0.txt' = 'LGPL-3.0.txt'
    'notices/GPL-3.0.txt' = 'GPL-3.0.txt'
}
foreach ($path in $extras.Keys) {
    $source = Join-Path $repo "source/ARTestDev/distribution/$($extras[$path])"
    Assert-Ordinary $source
    Copy-Item -LiteralPath $source -Destination (Join-Path $payload $path)
}
foreach ($name in 'msvcp140.dll','msvcp140_1.dll','msvcp140_2.dll','vcruntime140.dll','vcruntime140_1.dll') {
    $source = Join-Path $CrtRoot $name
    Assert-Ordinary $source
    if ((Get-Item -LiteralPath $source).VersionInfo.FileMajorPart -ne 14) { throw "Not a supported Microsoft CRT input: $source" }
    Copy-Item -LiteralPath $source -Destination (Join-Path $payload $name)
}
foreach ($binary in Get-OrdinaryFiles $payload | Where-Object { $_.Extension -in '.exe','.dll' }) {
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($binary.FullName))
    try {
        if ($reader.ReadUInt16() -ne 0x5a4d) { throw "Missing PE header: $($binary.FullName)" }
        $reader.BaseStream.Position = 0x3c
        $offset = $reader.ReadInt32()
        if ($offset -lt 64 -or $offset -gt $reader.BaseStream.Length - 6) { throw 'Invalid PE offset.' }
        $reader.BaseStream.Position = $offset
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) { throw "An x64 binary is required: $($binary.FullName)" }
    } finally { $reader.Dispose() }
}
# Only the just-generated, private staging descriptor is replaced; legacy packagers stay unchanged.
Remove-Item -LiteralPath $staging
$manifest | Add-Member schema 'artest.schema.authoring-sdk.v1'
$manifest | Add-Member kitVersion $kitVersionAuthority.kitVersion
$manifest.files = @(Get-OrdinaryFiles $payload | Sort-Object FullName | ForEach-Object {
    [ordered]@{ path = [IO.Path]::GetRelativePath($payload, $_.FullName).Replace('\','/'); sha256 = (Get-FileHash -LiteralPath $_.FullName).Hash.ToLowerInvariant() }
})
$manifest | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $payload 'artest-authoring-sdk.json') -Encoding utf8
$zip = Join-Path $output 'ARTestDevelopmentKit-0.5.0-evaluation-windows-x64.zip'
# ZipFile includes hidden template .gitignore files, unlike Compress-Archive.
[IO.Compression.ZipFile]::CreateFromDirectory($payload, $zip)
[ordered]@{
    head = (& git -C $repo rev-parse HEAD)
    version = $kitVersionAuthority
    payloadDescriptorSha256 = (Get-FileHash (Join-Path $payload 'artest-authoring-sdk.json')).Hash.ToLowerInvariant()
    archiveSha256 = (Get-FileHash $zip).Hash.ToLowerInvariant()
    inputs = @($Executable, (Join-Path (Split-Path $Executable) 'ARTestDevNative.exe'), (Join-Path $repo 'scripts/package-authoring-sdk.ps1'), (Join-Path $repo 'source/ARTestDev/StageDevelopment.ps1')) | ForEach-Object {
        [ordered]@{ path = [IO.Path]::GetFullPath($_); sha256 = (Get-FileHash -LiteralPath $_).Hash.ToLowerInvariant() }
    }
} | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $output 'package-evidence.json') -Encoding utf8
Write-Output "Authoring SDK: $payload"
