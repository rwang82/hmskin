@echo off
rem the teaching demo: a mini program ( assets\wcmp, lllclient's parking / mine pages +
rem two placeholders ) as the skin of a window, the custom tab bar switching the pages.
rem builds nothing: run build.cmd Debug ARM64 first ( the exe is in demo_wcmp\ARM64\Debug ).
setlocal
set "OUTDIR=%~dp0..\demo_wcmp\ARM64\Release"
if not exist "%OUTDIR%\demo_wcmp.exe" set "OUTDIR=%~dp0..\demo_wcmp\ARM64\Debug"
if not exist "%OUTDIR%\demo_wcmp.exe" (
  echo demo_wcmp.exe not built yet: build.cmd Debug ARM64
  pause
  exit /b 1
)
pushd "%OUTDIR%"
start "" demo_wcmp.exe
popd
