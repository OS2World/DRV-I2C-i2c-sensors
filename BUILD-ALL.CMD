@echo off
rem BUILD-ALL.CMD - builds I2CSEN.SYS, MIIXACC.DLL, ACCELTEST.EXE and DLLTEST.EXE from this source tree.
rem Needs Open Watcom 2.0 (WATCOM environment variable, default C:\WATCOM) and NASM (for the driver).  See BUILD.md.
rem Run it from this directory; the results are copied to the bin directory.  Log: build-all.log
if "%WATCOM%" == "" set WATCOM=C:\WATCOM
echo BUILD-ALL > build-all.log
if "%OUT%" == "" set OUT=%CD%\bin
if not exist "%OUT%" mkdir "%OUT%"

rem --- the driver (16-bit, wcc + nasm + wlink) ---
cd driver
call build.cmd >> ..\build-all.log 2>&1
if exist I2CSEN.SYS copy I2CSEN.SYS "%OUT%\" > nul
cd ..

rem --- the library, the DLL and the tests ---
if not exist work mkdir work
copy lib\*.c work\ > nul
copy lib\*.h work\ > nul
copy lib\buildall.cmd work\ > nul
cd work
call buildall.cmd >> ..\build-all.log 2>&1
if exist miixacc.dll copy miixacc.dll "%OUT%\" > nul
if exist acceltest.exe copy acceltest.exe "%OUT%\" > nul
if exist dlltest.exe copy dlltest.exe "%OUT%\" > nul
cd ..

type build-all.log
dir "%OUT%"
