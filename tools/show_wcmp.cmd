@echo off
rem preview host for a wcmp page skin ( doc/WCMP.md ): double-click on the
rem VM desktop - a 375 x 667 window with the page opens. optional arguments:
rem a page name under wcmp\pages ( "btntest" ) and / or seconds until the
rem window closes by itself. the exe is built by run_regression.cmd (
rem Release ARM64 ); the events the page fires are echoed on this console.
setlocal
set "OUTDIR=%~dp0..\ARM64\Release"
if not exist "%OUTDIR%\HMSkinRegressionWcmp.exe" (
    echo hmskin: ARM64\Release\HMSkinRegressionWcmp.exe not built yet - run run_regression.cmd first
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
