@echo off
rem Makes build\OwOTails-<version>.zip: a quiet release build of the DLL, nothing else. Usage: package.cmd 0.1.1
setlocal
if "%~1"=="" (echo which version? & exit /b 1)
call "%~dp0build.cmd" release || exit /b 1
powershell -NoProfile -Command "Compress-Archive -Force -Path '%~dp0build\OwOTails.dll' -DestinationPath '%~dp0build\OwOTails-%~1.zip'" || exit /b 1
echo packed build\OwOTails-%~1.zip
