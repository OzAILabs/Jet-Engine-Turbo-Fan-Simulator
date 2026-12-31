# Builds TurbofanRT. Needs the Visual Studio 2022 C++ tools and the Windows SDK; nothing is downloaded.
param([switch]$ShadersOnly)
$ErrorActionPreference = "Stop"; $root = $PSScriptRoot; New-Item -ItemType Directory -Force "$root\bin", "$root\build" | Out-Null
$kit = "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.0.26100.0\x64\dxc.exe"
$hi = (Get-ChildItem "$root\shaders\*.hlsli" | Measure-Object LastWriteTime -Maximum).Maximum
$jobs = Get-ChildItem "$root\shaders\*.hlsl" | Where-Object { $o = "$root\bin\$($_.BaseName).cso"; -not (Test-Path $o) -or (Get-Item $o).LastWriteTime -lt $_.LastWriteTime -or (Get-Item $o).LastWriteTime -lt $hi } | ForEach-Object { $o = "$root\bin\$($_.BaseName).cso"; $p = Start-Process $kit "-nologo -T cs_6_6 -E main -HV 2021 -O3 -Fo `"$o`" `"$($_.FullName)`"" -NoNewWindow -PassThru; $null = $p.Handle; $p }
$jobs | ForEach-Object { $_.WaitForExit(); if ($_.ExitCode) { throw "shader failed" } }
$exe = "$root\bin\TurbofanRT.exe"; $new = (Get-ChildItem "$root\src\*", "$root\build.ps1" | Measure-Object LastWriteTime -Maximum).Maximum
if ($ShadersOnly -or ((Test-Path $exe) -and (Test-Path "$root\bin\GE90Viewer.exe") -and (Get-Item $exe).LastWriteTime -gt $new)) { return } # program unchanged
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Visual Studio 2022 C++ build tools not found" }
# Only what changed is compiled again; a changed header means everything that could use it.
$hdr = (Get-ChildItem "$root\src\*.h", "$root\src\*.inl", "$root\build.ps1" | Measure-Object LastWriteTime -Maximum).Maximum
$src = (Get-ChildItem "$root\src\*.cpp" | Where-Object { $o = "$root\build\$($_.BaseName).obj"; -not (Test-Path $o) -or (Get-Item $o).LastWriteTime -lt $_.LastWriteTime -or (Get-Item $o).LastWriteTime -lt $hdr } | ForEach-Object { "`"$($_.FullName)`"" }) -join " "
$comp = if ($src) { "cl /nologo /c /std:c++20 /O2 /MP /EHsc /fp:fast /arch:AVX2 /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4018 /wd4838 /utf-8 /MT /Z7 $src && " } else { "" }
$objs = (Get-ChildItem "$root\src\*.cpp" | ForEach-Object { "$($_.BaseName).obj" }) -join " "
$cmd = "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>&1 && cd /d `"$root\build`" && $comp link /nologo /DEBUG:FULL /INCREMENTAL:NO /PDBALTPATH:%_PDB% /OPT:REF /OPT:ICF /OUT:`"$root\bin\TurbofanRT.exe`" $objs d3d12.lib dxgi.lib d3d11.lib d2d1.lib dwrite.lib user32.lib gdi32.lib ole32.lib windowscodecs.lib shell32.lib"
cmd /c $cmd; if ($LASTEXITCODE) { throw "build failed" }
# A copy that opens without a console window, for double-clicking.
Copy-Item "$root\bin\TurbofanRT.exe" "$root\bin\GE90Viewer.exe" -Force
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>&1 && editbin /nologo /subsystem:windows `"$root\bin\GE90Viewer.exe`""; if ($LASTEXITCODE) { throw "editbin failed" }
