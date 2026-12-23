@echo off
setlocal
pushd "%~dp0.."
call "D:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul 2>nul
cl /nologo /O2 /EHsc /std:c++17 /W3 tests\simtest.cpp /Fo:build\ /Fe:build\simtest.exe
popd
