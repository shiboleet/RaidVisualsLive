@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /LD /W4 /O2 /DWIN32_LEAN_AND_MEAN RaidVisualsLive.cpp /link /DEF:RaidVisualsLive.def /OUT:RaidVisualsLive.dll
