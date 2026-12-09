@echo off
setlocal
call "%~dp0..\..\tools\find_vcvars.cmd" || exit /b 1
call "%VC%" x86 >nul
if errorlevel 1 exit /b %errorlevel%
cd /d "%~dp0..\.."
cl /nologo /EHsc /MT /I"src\controller-native" /I"build\deps\SDL3-3.4.22\include" testing\controller\Test-SdlBackend.cpp user32.lib /Fo"build\deps\Test-SdlBackend.obj" /Fe"build\deps\Test-SdlBackend.exe"
if errorlevel 1 exit /b %errorlevel%
build\deps\Test-SdlBackend.exe
exit /b %errorlevel%
