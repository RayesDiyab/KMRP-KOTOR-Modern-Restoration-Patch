@echo off
rem Builds the standalone module, build\native-runtime\kmrp-native.dll: KMRP's core,
rem movie and memory code with the engine recipe embedded, and its art pack,
rem build\native-runtime\kmrp-assets.pack, which the installer writes beside it
rem (tools\build_native_assets.py, tools\kmrp_pack.py). KMRP's patch carries the module
rem (tools\build_native_kpatch.py); which of its hooks are installed is the patch's
rem business, not the module's.
rem
rem Then the same module for the European build 514081 (Allard's Russian translation 1.72,
rem KGMP and the Polish translation), build\native-runtime-514081\kmrp-native.dll: the same
rem sources with their game addresses translated through src\engine\514081-map.json into
rem build\src-514081 (tools\kmrp_514081.py), its engine recipe translated the same way, and
rem KMRP_BUILD_514081 defined. One source list, compiled twice (:module below).
setlocal
call "%~dp0..\..\tools\find_vcvars.cmd" || exit /b 1
call "%VC%" x86 >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0..\.."
pwsh -NoProfile -ExecutionPolicy Bypass -File tools\prepare_sdl3.ps1
if errorlevel 1 goto :failed
python tools\build_native_engine.py
if errorlevel 1 goto :failed
rem The art pack is made again when its version (tools\build_native_assets.py,
rem ASSETS_VERSION) is not the one recorded, or when there is none.
if exist build\native-runtime\font-style-assets.version findstr /x "12" build\native-runtime\font-style-assets.version >nul || del build\native-runtime\kmrp-assets.pack build\native-runtime\font-style-assets.version 2>nul
if not exist build\native-runtime\font-style-assets.version if exist build\native-runtime\kmrp-assets.pack del build\native-runtime\kmrp-assets.pack
if not exist build\native-runtime\kmrp-assets.pack python tools\build_native_assets.py
if errorlevel 1 goto :failed
python tools\build_native_kpatch.py --write-def build\native-runtime\native-exports.def
if errorlevel 1 goto :failed
rem The C helpers below are compiled with /Brepro too, as the module's own sources are (since
rem 2026-12-08): without it each object holds the time it was compiled. That alone did not
rem make the module differ (two builds still differed with it; the PDB's age did that, see
rem :module), but every object of the module is now the same bytes from build to build.
rem The LZMA SDK's decoder (third_party\lzma-sdk, public domain), for the art pack.
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /c ^
  third_party\lzma-sdk\LzmaDec.c /Fobuild\native-runtime\LzmaDec.obj
if errorlevel 1 goto :failed
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_GUI_EMBEDDED /c ^
  macos\tools\kmrp-guiblend.c /Fobuild\native-runtime\kmrp-guiblend.obj
if errorlevel 1 goto :failed
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-abilityicons.c /Fobuild\native-runtime\kmrp-abilityicons.obj
if errorlevel 1 goto :failed
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-gameart.c /Fobuild\native-runtime\kmrp-gameart.obj
if errorlevel 1 goto :failed
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-swoophud.c /Fobuild\native-runtime\kmrp-swoophud.obj
if errorlevel 1 goto :failed
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-guiadapt.c /Fobuild\native-runtime\kmrp-guiadapt.obj
if errorlevel 1 goto :failed
rem A mod's copy of any 2DA KMRP changes, merged three ways (kmrp-merge.c, kmrp-2da.h).
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-merge.c /Fobuild\native-runtime\kmrp-merge.obj
if errorlevel 1 goto :failed
rem KMRP Reverb's map and measures of a room and of a model (kmrp-roomreverb.c with its
rem generated kmrp-reverb-map.h, K1RoomReverb.cpp).
cl /nologo /Z7 /Brepro /O2 /fp:strict /MT /TC /DKMRP_EMBEDDED /D_CRT_SECURE_NO_WARNINGS /c ^
  macos\tools\kmrp-roomreverb.c /Fobuild\native-runtime\kmrp-roomreverb.obj
