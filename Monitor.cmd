@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 goto python
py -3 -c "import sys; sys.exit(sys.version_info < (3,8))" >nul 2>nul
if errorlevel 1 goto python
py -3 monitor_idf.py %*
exit /b %errorlevel%
:python
python monitor_idf.py %*
exit /b %errorlevel%
