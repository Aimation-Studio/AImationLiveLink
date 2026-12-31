#Requires -Version 7.0
[CmdletBinding()]
param(
    [string] $Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [string] $Output = (Join-Path $PSScriptRoot '..\Saved\Packages'),
    [switch] $IncludeLegacyContent
)

$ErrorActionPreference = 'Stop'
$plugin = 'AImationStudioConnector'
$descriptor = (Resolve-Path "$PSScriptRoot\..\Plugins\$plugin\$plugin.uplugin").Path
$version = (Get-Content -LiteralPath $descriptor -Raw | ConvertFrom-Json).VersionName
$uat = (Resolve-Path "$Engine\Build\BatchFiles\RunUAT.bat").Path
$build = Get-Content -LiteralPath "$Engine\Build\Build.version" -Raw | ConvertFrom-Json
if ($build.MajorVersion -ne 5 -or $build.MinorVersion -ne 9) {
    throw 'Select the Engine directory of an Unreal Engine 5.9 installation.'
}

$directory = (New-Item -ItemType Directory -Force -Path $Output).FullName
$suffix = if ($IncludeLegacyContent) { 'Full' } else { 'Core' }
$archive = Join-Path $directory "$plugin-$version-UE5.9-Win64-$suffix.zip"
if (Test-Path -LiteralPath $archive) {
    throw "Package already exists at $archive. Use another output directory."
}

# BuildPlugin owns its target directory. Give it a new location on every run.
$work = New-Item -ItemType Directory -Path (Join-Path $directory ([guid]::NewGuid().ToString('N')))
$package = Join-Path $work.FullName 'Package'
$stage = Join-Path $work.FullName 'Archive'
try {
    & $uat BuildPlugin "-Plugin=$descriptor" "-Package=$package" -TargetPlatforms=Win64 -NoP4 -StrictIncludes
    if ($LASTEXITCODE -ne 0) { throw "BuildPlugin failed with code $LASTEXITCODE." }

    $destination = New-Item -ItemType Directory -Path (Join-Path $stage $plugin)
    $parts = @('Binaries', 'Resources', 'Source', "$plugin.uplugin")
    if ($IncludeLegacyContent) { $parts += 'Content' }
    foreach ($part in $parts) {
        Copy-Item -LiteralPath (Join-Path $package $part) -Destination $destination.FullName -Recurse
    }

    $win64 = Join-Path $destination.FullName 'Binaries\Win64'
    $modules = Get-Content -LiteralPath "$win64\UnrealEditor.modules" -Raw | ConvertFrom-Json
    if (!(Test-Path -LiteralPath (Join-Path $win64 $modules.Modules.$plugin) -PathType Leaf)) {
        throw 'Missing Unreal Editor module binary.'
    }
    $zip = Join-Path $work.FullName 'Plugin.zip'
    [System.IO.Compression.ZipFile]::CreateFromDirectory($stage, $zip)
    Move-Item -LiteralPath $zip -Destination $archive
    Get-FileHash -LiteralPath $archive -Algorithm SHA256
}
finally {
    $resolved = (Resolve-Path -LiteralPath $work.FullName).Path
    if ((Split-Path -Parent $resolved) -eq $directory -and (Split-Path -Leaf $resolved) -match '^[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
