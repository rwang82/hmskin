@echo off
rem preview host for a wcmp page skin ( doc/WCMP.md ): double-click on the
rem VM desktop - a window of the device's size with the page opens ( the
rem desktop default: 375 x 667 logical; drag its edges - the page follows ).
rem optional arguments:
rem a page name under wcmp\pages ( "btntest" ), seconds until the window
rem closes by itself, and --device ios|android|windows ( step 4: the device
rem the page believes it runs on - status bar, safe area, the room
rem WeChat's capsule takes; the capsule itself is never drawn ), and --sample <file>
rem ( the page's data instead of <page>.sample.json, e.g. an empty list ), and
rem --scale <n> ( the layout scale: 1 = a 375 x 667 window, the default here since
rem 2026-12-26; 1.5 = a phone's pixel ratio, the size it had before ). the exe is
rem built by run_regression.cmd ( Release ARM64 ); the events the page fires are
rem echoed on this console. the host plays a few handlers the way their page scripts
rem would ( parking's filter, the tab bar's highlight, the roadmap-6 pages' popup flags
rem and the agreement box - doc/WCMP.md 9.6 ); every other tap is only echoed.
setlocal
set "OUTDIR=%~dp0..\HMSkinRegressionWcmp\ARM64\Release"
if not exist "%OUTDIR%\HMSkinRegressionWcmp.exe" (
    echo hmskin: HMSkinRegressionWcmp\ARM64\Release\HMSkinRegressionWcmp.exe not built yet - run run_regression.cmd first
    pause
    exit /b 1
)
rem a smaller window unless the caller names a scale ( the arguments with
rem "--scale" cut out equal the arguments: there was none )
set "ARGS=%*"
set "CHECK=%*"
if not defined CHECK set "CHECK=none"
if "%CHECK%"=="%CHECK:--scale=%" set "ARGS=%* --scale 1"
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --show %ARGS%
set "RETCODE=%errorlevel%"
popd
if not "%RETCODE%"=="0" (
    echo hmskin: the page host exited with %RETCODE%
    pause
)
