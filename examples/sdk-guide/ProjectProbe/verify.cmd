@echo off
setlocal
set "SDKROOT=%~f1"
pushd "%~dp0"
if "%~1"=="" goto usage
if not exist "%SDKROOT%\Include\SDK\Entry.h" goto usage
where msbuild >nul 2>nul || goto usage
where dumpbin >nul 2>nul || goto usage
msbuild ProjectProbe.vcxproj /t:Build /p:Configuration=Release /p:Platform=x64 /p:AMSdkRoot="%SDKROOT%"
if errorlevel 1 goto fail
dumpbin /exports "Release\ProjectProbe_64.hxt" > "Release\exports.txt"
if errorlevel 1 goto fail
for %%N in (HxtLoadCommandEntry HxtOnAddCommandMenu HxtOnCommand) do (
    findstr /R /C:" %%N$" /C:" %%N " "Release\exports.txt" >nul
    if errorlevel 1 goto fail
)
echo Verified the three exported names. Test host loading separately.
popd
exit /b 0
:usage
echo Use a VS 2022 x64 Developer Command Prompt and pass the path to the extracted V19_5 SDK folder.
:fail
popd
exit /b 1