if errorlevel 1 goto :failed
rem The C helpers above hold no game address, so both builds of the module link the same
rem objects. No controller source since 2026-10-31 (issue 82, F1): the controller patch has
rem its own module, and what both need is in the shared files (K1EngineMemory.h,
rem K1GuiControls.h, K1MovieWindow, K1CursorConfinement, K1StatusSummary, K1PartyPortraits).
set SOURCES=K1RuntimeResolution.cpp K1RuntimeEngine.cpp ^
  K1RuntimeAssets.cpp K1PartyRosterGui.cpp K1AssetPack.cpp ^
  K1RuntimeLayout.cpp ^
  K1TextLayout.cpp K1TextRows.cpp ^
  K1TextOptions.cpp K1HudOptions.cpp K1PcHud.cpp ^
  K1OffscreenFrame.cpp K1CoreFrames.cpp ^
  K1MovieWindow.cpp K1CursorConfinement.cpp ^
  K1MovieActivation.cpp K1CrashRecord.cpp ^
  K1StatusSummary.cpp K1PartyPortraits.cpp ^
  K1PopupFit.cpp K1GrantedPopup.cpp ^
  K1KeyboardNavigation.cpp K1DisplayMode.cpp ^
  K1Miles3D.cpp K1RoomReverb.cpp K1SoundOptions.cpp ^
  K1TalkTableGender.cpp ^
  K1TranslatedLabels.cpp
call :module src\controller-native build\native-runtime ""
if errorlevel 1 goto :failed
rem Build 514081. The translated copies sit two folders under the project, like
rem src\controller-native, so their includes of ..\..\macos\tools still find those files;
rem the 514081 engine recipe's header is found before build 514077's.
python tools\kmrp_514081.py --sources build\src-514081
if errorlevel 1 goto :failed
python tools\build_native_engine.py --target 514081 --out build\native-runtime-514081\NativeEngine.generated.h
if errorlevel 1 goto :failed
call :module build\src-514081 build\native-runtime-514081 "/DKMRP_BUILD_514081 /Ibuild\native-runtime-514081"
if errorlevel 1 goto :failed
popd
exit /b 0

:failed
set RESULT=%errorlevel%
popd
exit /b %RESULT%

rem :module SOURCE_FOLDER OUTPUT_FOLDER "EXTRA_OPTIONS": the module from the sources in
rem SOURCE_FOLDER, into OUTPUT_FOLDER\kmrp-native.dll with its PDB and map.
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
if exist %~2\kmrp-native.pdb del %~2\kmrp-native.pdb
set FILES=
for %%f in (%SOURCES%) do call set "FILES=%%FILES%% %~1\%%f"
cl /nologo /Z7 /MP /Brepro /std:c++17 /O2 /fp:strict /EHsc /MT /LD /DKMRP_NATIVE_RUNTIME %~3 ^
  /Ibuild\native-runtime /I%~1 /Ithird_party\lzma-sdk /Ibuild\deps\SDL3-3.4.22\include ^
  %FILES% ^
  build\native-runtime\kmrp-guiblend.obj ^
  build\native-runtime\kmrp-abilityicons.obj build\native-runtime\kmrp-gameart.obj ^
  build\native-runtime\kmrp-swoophud.obj build\native-runtime\kmrp-guiadapt.obj build\native-runtime\kmrp-merge.obj build\native-runtime\kmrp-roomreverb.obj ^
  build\native-runtime\LzmaDec.obj ^
  /Fo%~2\ /Fe%~2\kmrp-native.dll ^
  /link /Brepro /DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%%_PDB%% user32.lib gdi32.lib bcrypt.lib crypt32.lib ^
  /DEF:build\native-runtime\native-exports.def /INCREMENTAL:NO ^
  /MAP:%~2\kmrp-native.map
exit /b %errorlevel%
