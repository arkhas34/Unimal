@echo off
setlocal
pushd "%~dp0" || exit /b 1
"..\Distribution\bin\unimal.exe" -fnest.rsp test0.u > "nest-f.log"
if not errorlevel 1 goto failed
fc /b "nest-f.log" "nest-f.ref"
set "rc=%errorlevel%"
popd
exit /b %rc%
:failed
popd
exit /b 1
