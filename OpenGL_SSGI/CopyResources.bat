@echo off
setlocal

REM === Change these paths to match your setup ===
set SOURCE_FOLDER=%~dp0Resources
set TARGET_FOLDER=%~dp0..\x64\Debug\Resources

echo Copying Resource folder...
xcopy "%SOURCE_FOLDER%" "%TARGET_FOLDER%" /E /I /Y

echo Done.
pause
