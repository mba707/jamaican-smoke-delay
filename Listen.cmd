@echo off
cd /d "%~dp0"
".venv\Scripts\python.exe" listen.py
if errorlevel 1 pause
