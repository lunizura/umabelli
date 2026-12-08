@echo off
gcc -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude src/*.c -o umabelli.exe
if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    exit /b %ERRORLEVEL%
)
echo Build succeeded: umabelli.exe
