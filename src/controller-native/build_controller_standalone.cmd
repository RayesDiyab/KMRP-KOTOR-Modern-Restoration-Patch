@echo off
rem Builds the standalone controller module, build\controller-standalone\kmrp-controller.dll:
rem KMRP's controller support with its own files embedded, and nothing else of KMRP
rem (no interface scaling, no engine recipe, no memory or movie fixes). Packaged by
rem tools\build_controller_kpatch.py as "KOTOR 1 Native Controller Mod + Xbox HUD.kpatch".
setlocal
call "%~dp0..\..\tools\find_vcvars.cmd" || exit /b 1
call "%VC%" x86 >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0..\.."
pwsh -NoProfile -ExecutionPolicy Bypass -File tools\prepare_sdl3.ps1
if errorlevel 1 exit /b %errorlevel%
if not exist build\controller-standalone mkdir build\controller-standalone
cl /nologo /Z7 /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-guiadapt.c /Fobuild\controller-standalone\kmrp-preload-gui.obj
if errorlevel 1 exit /b %errorlevel%
cl /nologo /Z7 /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-gameart.c /Fobuild\controller-standalone\kmrp-preload-texture.obj
if errorlevel 1 exit /b %errorlevel%
rem build_kmrp.ps1 names its Python in KMRP_PYTHON; vcvars may put another first on PATH.
if not defined KMRP_PYTHON set KMRP_PYTHON=python
"%KMRP_PYTHON%" tools\build_controller_assets.py
if errorlevel 1 exit /b %errorlevel%
"%KMRP_PYTHON%" tools\build_controller_kpatch.py --write-def build\controller-standalone\controller-exports.def
if errorlevel 1 exit /b %errorlevel%
rc /nologo /Ibuild\controller-standalone /fobuild\controller-standalone\controller-assets.res build\controller-standalone\controller-assets.rc
if errorlevel 1 exit /b %errorlevel%
rem Debug information (audit F-06, 2026-12-05): /Z7 puts it in each object, and the link
rem writes a PDB beside the DLL. /OPT:REF /OPT:ICF keep what the link did without /DEBUG,
rem and /PDBALTPATH records the PDB's name alone, not this folder, so /Brepro still gives
rem the same bytes on any machine. The PDB and the map are what a crash record's
rem minidump is read with (docs/crash-record.md).
rem /MP compiles the sources on every core at once (2026-10-27); each source compiles
rem the same as alone and /Brepro keeps the output byte for byte the same.
cl /nologo /Z7 /MP /Brepro /std:c++17 /O2 /fp:strict /EHsc /MT /LD /DKMRP_CONTROLLER_STANDALONE ^
  /Ibuild\controller-standalone /Isrc\controller-native /Ibuild\deps\SDL3-3.4.16\include ^
  src\controller-native\K1ControllerStandalone.cpp src\controller-native\K1Xpress.cpp ^
  src\controller-native\K1NativeJoystick.cpp src\controller-native\K1ControllerBackend.cpp ^
  src\controller-native\K1ControllerLayout.cpp src\controller-native\K1Rumble.cpp src\controller-native\K1ButtonRemap.cpp ^
  src\controller-native\K1ControllerPreload.cpp ^
  src\controller-native\K1XboxHud.cpp ^
  src\controller-native\K1MovieWindow.cpp src\controller-native\K1CursorConfinement.cpp ^
  src\controller-native\K1StatusSummary.cpp src\controller-native\K1PartyPortraits.cpp ^
  src\controller-native\K1XboxControls.cpp src\controller-native\K1InputDevice.cpp ^
  macos\tools\kmrp-glyphs.c ^
  build\controller-standalone\kmrp-preload-gui.obj build\controller-standalone\kmrp-preload-texture.obj ^
  build\controller-standalone\controller-assets.res ^
  /Fobuild\controller-standalone\ /Febuild\controller-standalone\kmrp-controller.dll ^
  /link /Brepro /DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%%_PDB%% user32.lib gdi32.lib bcrypt.lib ^
  /DEF:build\controller-standalone\controller-exports.def /INCREMENTAL:NO ^
  /MAP:build\controller-standalone\kmrp-controller.map
set RESULT=%errorlevel%
popd
exit /b %RESULT%
