@echo off
rem preview host for a wcmp page skin ( doc/WCMP.md ): double-click on the
rem VM desktop - a window of the device's size with the page opens ( the
rem desktop default: 375 x 667 logical; drag its edges - the page follows ).
rem optional arguments:
rem a page name under wcmp\pages ( "btntest" ), seconds until the window
rem closes by itself, and --device ios|android|windows ( step 4: the device
rem the page believes it runs on - status bar, safe area, the room
rem WeChat's capsule takes; the capsule itself is never drawn ), and --sample <file>
rem ( the page's data instead of <page>.sample.json, e.g. an empty list ). the exe is built by run_regression.cmd (
rem Release ARM64 ); the events the page fires are echoed on this console.
setlocal
set "OUTDIR=%~dp0..\HMSkinRegressionWcmp\ARM64\Release"
if not exist "%OUTDIR%\HMSkinRegressionWcmp.exe" (
    echo hmskin: HMSkinRegressionWcmp\ARM64\Release\HMSkinRegressionWcmp.exe not built yet - run run_regression.cmd first
    pause
    exit /b 1
)
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --show %*
set "RETCODE=%errorlevel%"
popd
if not "%RETCODE%"=="0" (
    echo hmskin: the page host exited with %RETCODE%
    pause
)
