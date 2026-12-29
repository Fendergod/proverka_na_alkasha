@echo off
setlocal
cd /d "%~dp0.."
py -3 tools\verify_source.py
if errorlevel 1 exit /b 2
echo.
echo The pinned xdis 6.1.8 release does not provide CPython 3.15 opcode support.
echo Do not run pydisasm on this module with xdis 6.1.8.
echo A CPython 3.15-compatible marshal reader and opcode table are still required.
exit /b 3
