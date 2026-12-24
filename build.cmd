@echo off
rem Builds build\OwOTails.dll (32-bit, like WoW.exe) with MSVC. "build.cmd release": without log and /tails test.
setlocal
call "D:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
set ROOT=%~dp0
if not exist "%ROOT%build" mkdir "%ROOT%build"
pushd "%ROOT%build"
rem An ID of its own for every build: shown in the menu and tester, checked by the tests (build\build_id.txt).
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyMMdd-HHmmss"') do set BUILD_ID=%%i
set REL=
if /i "%~1"=="release" set REL=/DOWO_RELEASE
rem models, icons and patterns go into the DLL
if not exist "%ROOT%build\data\coats.bin" (echo run tools\make_tail.py first & popd & exit /b 1)
> assets.rc echo COATS OWO_DATA "data\\coats.bin"
for %%f in (data\Tail_*.m2) do >> assets.rc echo %%~nf OWO_MODEL "data\\%%~nxf"
for %%f in (data\icons\*.blp) do >> assets.rc echo %%~nf OWO_ICON "data\\icons\\%%~nxf"
rc /nologo /fo assets.res assets.rc || (popd & exit /b 1)
rc /nologo %REL% /fo ui.res "%ROOT%src\ui\ui.rc" || (popd & exit /b 1)
cl /nologo /O2 /MT /W3 /EHsc /std:c++17 /utf-8 %REL% /DBUILD_ID=\"%BUILD_ID%\" /LD /I"%ROOT%external\minhook\include" ^
  "%ROOT%src\OwOTails.cpp" "%ROOT%external\minhook\src\buffer.c" "%ROOT%external\minhook\src\hook.c" ^
  "%ROOT%external\minhook\src\trampoline.c" "%ROOT%external\minhook\src\hde\hde32.c" ui.res assets.res ^
  /Fe:OwOTails.dll /link /NOLOGO user32.lib || (popd & exit /b 1)
popd
>"%ROOT%build\build_id.txt" echo %BUILD_ID%
echo built "%ROOT%build\OwOTails.dll"
