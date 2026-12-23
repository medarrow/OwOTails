@echo off
rem Copies build\OwOTails.dll next to WoW.exe, the textures to Interface\AddOns\OwOTails, the models to
rem Data\OwOTails (the client does not read loose models from the AddOns folder), and adds the DLL to dlls.txt.
rem A copy still loaded by a running client is renamed first; that client keeps the old build until it restarts.
setlocal
set GAME=%~1
if "%GAME%"=="" set GAME=F:\Games\RavenCraft
del /q "%GAME%\OwOTails.old*.dll" 2>nul
copy /y "%~dp0build\OwOTails.dll" "%GAME%\OwOTails.dll" >nul 2>nul && goto :copied
move /y "%GAME%\OwOTails.dll" "%GAME%\OwOTails.old%RANDOM%.dll" >nul || exit /b 1
copy /y "%~dp0build\OwOTails.dll" "%GAME%\OwOTails.dll" >nul || exit /b 1
:copied
xcopy /y /e /i /q "%~dp0build\data" "%GAME%\Interface\AddOns\OwOTails" >nul || exit /b 1
if not exist "%GAME%\Data\OwOTails" mkdir "%GAME%\Data\OwOTails"
move /y "%GAME%\Interface\AddOns\OwOTails\Tail_*.m2" "%GAME%\Data\OwOTails\" >nul || exit /b 1
findstr /x /i /c:"OwOTails.dll" "%GAME%\dlls.txt" >nul || echo OwOTails.dll>>"%GAME%\dlls.txt"
echo deployed OwOTails to %GAME%
