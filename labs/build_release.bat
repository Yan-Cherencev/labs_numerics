@echo off
rem Собирает Release всех лаб и кладёт готовые папки (exe + dll + конфиги) в dist\
cmake --preset win32 || goto :err
cmake --build out\build\win32 --config Release || goto :err
for /d %%L in (out\build\win32\bin\*) do (
  xcopy /E /I /Y "%%L\Release" "dist\%%~nxL" >nul
)
echo.
echo Done. Ready-to-run folders are in dist\
pause
exit /b 0
:err
echo.
echo BUILD FAILED
pause
exit /b 1
