# Builds the C++ test (tests/core_test.cpp) with Visual Studio and runs it in the logged-in desktop session, where
# Windows' HEIF/HEVC extensions from the Store work as they do for a game.  core_test.ps1 -Root <repo folder>
param([string]$Root = (Resolve-Path "$PSScriptRoot\..\..").Path, [string]$Work = "$env:TEMP\gmimageformats\ct",
      [string]$Tools = $(if ($env:BUILD_TOOLS) { $env:BUILD_TOOLS } else { "C:\SDKs\tools" }))
$ErrorActionPreference = 'Continue'
$env:PATH = "$Tools\cmake-4.5.1-windows-x86_64\bin;$env:PATH"
cmake -S "$Root\tests" -B $Work -G "Visual Studio 17 2022" -A x64 2>&1 | Select-Object -Last 2
cmake --build $Work --config Release --target core_test -- /m /v:m 2>&1 | Select-String -Pattern 'error [A-Z]+[0-9]|-> |FAILED'
$exe = "$Work\Release\core_test.exe"; $log = "$Work\core_test.log"; $done = "$Work\done.txt"
if (-not (Test-Path $exe)) { 'NO core_test.exe'; exit 1 }
Remove-Item $log, $done -ErrorAction SilentlyContinue
$cmd = "$Work\run.cmd"
Set-Content -Path $cmd -Encoding ascii -Value "@echo off`r`n`"$exe`" `"$Root\source\GMImageFormats_gml\datafiles\gmif_tests`" > `"$log`" 2>&1`r`necho done> `"$done`""
schtasks /Create /TN gmx_gmimageformats_ct /TR "`"$cmd`"" /SC ONCE /ST 00:00 /RU $env:USERNAME /IT /F | Out-Null
schtasks /Run /TN gmx_gmimageformats_ct | Out-Null
$t0 = Get-Date
while (-not (Test-Path $done) -and ((Get-Date) - $t0).TotalSeconds -lt 600) { Start-Sleep 2 }
schtasks /Delete /TN gmx_gmimageformats_ct /F | Out-Null
if (Test-Path $log) { Get-Content $log } else { 'TIMEOUT' }
