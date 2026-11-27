@echo off
setlocal
rem Run in an x64 Visual Studio developer prompt.
rem Requires x64 MSVC 2022 and Windows 10/11 SDK with C++/WinRT.
if defined VSCVARS call "%VSCVARS%"
where cl.exe >nul 2>&1 || exit /b 1
cd /d "%~dp0"
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /LD /Iffx-include provider.cpp /Fe:amd_fidelityfx_framegeneration_dx12.dll /link /OPT:REF /OPT:ICF d3d12.lib dxgi.lib user32.lib
if errorlevel 1 exit /b %errorlevel%
set "ORIG=%~dp0source-deps\intrinsic-20261006"
set "VKI=%~dp0source-deps\vulkan\include"
set "OPTI=%~dp0source-deps\optimization-20261002\src"
cd worker-src
cl /nologo /O2 /MT /I. /I"%ORIG%" /I"%VKI%" /I"%OPTI%" /c app_graph999.c /Fo:app_graph999.obj
if errorlevel 1 exit /b %errorlevel%
cl /nologo /O2 /MT /EHsc /std:c++20 /c "%ORIG%\fp16-next537\candidate994\resolution_budget989.cpp" /Fo:resolution_budget989.obj
if errorlevel 1 exit /b %errorlevel%
cl /nologo /O2 /MT /EHsc /std:c++20 /c "%ORIG%\fp16-next537\candidate994\bounded_stdio989.cpp" /Fo:bounded_stdio989.obj
if errorlevel 1 exit /b %errorlevel%
cl /nologo /O2 /MT /EHsc /std:c++20 /c "%ORIG%\fp16-next537\candidate994\diagnostic994.cpp" /Fo:diagnostic994.obj
if errorlevel 1 exit /b %errorlevel%
cl /nologo /O2 /MT /EHsc /std:c++20 /utf-8 /I. /I"%ORIG%" /I"%VKI%" /I"%OPTI%" app_ui999.cpp resolution_budget989.obj bounded_stdio989.obj app_graph999.obj diagnostic994.obj /Fe:SmoothMotion-XMX-Worker.exe /link /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS user32.lib gdi32.lib d3d11.lib dxgi.lib dcomp.lib windowsapp.lib avrt.lib dwmapi.lib advapi32.lib shell32.lib
exit /b %errorlevel%

