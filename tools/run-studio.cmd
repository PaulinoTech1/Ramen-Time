@echo off
REM Open the RAMEN CONTROLLER STUDIO in the default browser.
REM The Studio is static and fetch-free; it runs from file:// with no server.
REM Usage: tools\run-studio.cmd  (from the repo root). Unix: sh tools/run-studio
start "" "%~dp0ramen-controller-studio\index.html"
