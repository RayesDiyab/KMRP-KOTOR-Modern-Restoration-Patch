@echo off
rem Sets VC to the vcvarsall.bat that KMRP's native builds and tests use, in this order:
rem   1. KMRP_VCVARS, when it is set and the file is there;
rem   2. the maintainer's Build Tools, at the path every script named on its own until
rem      2026-12-05, when it is there, so the builds made here do not change;
rem   3. the newest Visual Studio that has the x86/x64 C++ tools, as vswhere finds it.
rem The one place that knows this (audit F-07): the build scripts call it, and
rem tools/vcvars.py and tools/build_linux_installer.ps1 run it with "print", which also
rem prints the path. Exits 1, with VC empty, when there is none.
set "VC="
if defined KMRP_VCVARS if exist "%KMRP_VCVARS%" set "VC=%KMRP_VCVARS%"
if not defined VC if exist "E:\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" set "VC=E:\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
if defined VC goto found
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto none
for /f "usebackq delims=" %%p in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find VC\Auxiliary\Build\vcvarsall.bat`) do set "VC=%%p"
if defined VC goto found
:none
echo No vcvarsall.bat found: set KMRP_VCVARS to it, or install the Visual Studio C++ build tools. 1>&2
exit /b 1
:found
if /i "%~1"=="print" echo %VC%
exit /b 0
