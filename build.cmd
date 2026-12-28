@echo off
rem Builds build\OwOTails.dll (32-bit, like WoW.exe) with Visual Studio 2022.
setlocal
set VSWHERE="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`%VSWHERE% -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS=%%i
if not defined VS (echo Visual Studio with C++ was not found & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
set ROOT=%~dp0
if not exist "%ROOT%build" mkdir "%ROOT%build"
pushd "%ROOT%build"
rem An ID of its own for every build, shown in the menu.
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyMMdd-HHmmss"') do set BUILD_ID=%%i
rem models, icons and patterns go into the DLL
> assets.rc echo COATS OWO_DATA "..\\assets\\coats.bin"
>> assets.rc echo SKINS OWO_DATA "..\\assets\\skins.bin"
>> assets.rc echo REACH OWO_DATA "..\\assets\\reach.bin"
>> assets.rc echo HEADS OWO_DATA "..\\assets\\heads.bin"
for %%f in (..\assets\Tail_*.m2 ..\assets\Ears_*.m2 ..\assets\Neck_*.m2 ..\assets\Eyes_*.m2) do >> assets.rc echo %%~nf OWO_MODEL "..\\assets\\%%~nxf"
for %%f in (..\assets\icons\*.blp) do >> assets.rc echo %%~nf OWO_ICON "..\\assets\\icons\\%%~nxf"
for %%f in (..\assets\sounds\*.wav) do >> assets.rc echo %%~nf OWO_SOUND "..\\assets\\sounds\\%%~nxf"
rc /nologo /fo assets.res assets.rc || (popd & exit /b 1)
rc /nologo %OWO_FLAGS% /fo ui.res "%ROOT%src\ui\ui.rc" || (popd & exit /b 1)
cl /nologo /O2 /MT /W3 /EHsc /std:c++17 /utf-8 %OWO_FLAGS% /DBUILD_ID=\"%BUILD_ID%\" /LD /I"%ROOT%external\minhook\include" ^
  "%ROOT%src\OwOTails.cpp" "%ROOT%external\minhook\src\buffer.c" "%ROOT%external\minhook\src\hook.c" ^
  "%ROOT%external\minhook\src\trampoline.c" "%ROOT%external\minhook\src\hde\hde32.c" ui.res assets.res ^
  /Fe:OwOTails.dll /link /NOLOGO user32.lib gdi32.lib || (popd & exit /b 1)
popd
>"%ROOT%build\build_id.txt" echo %BUILD_ID%
echo built "%ROOT%build\OwOTails.dll"
