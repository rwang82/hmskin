@echo off
rem Regression entry point: build the HEADLESS engine gate, then run it.
rem Exit code = number of failed cases ( 0 = all green ). This gate needs
rem NO interactive session ( unlike tools/smoke_test.py + e2e_test.py,
rem which drive the GUI demo and must run on a desktop session ).
rem Run after every engine change; the GUI suites stay the pre-push check.
setlocal
rem optional platform argument: Win32, x64 or ARM64 (default)
set "PLAT=%~1"
if not defined PLAT set "PLAT=ARM64"
cd /d "%~dp0"

rem HTML skin syntax layer ( tools/htmlskin.py, a route the user set aside; the
rem tool stays and must round-trip the demo manifest byte-identically ). stdlib only.
python tools\htmlskin.py --selftest > htmlskin_selftest.tmp 2>&1
if errorlevel 1 (
    type htmlskin_selftest.tmp
    del htmlskin_selftest.tmp
    echo hmskin: REGRESS harness FAIL - htmlskin selftest failed
    exit /b 100
)
del htmlskin_selftest.tmp
echo hmskin: htmlskin selftest ok

set "MSBUILD="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe 2^>nul`) do set "MSBUILD=%%i"
if not defined MSBUILD (
    echo hmskin: REGRESS harness FAIL - MSBuild not found via vswhere
    exit /b 100
)

rem serial + no node reuse: parallel/lingering cl.exe and msbuild nodes
rem exhausted PCH virtual memory in the VM. Building the regression
rem project pulls hmskin.vcxproj via the project reference - the demo
rem and other GUI layers are NOT part of this gate. SolutionDir is
rem passed explicitly: without a .sln context it degenerates to each
rem project's own dir and the shared output layout breaks.
"%MSBUILD%" HMSkinRegression\HMSkinRegression.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=%PLAT% /p:SolutionDir=%~dp0 /nr:false /v:m > regression.log 2>&1
if errorlevel 1 (
    echo hmskin: REGRESS harness FAIL - build error, see regression.log
    exit /b 100
)

echo hmskin: REGRESS run begin (platform %PLAT%, headless)
rem every project builds under its own directory ( <project>\<platform>\<configuration> ):
rem the two gate exes are run from theirs, where the manifest, image\, wcmp\,
rem wxml\ are post-build copied next to them ( the layout the demo runs from )
set "OUTMAIN=HMSkinRegression\%PLAT%\Release"
set "OUTDIR=HMSkinRegressionWcmp\%PLAT%\Release"
pushd "%OUTMAIN%"
HMSkinRegression.exe > ..\..\..\regression_run.tmp 2>&1
set "RETCODE=%errorlevel%"
popd
type regression_run.tmp
type regression_run.tmp >> regression.log
del regression_run.tmp
rem wcmp page gate ( hm_manifest_wcmp ): a page skin is its own session,
rem so it runs in its own exe - a build error aborts, its failed cases add
rem to the exit code.
set "WCMPPROJ=HMSkinRegressionWcmp\HMSkinRegressionWcmp.vcxproj"
"%MSBUILD%" %WCMPPROJ% /t:Rebuild /p:Configuration=Release /p:Platform=%PLAT% /p:SolutionDir=%~dp0 /nr:false /v:m > regression_wcmp.log 2>&1
if errorlevel 1 (
    echo hmskin: REGRESS harness FAIL - wcmp gate build error, see regression_wcmp.log
    exit /b 100
)
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem the button page: button through hm_wmp_button ( four states, clicks )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\btntest\btntest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem the isolation page: WeChat\'s styleIsolation through the real loader chain
rem ( three components, the three isolations; doc/WCMP.md 7.6 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\isotest\isotest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the border-radius specimens page: fills, pictures, a clipped card, a
rem button ( css border-radius through the loader chain, pixels read back )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\rdtest\rdtest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the fixed specimens page: position: fixed against the viewport, through
rem the loader chain ( doc/WCMP.md 8.4 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\fixedtest\fixedtest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the svg background specimens page: inline svg icons placed by
rem background-size / position / repeat, file pictures under the same rules
rem ( the step before custom-tab-bar, doc/WCMP.md 8.6 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\svgtest\svgtest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the custom tab bar specimen page ( a tab page: the engine instantiates
rem custom-tab-bar/index itself; the highlight is the host's data ), on the
rem desktop and on an iphone ( the safe-area padding under the items; step
rem 4-3, doc/WCMP.md 8.7 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\tabtest\tabtest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\tabtest\tabtest.wxml --device-first ios > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the transform specimen page: translate( -50%, -50 ) centring a dialog, a box
rem moved inside its flow, nested translates, opacity 0 / visibility hidden /
rem pointer-events none ( step 4-4, doc/WCMP.md 8.8 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\xformtest\xformtest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the font fallback specimen page: the emoji the primary face lacks drawn with
rem the fallback face, alone / inside text / centred / right-aligned ( doc/WCMP.md 7.7 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\fonttest\fonttest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the image mode specimen page: scaleToFill / aspectFit / aspectFill, three crop
rem modes, widthFix / heightFix boxes, a round avatar ( roadmap step 2 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\imgtest\imgtest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the multi-line flex specimen page: flex-wrap, gap, align-content, wrap-reverse -
rem a photo grid, calc(50% - 4px) columns, a tag cloud ( roadmap step 4, doc/WCMP.md 9.4 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\wraptest\wraptest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem lllclient's mine page: a bordered user card with a gradient avatar ring, menu
rem hairlines and :last-child, the tab bar's fifth item selected by the host ( roadmap step 3 )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\mine\mine.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem lllclient's market page ( roadmap step 5 ): the second tab page - a search bar, cards whose
rem location / date come from the host's <wxs> formatters, the tab bar's second item selected
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\market\market.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the three "my" list pages ( roadmap step 5 ): a weui bar with the back chevron ( a css mask ),
rem the parking card with status badges, the feed of favourites, the market items with a ::after plus
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\my-parking\my-parking.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\my-favorite\my-favorite.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\my-market\my-market.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the z-index specimens ( roadmap step 6 ): the css paint order among fixed and absolute boxes -
rem z decides, auto by document order, a negative z under the in-flow content, relative in the positioned
rem layer, a stacking context; the taps follow the same order; a z 100 mask over a fixed bar declared after it
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\ztest\ztest.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem lllclient's settings page ( roadmap step 6 ): the locked column, the open popup ( 560rpx ) over a 50%
rem mask that covers the danger button - the mask's tap closes, the disabled confirm gives nothing
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\settings\settings.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem lllclient's about page ( roadmap step 6 ): the page scrolls by itself ( the footer a bar below the fold ),
rem text leaves under opacity .7 / .85, the qrcode modal - one fixed layer at z 1000
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\about\about.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem lllclient's complete-profile page ( roadmap step 6 ): the popup pair over the fixed submit bar
rem ( declared before the mask here ): the bar under the mask, its taps the mask's
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\complete-profile\complete-profile.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem lllclient's edit-profile page ( roadmap step 6 ): the popup pair over the fixed submit bar
rem declared AFTER it - the z-index alone keeps the bar under the open mask
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\edit-profile\edit-profile.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem lllclient's index page ( roadmap step 6 ): the login page - the page's own gradient behind the
rem popup pair, the bar without a back button, preventClose on the mask
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\index\index.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem lllclient's verify page ( roadmap step 6 ): the dashed upload tile ( a rounded stroke in dashes ),
rem the thumbnail's delete badge at its corner ( a negative anchor ), the emoji in the intro list
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --page wcmp\pages\verify\verify.wxml > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
rem the program ( doc/WCMP.md 10 ): startup on wcmp\app.json, the entry page, then
rem hm_page_show building the mine page and bringing it to the front - the page
rem behind keeps its state, paints nothing, takes no pointer
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --program > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the parking page on the devices the host names BEFORE the page has a
rem window ( step 4: the first frame already follows the device )
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --device-first ios > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --device-first android > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
set /a RETCODE+=%RETCODE2%

rem the preview host path ( tools\show_wcmp.cmd ) driven headless: the
rem window opens on the page and closes itself after 2 seconds.
pushd "%OUTDIR%"
HMSkinRegressionWcmp.exe --show 2 > ..\..\..\regression_wcmp.tmp 2>&1
set "RETCODE2=%errorlevel%"
popd
type regression_wcmp.tmp
type regression_wcmp.tmp >> regression.log
del regression_wcmp.tmp
if not "%RETCODE2%"=="0" set /a RETCODE+=100
rem goto-style: a bare ")" inside an if-block's echo text closes the block
rem early and the parser chokes on the rest ( "was unexpected at this
rem time" ) - keep echo text paren-free.
if "%RETCODE%"=="0" goto regress_green
echo hmskin: REGRESS FAILED: %RETCODE% failed case count, see regression.log
exit /b %RETCODE%
:regress_green
echo hmskin: REGRESS ALL GREEN - exit code 0
exit /b 0
