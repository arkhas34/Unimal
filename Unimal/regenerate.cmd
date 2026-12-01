@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "src=%CD%"
set "parser=bison"
set "scanner=flex"
if /i "%~1"=="winflexbison" (
  set "parser=win_bison"
  set "scanner=win_flex"
)
set "stage=%TEMP%\unimal-gen-%RANDOM%-%RANDOM%"
mkdir "%stage%" || goto failed
copy /y u2l.l "%stage%\" >nul || goto failed
copy /y u2y.y "%stage%\" >nul || goto failed
pushd "%stage%" || goto failed
"%parser%" -d -v -o u2y.c u2y.y
if errorlevel 1 goto gen_failed
"%scanner%" -ou2l.c u2l.l
if errorlevel 1 goto gen_failed
for %%F in (u2y.h u2y.c u2l.c u2y.output) do (
  copy /y "%%F" "%src%\%%F" >nul || goto gen_failed
)
popd
rmdir /s /q "%stage%"
popd
exit /b 0
:gen_failed
popd
:failed
echo Generation failed. Staging directory: "%stage%"
popd
exit /b 1
