@echo off
call "%USERPROFILE%\esp\esp-idf\export.bat"
cd /d "C:\Users\BugraY\Desktop\sensors"
idf.py build
