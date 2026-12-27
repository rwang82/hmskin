@echo off
rem Debug-variant gate: the two regression exes built in Debug and run on every path.
rem a Debug build stops on the asserts a Release build compiles away, and its heap
rem checks catch a release that only "happened not to crash" - run it after changes to
rem lifetimes ( release / destroy, observers, posted messages ), next to run_regression.cmd.
rem exit code = the sum of the exes' failed-case counts ( 0 = clean ).
setlocal
cd /d "%~dp0.."
set "PLAT=ARM64"
if not "%~1"=="" set "PLAT=%~1"
set "MSBUILD="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe 2^>nul`) do set "MSBUILD=%%i"
if not defined MSBUILD (
    echo hmskin: DEBUG GATE FAIL - MSBuild not found via vswhere
    exit /b 100
)
rem serial + no node reuse, as run_regression.cmd does
"%MSBUILD%" HMSkinRegression\HMSkinRegression.vcxproj /t:Build /p:Configuration=Debug /p:Platform=%PLAT% /p:SolutionDir=%CD%\ /nr:false /v:m > regression_debug.log 2>&1
if errorlevel 1 (
    echo hmskin: DEBUG GATE FAIL - build error, see regression_debug.log
    exit /b 100
)
"%MSBUILD%" HMSkinRegressionWcmp\HMSkinRegressionWcmp.vcxproj /t:Build /p:Configuration=Debug /p:Platform=%PLAT% /p:SolutionDir=%CD%\ /nr:false /v:m >> regression_debug.log 2>&1
if errorlevel 1 (
    echo hmskin: DEBUG GATE FAIL - build error, see regression_debug.log
    exit /b 100
)
set /a RET=0
echo hmskin: DEBUG GATE run begin (platform %PLAT%)
pushd HMSkinRegression\%PLAT%\Debug
HMSkinRegression.exe > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
popd
type regression_debug.tmp
type regression_debug.tmp >> regression_debug.log
del regression_debug.tmp
pushd HMSkinRegressionWcmp\%PLAT%\Debug
rem path 0: the program: app.json startup, hm_page_show from a handler, the page behind
HMSkinRegressionWcmp.exe --program > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 1: the default path: pure cases + the parking page
HMSkinRegressionWcmp.exe > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 2: the button page
HMSkinRegressionWcmp.exe --page wcmp\pages\btntest\btntest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 3: the isolation page
HMSkinRegressionWcmp.exe --page wcmp\pages\isotest\isotest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 4: the radius / alpha / border / line-height specimens
HMSkinRegressionWcmp.exe --page wcmp\pages\rdtest\rdtest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 5: position: fixed
HMSkinRegressionWcmp.exe --page wcmp\pages\fixedtest\fixedtest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 6: svg backgrounds
HMSkinRegressionWcmp.exe --page wcmp\pages\svgtest\svgtest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 7: the custom tab bar ( desktop )
HMSkinRegressionWcmp.exe --page wcmp\pages\tabtest\tabtest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 8: the custom tab bar ( iphone )
HMSkinRegressionWcmp.exe --page wcmp\pages\tabtest\tabtest.wxml --device-first ios > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 9: transform / opacity / visibility
HMSkinRegressionWcmp.exe --page wcmp\pages\xformtest\xformtest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 10: font fallback / colour emoji
HMSkinRegressionWcmp.exe --page wcmp\pages\fonttest\fonttest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 11: <image mode>
HMSkinRegressionWcmp.exe --page wcmp\pages\imgtest\imgtest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 12: the multi-line flex specimen page ( flex-wrap, gap, align-content, wrap-reverse )
HMSkinRegressionWcmp.exe --page wcmp\pages\wraptest\wraptest.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 13: lllclient's mine page
HMSkinRegressionWcmp.exe --page wcmp\pages\mine\mine.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 14: lllclient's market page ( roadmap step 5 )
HMSkinRegressionWcmp.exe --page wcmp\pages\market\market.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 15: my-parking ( the weui bar's back chevron, the status badges )
HMSkinRegressionWcmp.exe --page wcmp\pages\my-parking\my-parking.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 16: my-favorite ( the mixed feed )
HMSkinRegressionWcmp.exe --page wcmp\pages\my-favorite\my-favorite.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 17: my-market ( the ::after plus )
HMSkinRegressionWcmp.exe --page wcmp\pages\my-market\my-market.wxml > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 18: the parking page on an iphone, device before the window
HMSkinRegressionWcmp.exe --device-first ios > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 19: the parking page on an android phone
HMSkinRegressionWcmp.exe --device-first android > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
rem path 20: the preview host path, headless
HMSkinRegressionWcmp.exe --show 2 > ..\..\..\regression_debug.tmp 2>&1
set /a RET+=%errorlevel%
findstr /c:"passed," /c:"FAIL " /c:"Assertion" ..\..\..\regression_debug.tmp
type ..\..\..\regression_debug.tmp >> regression_debug.log
del ..\..\..\regression_debug.tmp
popd
if "%RET%"=="0" goto green
echo hmskin: DEBUG GATE FAILED: %RET% failed case count, see regression_debug.log
exit /b %RET%
:green
echo hmskin: DEBUG GATE ALL GREEN - exit code 0
exit /b 0
