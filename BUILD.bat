@echo off
rem Needs Visual Studio 2026 (C++ workload) and MinGW-w64 on PATH.
cd /d "%~dp0"
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" || goto :fail
where ld.exe >nul || (echo MinGW-w64 ld.exe not on PATH - install MinGW-w64 and add its bin folder to PATH. & goto :fail)
powershell -NoProfile -Command "Get-ChildItem assets-b64 -Filter *.b64 | ForEach-Object { [IO.File]::WriteAllBytes((Join-Path assets ($_.Name -replace '\.b64$','')), [Convert]::FromBase64String((Get-Content $_.FullName -Raw))) }"
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl.exe -DCMAKE_CXX_COMPILER=cl.exe || goto :fail
cmake --build build || goto :fail
echo Built: %~dp0build\Winner.dll
pause
exit /b 0
:fail
echo Build failed. Copy the first error above.
pause
exit /b 1
