@echo off
rem Builds build\OwOTails-Worgen.exe with the C# compiler that is part of Windows.
setlocal
set "R=%~dp0"
if not exist "%R%..\build" mkdir "%R%..\build"
"%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ /platform:anycpu /codepage:65001 /out:"%R%..\build\OwOTails-Worgen.exe" /resource:"%R%client.txt",client.txt /resource:"%R%files.txt",files.txt /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll "%R%Worgen.cs"
