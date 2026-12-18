@echo off
setlocal
gcc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Iinclude tests/test_engine.c src/hud.c src/career.c src/support.c src/scenario.c src/math_util.c src/roster.c src/lists.c src/physics.c src/telemetry.c -o test_engine.exe
if %ERRORLEVEL% NEQ 0 (
    echo Test build failed!
    exit /b %ERRORLEVEL%
)
.\test_engine.exe
exit /b %ERRORLEVEL%
