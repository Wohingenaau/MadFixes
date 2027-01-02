@echo off
setlocal
cd /d "%~dp0"
where cl.exe >nul 2>nul || call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars32.bat" || exit /b 1
set flags=/nologo /W4 /WX /O2 /MT
ml /nologo /c /coff stubs.asm || exit /b 1
cl %flags% /LD entry.c balls.c slides.c stubs.obj /link /out:MadFixes.asi || exit /b 1
dumpbin /exports MadFixes.asi | findstr InitializeASI || exit /b 1
if "%~1"=="" exit /b 0
cl %flags% /DTEST slides.c entry.c balls.c stubs.obj /Fe:slides-test.exe || exit /b 1
slides-test.exe "%~1" || exit /b 1
ml /nologo /c /coff /DMOCK_LEVEL=1 /Fostubs-test.obj stubs.asm || exit /b 1
cl %flags% ball-test.c stubs-test.obj /Fe:ball-test.exe || exit /b 1
ball-test.exe || exit /b 1
