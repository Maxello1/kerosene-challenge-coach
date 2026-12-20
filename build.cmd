@echo off
setlocal
cd /d "%~dp0"
if not defined KEROSENE_SDK set "KEROSENE_SDK=%CD%\..\Kerosene"
if not exist "%KEROSENE_SDK%\include\kerosene_addon.h" goto sdk
if not exist "%KEROSENE_SDK%\sdk\vicehook\ViceHook.def" goto sdk
findstr /c:"KEROSENE_ADDON_ABI_MINOR 3u" "%KEROSENE_SDK%\include\kerosene_addon.h" >nul || goto sdk
if not exist build mkdir build
if /I "%VSCMD_ARG_TGT_ARCH%"=="x64" goto compile
set "FINDER=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FINDER%" goto compiler
"%FINDER%" -all -products * -prerelease -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > build\visual-studio.txt
set "VSROOT="
set /p VSROOT=<build\visual-studio.txt
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" goto compiler
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul || goto compiler

:compile
set FLAGS=/nologo /std:c++17 /EHsc /O2 /MT /W4 /WX /utf-8 /permissive- /DNOMINMAX /I"src" /I"%KEROSENE_SDK%\include" /I"%KEROSENE_SDK%\sdk\vicehook\inc" /Fo:build\
lib.exe /NOLOGO /MACHINE:X64 /DEF:"%KEROSENE_SDK%\sdk\vicehook\ViceHook.def" /OUT:build\ViceHook.lib || exit /b 1
cl.exe %FLAGS% /LD src\main.cpp src\coach.cpp src\catalog.cpp src\book.cpp src\game.cpp src\kills.cpp src\hud.cpp src\store.cpp build\ViceHook.lib /Fe:build\ChallengeCoach.asi /link /NOLOGO /INCREMENTAL:NO /Brepro || exit /b 1
if /I not "%~1"=="test" exit /b 0
if not exist build\sim mkdir build\sim
cl.exe %FLAGS% /LD tests\vicehook.cpp /Fe:build\sim\ViceHook.dll /link /NOLOGO /IMPLIB:build\sim\sim.lib || exit /b 1
cl.exe %FLAGS% tests\tests.cpp tests\integration.cpp tests\kill_tests.cpp build\coach.obj build\book.obj build\catalog.obj build\kills.obj build\store.obj build\sim\sim.lib /Fe:build\sim\tests.exe /link /NOLOGO || exit /b 1
copy /y build\ChallengeCoach.asi build\sim\ChallengeCoach.asi >nul || exit /b 1
build\sim\tests.exe
exit /b %errorlevel%

:sdk
echo Set KEROSENE_SDK to a Kerosene v0.14.0-alpha or v0.13.5-alpha source directory.
exit /b 1
:compiler
echo Install Visual Studio's x64 C++ build tools.
exit /b 1
