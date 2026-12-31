@echo off
if not exist "%~dp0bin\GE90Viewer.exe" powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1"
start "" "%~dp0bin\GE90Viewer.exe"
