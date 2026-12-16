#Requires -Version 5.1
<#
.SYNOPSIS
    Package SkyFireDBEditor into a portable folder, zip, and single-file SFX exe.

.DESCRIPTION
    Stages a trimmed Qt deployment (no translations, no unused plugins), optionally
    bundles Spell.csv, then produces:
      - dist/SkyFireDBEditor-<version>-win64/   (portable folder)
      - dist/SkyFireDBEditor-<version>-win64.zip
      - dist/SkyFireDBEditor-<version>-win64-portable.exe  (7-Zip SFX, if 7-Zip is installed)

    The portable exe extracts to %LOCALAPPDATA%\SkyFireDBEditor and launches the editor.
    Re-running the portable exe refreshes that folder (useful for updates).

.PARAMETER BuildDir
    CMake build directory (default: repo-root/build-skyfire-db-editor).

.PARAMETER Config
    CMake configuration (default: Release).

.PARAMETER Version
    Version string for output filenames. Defaults to SkyFireDBEditor project version from CMakeLists.txt.

.PARAMETER IncludeSpellCsv
    Copy Spell.csv into the package when present in the build output or repo dbc_export/.
#>
[CmdletBinding()]
param(
    [string] $BuildDir = "",
    [ValidateSet("Release", "Debug")]
    [string] $Config = "Release",
    [string] $Version = "",
    [switch] $IncludeSpellCsv
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-RepoRoot
{
    $scriptDir = Split-Path -Parent $PSCommandPath
    return (Resolve-Path (Join-Path $scriptDir "..")).Path
}

function Read-ProjectVersion
{
    param([string] $CmakeListsPath)

    $content = Get-Content -LiteralPath $CmakeListsPath -Raw
    if ($content -match 'project\s*\(\s*SkyFireDBEditor\s+VERSION\s+([0-9.]+)')
    {
        return $Matches[1]
    }

    throw "Could not read SkyFireDBEditor VERSION from $CmakeListsPath"
}

function Find-WinDeployQt
{
    param([string] $QtPrefixPath)

    $candidates = @()
    if ($QtPrefixPath)
    {
        $candidates += Join-Path $QtPrefixPath "bin\windeployqt.exe"
    }

    if ($env:CMAKE_PREFIX_PATH)
    {
        foreach ($prefix in ($env:CMAKE_PREFIX_PATH -split ';'))
        {
            if ($prefix)
            {
                $candidates += Join-Path $prefix.Trim() "bin\windeployqt.exe"
            }
        }
    }

    foreach ($path in $candidates)
    {
        if ($path -and (Test-Path -LiteralPath $path))
        {
            return (Resolve-Path -LiteralPath $path).Path
        }
    }

    $fromPath = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
    if ($fromPath)
    {
        return $fromPath.Source
    }

    return $null
}

function Find-SevenZip
{
    $candidates = @(
        "${env:ProgramFiles}\7-Zip\7z.exe",
        "${env:ProgramFiles(x86)}\7-Zip\7z.exe"
    )

    foreach ($path in $candidates)
    {
        if (Test-Path -LiteralPath $path)
        {
            $dir = Split-Path -Parent $path
            $sfxCandidates = @(
                (Join-Path $dir "7zSD.sfx"),
                (Join-Path $PSScriptRoot "7zSD.sfx"),
                (Join-Path (Split-Path -Parent $PSScriptRoot) "tools\7zSD.sfx")
            )
            $sfx = $sfxCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
            return @{
                SevenZip = (Resolve-Path -LiteralPath $path).Path
                SfxModule = if ($sfx) { (Resolve-Path -LiteralPath $sfx).Path } else { $null }
            }
        }
    }

    return $null
}

function Remove-IfExists
{
    param([string] $Path)

    if (Test-Path -LiteralPath $Path)
    {
        Remove-Item -LiteralPath $Path -Recurse -Force
    }
}

function Remove-StagingExtras
{
    param([string] $StageDir)

    $removePaths = @(
        "generic",
        "networkinformation",
        "tls",
        "iconengines",
        "translations",
        "opengl32sw.dll",
        "dxcompiler.dll",
        "dxil.dll",
        "D3Dcompiler_47.dll",
        "Qt6Network.dll",
        "Qt6Svg.dll"
    )

    foreach ($relative in $removePaths)
    {
        Remove-IfExists (Join-Path $StageDir $relative)
    }
}

function Copy-SpellCsvIfRequested
{
    param(
        [string] $StageDir,
        [string] $BuildOutputDir,
        [string] $RepoRoot,
        [bool] $Requested
    )

    if (-not $Requested)
    {
        return $false
    }

    $destDir = Join-Path $StageDir "dbc_export"
    New-Item -ItemType Directory -Path $destDir -Force | Out-Null

    $candidates = @(
        (Join-Path $BuildOutputDir "dbc_export\Spell.csv"),
        (Join-Path $RepoRoot "dbc_export\Spell.csv")
    )

    foreach ($source in $candidates)
    {
        if (Test-Path -LiteralPath $source)
        {
            Copy-Item -LiteralPath $source -Destination (Join-Path $destDir "Spell.csv") -Force
            return $true
        }
    }

    Write-Warning "Spell.csv requested but not found in build output or repo dbc_export/."
    return $false
}

function New-PortableSfx
{
    param(
        [string] $StageDir,
        [string] $ArchivePath,
        [string] $PortableExePath,
        [hashtable] $SevenZip
    )

    if (-not $SevenZip.SfxModule -or -not (Test-Path -LiteralPath $SevenZip.SfxModule))
    {
        throw "7-Zip SFX module (7zSD.sfx) not found. Install 7-Zip Extra or place 7zSD.sfx next to package-portable.ps1."
    }

    Remove-IfExists $ArchivePath

    Push-Location $StageDir
    try
    {
        & $SevenZip.SevenZip a -t7z -mx=9 $ArchivePath * | Out-Null
        if ($LASTEXITCODE -ne 0)
        {
            throw "7z archive creation failed with exit code $LASTEXITCODE"
        }
    }
    finally
    {
        Pop-Location
    }

    $configPath = Join-Path $env:TEMP "skyfire-db-editor-sfx-config.txt"
    @"
;!@Install@!UTF-8!
Title="SkyFire DB Editor"
BeginPrompt="Extract SkyFire DB Editor?"
ExtractPath="{%%LOCALAPPDATA}\SkyFireDBEditor"
GUIMode="2"
RunProgram="SkyFireDBEditor.exe"
;!@InstallEnd@!
"@ | Set-Content -LiteralPath $configPath -Encoding UTF8

    Remove-IfExists $PortableExePath

    cmd /c "copy /b `"$($SevenZip.SfxModule)`" + `"$configPath`" + `"$ArchivePath`" `"$PortableExePath`" >nul"
    if ($LASTEXITCODE -ne 0)
    {
        throw "SFX assembly failed with exit code $LASTEXITCODE"
    }
}

function New-DotNetPortableExe
{
    param(
        [string] $ZipPath,
        [string] $PortableExePath,
        [string] $WorkDir
    )

    $stubDir = Join-Path $WorkDir "portable-stub"
    Remove-IfExists $stubDir
    New-Item -ItemType Directory -Path $stubDir -Force | Out-Null

    $csproj = Join-Path $stubDir "PortableStub.csproj"
    $program = Join-Path $stubDir "Program.cs"
    $marker = "SKYFIRE_DB_EDITOR_ZIP_PAYLOAD_V1"

    @"
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>WinExe</OutputType>
    <TargetFramework>net8.0-windows</TargetFramework>
    <UseWindowsForms>true</UseWindowsForms>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
    <PublishSingleFile>true</PublishSingleFile>
    <SelfContained>true</SelfContained>
    <PublishTrimmed>true</PublishTrimmed>
    <IncludeNativeLibrariesForSelfExtract>true</IncludeNativeLibrariesForSelfExtract>
    <AssemblyName>SkyFireDBEditor-portable-stub</AssemblyName>
  </PropertyGroup>
</Project>
"@ | Set-Content -LiteralPath $csproj -Encoding UTF8

    @"
using System.Diagnostics;
using System.IO.Compression;
using System.Text;

const string Marker = "$marker";
const string AppExeName = "SkyFireDBEditor.exe";

var targetDir = Path.Combine(
    Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
    "SkyFireDBEditor");

try
{
    var selfPath = Environment.ProcessPath
        ?? throw new InvalidOperationException("Could not resolve portable exe path.");
    var zipBytes = ExtractTrailingZip(selfPath, Marker);
    Directory.CreateDirectory(targetDir);

    using (var zipStream = new MemoryStream(zipBytes, writable: false))
    using (var archive = new ZipArchive(zipStream, ZipArchiveMode.Read))
    {
        foreach (var entry in archive.Entries)
        {
            var relative = entry.FullName.Replace('\\', '/');
            var slash = relative.IndexOf('/');
            if (slash >= 0)
                relative = relative[(slash + 1)..];
            if (string.IsNullOrWhiteSpace(relative))
                continue;

            var destination = Path.GetFullPath(Path.Combine(targetDir, relative.Replace('/', Path.DirectorySeparatorChar)));
            if (!destination.StartsWith(Path.GetFullPath(targetDir), StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException("Invalid zip entry path: " + entry.FullName);

            if (entry.FullName.EndsWith('/') || entry.Name.Length == 0)
            {
                Directory.CreateDirectory(destination);
                continue;
            }

            var parent = Path.GetDirectoryName(destination);
            if (!string.IsNullOrEmpty(parent))
                Directory.CreateDirectory(parent);

            entry.ExtractToFile(destination, overwrite: true);
        }
    }

    var appPath = Path.Combine(targetDir, AppExeName);
    if (!File.Exists(appPath))
        throw new FileNotFoundException("Extracted package is missing " + AppExeName, appPath);

    Process.Start(new ProcessStartInfo
    {
        FileName = appPath,
        WorkingDirectory = targetDir,
        UseShellExecute = true
    });
}
catch (Exception ex)
{
    MessageBox.Show(
        "Failed to start SkyFire DB Editor:" + Environment.NewLine + Environment.NewLine + ex.Message,
        "SkyFire DB Editor",
        MessageBoxButtons.OK,
        MessageBoxIcon.Error);
    Environment.Exit(1);
}

static byte[] ExtractTrailingZip(string selfPath, string marker)
{
    var markerBytes = Encoding.ASCII.GetBytes(marker);
    var fileBytes = File.ReadAllBytes(selfPath);
    for (var i = fileBytes.Length - markerBytes.Length; i >= 0; --i)
    {
        var match = true;
        for (var j = 0; j < markerBytes.Length; ++j)
        {
            if (fileBytes[i + j] != markerBytes[j])
            {
                match = false;
                break;
            }
        }
        if (!match)
            continue;

        var offset = i + markerBytes.Length;
        var length = fileBytes.Length - offset;
        if (length < 4)
            throw new InvalidOperationException("Portable payload is truncated.");
        var payload = new byte[length];
        Buffer.BlockCopy(fileBytes, offset, payload, 0, length);
        return payload;
    }

    throw new InvalidOperationException("Portable payload marker was not found.");
}
"@ | Set-Content -LiteralPath $program -Encoding UTF8

    $publishDir = Join-Path $stubDir "publish"
    & dotnet publish $csproj -c Release -r win-x64 --self-contained true -p:PublishTrimmed=true -o $publishDir | Out-Host
    if ($LASTEXITCODE -ne 0)
    {
        throw "dotnet publish of portable stub failed with exit code $LASTEXITCODE"
    }

    $stubExe = Join-Path $publishDir "SkyFireDBEditor-portable-stub.exe"
    if (-not (Test-Path -LiteralPath $stubExe))
    {
        throw "Portable stub exe was not produced: $stubExe"
    }

    $markerFile = Join-Path $WorkDir "portable-marker.bin"
    [System.IO.File]::WriteAllBytes($markerFile, [System.Text.Encoding]::ASCII.GetBytes($marker))

    Remove-IfExists $PortableExePath
    cmd /c "copy /b `"$stubExe`" + `"$markerFile`" + `"$ZipPath`" `"$PortableExePath`" >nul"
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $PortableExePath))
    {
        throw "Portable exe assembly failed with exit code $LASTEXITCODE"
    }
}

