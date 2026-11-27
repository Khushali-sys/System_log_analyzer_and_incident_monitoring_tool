@echo off
where gcc >nul 2>nul
if %errorlevel%==0 (
    gcc -std=c11 -Wall -Wextra -pedantic -O2 log_analyzer.c -o log_analyzer.exe
    goto :done
)

where cl >nul 2>nul
if %errorlevel%==0 (
    cl /std:c11 /W4 /O2 /Fe:log_analyzer.exe log_analyzer.c
    goto :done
)

echo No C compiler was found.
echo Install MinGW-w64 GCC or open a Visual Studio Developer Command Prompt.
exit /b 1

:done
if %errorlevel%==0 echo Build successful: log_analyzer.exe
