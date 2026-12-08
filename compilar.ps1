# Compila o RichSong para Windows e gera o instalador.
# Requisitos: Visual Studio 2022 (C++), Qt 6.5+ para MSVC (ex.: C:\Qt\6.8.0\msvc2022_64), CMake e Inno Setup 6.
# Uso (no "x64 Native Tools Command Prompt" ou PowerShell do VS):  .\compilar.ps1 -Qt C:\Qt\6.8.0\msvc2022_64
param([Parameter(Mandatory=$true)][string]$Qt)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="$Qt"
cmake --build build --config Release
Remove-Item build\deploy -Recurse -Force -ErrorAction SilentlyContinue
New-Item build\deploy -ItemType Directory | Out-Null
Copy-Item build\Release\RichSong.exe build\deploy\
& "$Qt\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw --no-svg build\deploy\RichSong.exe
$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (Test-Path $iscc) { & $iscc instalador.iss; Write-Host "Instalador: dist\RichSong-Instalador.exe" }
else { Write-Host "Inno Setup não encontrado: o programa está em build\deploy (copie a pasta inteira)." }