$repoRoot = Resolve-RepoRoot
if (-not $BuildDir)
{
    $BuildDir = Join-Path $repoRoot "build-skyfire-db-editor"
}

$buildDirPath = Resolve-Path -LiteralPath $BuildDir
$buildOutputDir = Join-Path $buildDirPath $Config
$exePath = Join-Path $buildOutputDir "SkyFireDBEditor.exe"

if (-not (Test-Path -LiteralPath $exePath))
{
    throw "Build output not found: $exePath`nRun cmake --build $BuildDir --config $Config first."
}

$cmakeListsPath = Join-Path $repoRoot "contrib\SkyFireDBEditor\CMakeLists.txt"
if (-not $Version)
{
    $Version = Read-ProjectVersion -CmakeListsPath $cmakeListsPath
}

$distDir = Join-Path $buildDirPath "dist"
$stageName = "SkyFireDBEditor-$Version-win64"
$stageDir = Join-Path $distDir $stageName
$zipPath = Join-Path $distDir "$stageName.zip"
$portableExePath = Join-Path $distDir "$stageName-portable.exe"

Remove-IfExists $stageDir
New-Item -ItemType Directory -Path $stageDir -Force | Out-Null

Copy-Item -LiteralPath $exePath -Destination (Join-Path $stageDir "SkyFireDBEditor.exe") -Force

