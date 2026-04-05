@echo off
setlocal
cd /d "%~dp0..\proj.android"
if not exist gradlew.bat (
  echo ERROR: gradlew.bat not found in proj.android
  exit /b 1
)
call gradlew.bat %*
echo APK output is under proj.android\app\build\outputs\apk\
endlocal
