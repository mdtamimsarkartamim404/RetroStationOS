@echo off
REM Run from the project folder in a terminal where "pio" works (VS Code PlatformIO terminal).
echo Cleaning...
pio run -t clean
echo Building... (full log: build_log.txt)
pio run > build_log.txt 2>&1
findstr /i /c:"undefined reference" /c:"multiple definition" /c:"will not fit" /c:"overflowed" /c:"error:" /c:"cannot open" /c:"cannot find" build_log.txt > error_summary.txt
echo.
echo ===== error_summary.txt =====
type error_summary.txt
echo =============================
echo If the build failed, send error_summary.txt (and build_log.txt).
