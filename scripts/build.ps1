<#
.SYNOPSIS
Builds HDR Toggle, runs the tests and creates the portable zip and the MSI in dist\.

.PARAMETER SkipMsi
Do not build the MSI. Without it, the .NET SDK is not needed.
#>
[CmdletBinding()]
param([switch]$SkipMsi)

$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot)

# A simple function using $args, so that options such as -S are passed on and not parsed here.
function Invoke-Tool {
    $command, $arguments = $args
    & $command @arguments
    if ($LASTEXITCODE -ne 0) { throw "$command failed with exit code $LASTEXITCODE" }
}

# Visual Studio comes with CMake, but does not add it to PATH.
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $cmake = & $vswhere -latest -products * -find '**\CMake\bin\cmake.exe' | Select-Object -First 1
    }
}
if (-not $cmake) { throw 'CMake was not found. Install Visual Studio with "Desktop development with C++".' }
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'

Invoke-Tool $cmake -S . -B build -A x64
Invoke-Tool $cmake --build build --config Release --parallel
Invoke-Tool $ctest --test-dir build -C Release --output-on-failure

$version = [regex]::Match((Get-Content CMakeLists.txt -Raw), 'VERSION (\d+\.\d+\.\d+) LANGUAGES').Groups[1].Value
if (-not $version) { throw 'No version number was found in CMakeLists.txt.' }

if (Test-Path dist) { Remove-Item dist -Recurse -Force }
$staging = 'build\portable'
if (Test-Path $staging) { Remove-Item $staging -Recurse -Force }
New-Item -ItemType Directory -Force dist, $staging | Out-Null

Copy-Item build\Release\HDRToggle.exe, installer\portable.txt $staging
Copy-Item LICENSE "$staging\LICENSE.txt"
Compress-Archive "$staging\*" "dist\HDRToggle-$version-portable.zip"

if (-not $SkipMsi) {
    Invoke-Tool dotnet tool restore
    Invoke-Tool dotnet wix extension add WixToolset.UI.wixext/5.0.2
    Invoke-Tool dotnet wix build installer\Package.wxs -arch x64 -ext WixToolset.UI.wixext `
        -d "Version=$version" -d 'BinDir=build\Release' -pdbtype none -o "dist\HDRToggle-$version-x64.msi"
    # ICE91 warns about per-machine installs, which this package does not offer.
    Invoke-Tool dotnet wix msi validate -sice ICE91 "dist\HDRToggle-$version-x64.msi"
}

Get-ChildItem dist | Get-FileHash -Algorithm SHA256 |
    ForEach-Object { "$($_.Hash.ToLower())  $(Split-Path $_.Path -Leaf)" } |
    Set-Content dist\SHA256SUMS.txt
Get-ChildItem dist | Select-Object Name, Length