$mysqlDll = Join-Path $buildOutputDir "libmysql.dll"
if (Test-Path -LiteralPath $mysqlDll)
{
    Copy-Item -LiteralPath $mysqlDll -Destination $stageDir -Force
}
else
{
    Write-Warning "libmysql.dll not found next to the built executable."
}

$mysqlPluginDir = Join-Path $buildOutputDir "plugin"
if (Test-Path -LiteralPath $mysqlPluginDir)
{
    Copy-Item -LiteralPath $mysqlPluginDir -Destination $stageDir -Recurse -Force
}
else
{
    Write-Warning "MySQL client plugin folder not found next to the built executable (mysql_native_password logins will fail)."
}

$qtPrefix = $null
$cachePath = Join-Path $buildDirPath "CMakeCache.txt"
if (Test-Path -LiteralPath $cachePath)
{
    $cache = Get-Content -LiteralPath $cachePath -Raw
    if ($cache -match 'CMAKE_PREFIX_PATH:.*?=(.+)')
    {
        $qtPrefix = ($Matches[1].Trim() -split ';' | Where-Object { $_ } | Select-Object -First 1)
    }
}

$winDeployQt = Find-WinDeployQt -QtPrefixPath $qtPrefix
if (-not $winDeployQt)
{
    throw "windeployqt.exe not found. Set CMAKE_PREFIX_PATH to your Qt install or add windeployqt to PATH."
}

