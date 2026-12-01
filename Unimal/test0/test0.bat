@echo off
setlocal
pushd "%~dp0" || exit /b 1
"..\Distribution\bin\unimal.exe" -ftest.rsp test0.u > "test0.log"
if errorlevel 1 goto failed
fc /b "test0.log" "test0.ref"
set "rc=%errorlevel%"
popd
exit /b %rc%
:failed
popd
exit /b 1
