@echo off
setlocal
call "%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
pushd "%~dp0..\..\build\uae-ammx" || exit /b 1
cl /nologo /W4 /EHsc /std:c++17 /D_CRT_SECURE_NO_WARNINGS "%~dp0decoder-test.cpp" /Fe:decoder-test.exe || exit /b 1
decoder-test.exe
set result=%errorlevel%
popd
exit /b %result%
