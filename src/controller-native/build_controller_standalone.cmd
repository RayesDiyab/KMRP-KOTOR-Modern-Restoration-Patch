@echo off
rem Builds the standalone controller module, build\controller-standalone\kmrp-controller.dll:
rem KMRP's controller support with its own files embedded, and nothing else of KMRP
rem (no interface scaling, no engine recipe, no memory or movie fixes). Packaged by
rem tools\build_controller_kpatch.py as "KOTOR 1 Native Controller Mod + Xbox HUD.kpatch".
rem
rem Then the same module for the European build 514081 (Allard's Russian translation 1.72,
rem KGMP and the Polish translation), build\controller-standalone-514081\kmrp-controller.dll,
rem from the sources with their game addresses translated through src\engine\514081-map.json
rem into build\src-514081 (tools\kmrp_514081.py). One source list, compiled twice (:module).
setlocal
call "%~dp0..\..\tools\find_vcvars.cmd" || exit /b 1
call "%VC%" x86 >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0..\.."
pwsh -NoProfile -ExecutionPolicy Bypass -File tools\prepare_sdl3.ps1
if errorlevel 1 goto :failed
if not exist build\controller-standalone mkdir build\controller-standalone
rem /Brepro on these too (2026-12-08), as on the module's own sources: without it each object
rem holds the time it was compiled. What made the module differ was the PDB's age (:module).
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-guiadapt.c /Fobuild\controller-standalone\kmrp-preload-gui.obj
if errorlevel 1 goto :failed
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-gameart.c /Fobuild\controller-standalone\kmrp-preload-texture.obj
if errorlevel 1 goto :failed
rem build_kmrp.ps1 names its Python in KMRP_PYTHON; vcvars may put another first on PATH.
if not defined KMRP_PYTHON set KMRP_PYTHON=python
"%KMRP_PYTHON%" tools\build_controller_assets.py
if errorlevel 1 goto :failed
"%KMRP_PYTHON%" tools\build_controller_kpatch.py --write-def build\controller-standalone\controller-exports.def
if errorlevel 1 goto :failed
rc /nologo /Ibuild\controller-standalone /fobuild\controller-standalone\controller-assets.res build\controller-standalone\controller-assets.rc
if errorlevel 1 goto :failed
rem The C helpers and the resources hold no game address, so both builds of the module link
rem the same objects.
set SOURCES=K1ControllerStandalone.cpp K1Xpress.cpp ^
  K1NativeJoystick.cpp K1ControllerBackend.cpp ^
  K1ControllerLayout.cpp K1Rumble.cpp K1ButtonRemap.cpp ^
  K1ControllerPreload.cpp ^
  K1XboxHud.cpp ^
  K1MovieWindow.cpp K1CursorConfinement.cpp ^
  K1StatusSummary.cpp K1PartyPortraits.cpp ^
  K1XboxControls.cpp K1InputDevice.cpp
call :module src\controller-native build\controller-standalone
if errorlevel 1 goto :failed
rem Build 514081. The translated copies sit two folders under the project, like
rem src\controller-native, so their includes of ..\..\macos\tools still find those files.
"%KMRP_PYTHON%" tools\kmrp_514081.py --sources build\src-514081
if errorlevel 1 goto :failed
call :module build\src-514081 build\controller-standalone-514081 /DKMRP_BUILD_514081
if errorlevel 1 goto :failed
popd
exit /b 0

:failed
set RESULT=%errorlevel%
popd
exit /b %RESULT%

rem :module SOURCE_FOLDER OUTPUT_FOLDER [DEFINE]: the module from the sources in SOURCE_FOLDER,
rem into OUTPUT_FOLDER\kmrp-controller.dll with its PDB and map.
rem Debug information (audit F-06, 2026-12-05): /Z7 puts it in each object, and the link
rem writes a PDB beside the DLL. /OPT:REF /OPT:ICF keep what the link did without /DEBUG,
rem and /PDBALTPATH records the PDB's name alone, not this folder, so /Brepro still gives
rem the same bytes on any machine. The PDB and the map are what a crash record's
rem minidump is read with (docs/crash-record.md).
rem /MP compiles the sources on every core at once (2026-10-27); each source compiles
rem the same as alone and /Brepro keeps the output byte for byte the same.
rem The old PDB is deleted first (2026-12-08): the link updates a PDB it finds instead of
rem writing a new one, raising its age every build, and the age is part of the module's
rem debug identity, so no two builds were the same bytes. A new PDB has age 1 every time.
:module
if not exist %2 mkdir %2
if exist %~2\kmrp-controller.pdb del %~2\kmrp-controller.pdb
set FILES=
for %%f in (%SOURCES%) do call set "FILES=%%FILES%% %~1\%%f"
cl /nologo /Z7 /MP /Brepro /std:c++17 /O2 /fp:strict /EHsc /MT /LD /DKMRP_CONTROLLER_STANDALONE %3 ^
  /Ibuild\controller-standalone /I%~1 /Ibuild\deps\SDL3-3.4.22\include ^
  %FILES% ^
  macos\tools\kmrp-glyphs.c ^
  build\controller-standalone\kmrp-preload-gui.obj build\controller-standalone\kmrp-preload-texture.obj ^
  build\controller-standalone\controller-assets.res ^
  /Fo%~2\ /Fe%~2\kmrp-controller.dll ^
  /link /Brepro /DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%%_PDB%% user32.lib gdi32.lib bcrypt.lib ^
  /DEF:build\controller-standalone\controller-exports.def /INCREMENTAL:NO ^
  /MAP:%~2\kmrp-controller.map
exit /b %errorlevel%
