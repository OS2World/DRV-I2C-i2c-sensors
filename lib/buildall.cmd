@echo off
rem buildall.cmd - builds acceltest.exe, MIIXACC.DLL and dlltest.exe with Open Watcom 2 (run on ArcaOS).  Log: make.out
if "%WATCOM%" == "" set WATCOM=C:\WATCOM
set PATH=%WATCOM%\binp;%WATCOM%\binw;%PATH%
set INCLUDE=%WATCOM%\h;%WATCOM%\h\os2
set EDPATH=%WATCOM%\eddat
del acceltest.exe miixacc.dll dlltest.exe 2> nul
echo accel build > make.out
for %%f in (accel acceltest dlltest) do wcc386 -bt=os2 -mf -zq -w4 -e25 -zp4 -6s -od %%f.c >> make.out 2>&1
wcc386 -bt=os2 -bd -mf -zq -w4 -e25 -zp4 -6s -od -fo=accel_d.obj accel.c >> make.out 2>&1
wcc386 -bt=os2 -bd -mf -zq -w4 -e25 -zp4 -6s -od miixacc.c >> make.out 2>&1
wlink system os2v2 name acceltest file acceltest,accel >> make.out 2>&1
wlink system os2v2 name dlltest file dlltest >> make.out 2>&1
wlink system os2v2_dll initinstance terminstance name miixacc file miixacc,accel_d export AccelOpen,AccelClose,AccelRead,AccelOrientation,AccelLastError >> make.out 2>&1
if exist miixacc.dll (echo BUILD OK >> make.out) else (echo BUILD FAILED >> make.out)
type make.out
