@echo off
rem Makes build\OwOTails-<version>.zip, laid out like the game folder. Usage: package.cmd 0.1.0
setlocal
if "%~1"=="" (echo which version? & exit /b 1)
set OUT=%~dp0build\package
if exist "%OUT%" rmdir /s /q "%OUT%"
call "%~dp0build.cmd" release || exit /b 1
mkdir "%OUT%\Data\OwOTails" "%OUT%\Interface\AddOns\OwOTails\icons" || exit /b 1
copy /y "%~dp0build\OwOTails.dll" "%OUT%\" >nul || exit /b 1
copy /y "%~dp0build\data\Tail_*.m2" "%OUT%\Data\OwOTails\" >nul || exit /b 1
copy /y "%~dp0build\data\coats.bin" "%OUT%\Interface\AddOns\OwOTails\" >nul || exit /b 1
copy /y "%~dp0build\data\icons\*.blp" "%OUT%\Interface\AddOns\OwOTails\icons\" >nul || exit /b 1
powershell -NoProfile -Command "Compress-Archive -Force -Path '%OUT%\*' -DestinationPath '%~dp0build\OwOTails-%~1.zip'" || exit /b 1
echo packed build\OwOTails-%~1.zip
