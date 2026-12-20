@echo off
rem font fallback: the parking card pin and the community emoji, drawn with the
rem face that has them ( monochrome on this host - a browser shows colour ). the
rem first line is the card location line, then the pin inside text, centred and
rem right-aligned, then the emoji line.
call "%~dp0show_wcmp.cmd" fonttest
