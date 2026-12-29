@echo off
rem ==========================================================================
rem hmskin make_release.cmd - build Release and pack the runnable demos.
rem
rem   dist\hmskin-demo-<version>-x64.zip      demo.exe + hmskin.dll + skin + sdk\
rem   dist\hmskin-demo-<version>-ARM64.zip    same, ARM64
rem   dist\hmskin-wcmp-<version>-x64.zip      demo_wcmp.exe + the mini-program
rem
rem <version> is the VERSION file if present, else the short git hash.
rem Requires Visual Studio with the C++ desktop workload ( vswhere finds it ).
rem ==========================================================================
setlocal enabledelayedexpansion
cd /d "%~dp0"

set "VERSION="
if exist VERSION set /p VERSION=<VERSION 2>nul
if not defined VERSION (
    for /f "usebackq tokens=*" %%i in (`git rev-parse --short HEAD 2^>nul`) do set "VERSION=%%i"
)
if not defined VERSION set "VERSION=0.0.0"
echo hmskin: release version %VERSION%

for %%P in (x64 ARM64) do (
    call build.cmd Release %%P
    if errorlevel 1 (
        echo hmskin: RELEASE FAIL - Release %%P build failed
        exit /b 1
    )
)

if not exist dist mkdir dist

for %%P in (x64 ARM64) do (
    call :pack_demo %%P
    if errorlevel 1 exit /b 1
    call :pack_wcmp %%P
    if errorlevel 1 exit /b 1
)

rem zip each folder ( Compress-Archive ships with every Windows )
for /d %%D in ( dist\hmskin-* ) do (
    echo hmskin: zipping %%D
    powershell -NoProfile -Command "Compress-Archive -Path '%%D\*' -DestinationPath '%%D.zip' -Force" || exit /b 1
)

echo hmskin: RELEASE OK
dir /b dist
exit /b 0

:pack_demo
set "OUT=dist\hmskin-demo-%VERSION%-%~1"
if exist "%OUT%" rmdir /s /q "%OUT%"
mkdir "%OUT%" 2>nul
if not exist "%OUT%" (
    echo hmskin: cannot create %OUT%
    exit /b 1
)
echo hmskin: packing demo %~1 -^> %OUT%
copy /y "demo\%~1\Release\demo.exe" "%OUT%\" >nul || exit /b 1
copy /y "demo\%~1\Release\hmskin.dll" "%OUT%\" >nul || exit /b 1
copy /y "demo\%~1\Release\demo.hm.manifest" "%OUT%\" >nul || exit /b 1
xcopy /e /i /q "demo\%~1\Release\image" "%OUT%\image" >nul || exit /b 1
rem the sdk: whoever hooks this into an existing app needs the import library
rem and the headers, not another demo
xcopy /e /i /q "hmskin\inc" "%OUT%\sdk\inc" >nul || exit /b 1
copy /y "hmskin\%~1\Release\hmskin.lib" "%OUT%\sdk\" >nul || exit /b 1
copy /y "doc\INTEGRATION.md" "%OUT%\sdk\" >nul || exit /b 1
copy /y "doc\INTEGRATION.zh-CN.md" "%OUT%\sdk\" >nul || exit /b 1
copy /y LICENSE "%OUT%\" >nul
copy /y README.md "%OUT%\" >nul
exit /b 0

:pack_wcmp
set "OUTW=dist\hmskin-wcmp-%VERSION%-%~1"
if exist "%OUTW%" rmdir /s /q "%OUTW%"
mkdir "%OUTW%" 2>nul
if not exist "%OUTW%" (
    echo hmskin: cannot create %OUTW%
    exit /b 1
)
echo hmskin: packing demo_wcmp %~1 -^> %OUTW%
copy /y "demo_wcmp\%~1\Release\demo_wcmp.exe" "%OUTW%\" >nul || exit /b 1
copy /y "demo_wcmp\%~1\Release\hmskin.dll" "%OUTW%\" >nul || exit /b 1
xcopy /e /i /q "demo_wcmp\%~1\Release\wcmp" "%OUTW%\wcmp" >nul || exit /b 1
copy /y LICENSE "%OUTW%\" >nul
exit /b 0
