@echo off
rem Copies build\OwOTails.dll next to WoW.exe and adds it to dlls.txt. Models and icons are inside the DLL.
rem A copy still loaded by a running client is renamed first; that client keeps the old build until it restarts.
setlocal
set GAME=%~1
if "%GAME%"=="" set GAME=F:\Games\RavenCraft
del /q "%GAME%\OwOTails.old*.dll" 2>nul
copy /y "%~dp0build\OwOTails.dll" "%GAME%\OwOTails.dll" >nul 2>nul && goto :copied
move /y "%GAME%\OwOTails.dll" "%GAME%\OwOTails.old%RANDOM%.dll" >nul || exit /b 1
copy /y "%~dp0build\OwOTails.dll" "%GAME%\OwOTails.dll" >nul || exit /b 1
:copied
findstr /x /i /c:"OwOTails.dll" "%GAME%\dlls.txt" >nul || echo OwOTails.dll>>"%GAME%\dlls.txt"
echo deployed OwOTails to %GAME%
