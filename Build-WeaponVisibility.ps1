$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$tools = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$tools) { throw 'MSVC x64 Build Tools were not found.' }
$setup = Join-Path $tools 'VC\Auxiliary\Build\vcvars64.bat'
$source = Join-Path $PSScriptRoot 'WeaponVisibility.cpp'
$buildDir = Join-Path $PSScriptRoot 'builds'
[void][IO.Directory]::CreateDirectory($buildDir)
$output = Join-Path $buildDir 'FoxGlass.dll'
$stage = Join-Path ([IO.Path]::GetTempPath()) ('mgsv-visibility-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($stage)
$batch = Join-Path $stage 'compile.cmd'
Copy-Item -LiteralPath $source -Destination $stage
[IO.File]::WriteAllText($batch, @"
@echo off
call "$setup"
if errorlevel 1 exit /b 1
cd /d "%~dp0"
cl /nologo /std:c++17 /W4 /WX /EHsc /O2 /MT /LD WeaponVisibility.cpp /link /OUT:FoxGlass.dll user32.lib Xinput9_1_0.lib
if errorlevel 1 exit /b 1
dumpbin /headers FoxGlass.dll > headers.txt
"@)
& cmd.exe /d /c $batch
if ($LASTEXITCODE -ne 0) { throw "Build failed. Staging directory: $stage" }
$headers = Get-Content -LiteralPath (Join-Path $stage 'headers.txt') -Raw
if ($headers -notmatch '8664 machine \(x64\)' -or $headers -notmatch 'File Type: DLL') {
    throw 'Expected an x64 DLL.'
}
[IO.File]::Copy((Join-Path $stage 'FoxGlass.dll'), $output, $true)
Get-Item -LiteralPath $output
