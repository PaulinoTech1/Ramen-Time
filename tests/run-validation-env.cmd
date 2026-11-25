@echo off
rem Gate runner for the async validation tooling: classifier self-test, mutation check,
rem gate wiring check, and gate parse check. Exit status is the validation-env verdict.
python tools\validation-env-tests.py
exit /b %errorlevel%