Push-Location $stageDir
try
{
    & $winDeployQt `
        --no-translations `
        --no-opengl-sw `
        --no-system-d3d-compiler `
        --no-compiler-runtime `
        SkyFireDBEditor.exe | Out-Null

    if ($LASTEXITCODE -ne 0)
    {
        throw "windeployqt failed with exit code $LASTEXITCODE"
    }
}
finally
{
    Pop-Location
}

Remove-StagingExtras -StageDir $stageDir
$spellBundled = Copy-SpellCsvIfRequested `
    -StageDir $stageDir `
    -BuildOutputDir $buildOutputDir `
    -RepoRoot $repoRoot `
    -Requested:$IncludeSpellCsv.IsPresent

Remove-IfExists $zipPath
Compress-Archive -LiteralPath $stageDir -DestinationPath $zipPath -Force

$sevenZip = Find-SevenZip
$portableBuilt = $false
if ($sevenZip -and $sevenZip.SfxModule)
{
    $archivePath = Join-Path $distDir "$stageName.7z"
    try
    {
        New-PortableSfx `
            -StageDir $stageDir `
            -ArchivePath $archivePath `
            -PortableExePath $portableExePath `
            -SevenZip $sevenZip

        $portableBuilt = $true
        Write-Host ""
        Write-Host "Portable exe: $portableExePath"
    }
    catch
    {
        Write-Warning "7-Zip SFX portable .exe skipped: $_"
    }
    finally
    {
        Remove-IfExists $archivePath
    }
}
elseif ($sevenZip)
{
    Write-Warning "7-Zip found but 7zSD.sfx is missing; trying .NET portable stub instead."
}
else
{
    Write-Warning "7-Zip not found; trying .NET portable stub instead."
}

if (-not $portableBuilt)
{
    try
    {
        New-DotNetPortableExe `
            -ZipPath $zipPath `
            -PortableExePath $portableExePath `
            -WorkDir $distDir

        Write-Host ""
        Write-Host "Portable exe: $portableExePath"
    }
    catch
    {
        Write-Warning "Portable .exe skipped: $_"
    }
}

Write-Host ""
Write-Host "Packaged SkyFireDBEditor $Version"
Write-Host "  Folder: $stageDir"
Write-Host "  Zip:    $zipPath"
if ($spellBundled)
{
    Write-Host "  Spell.csv: included"
}
else
{
    Write-Host "  Spell.csv: not included (pass -IncludeSpellCsv to bundle)"
}
