@echo off
rem the parking page with an EMPTY list: the empty state with its logo ( an
rem inline svg background - drawn without the drop shadow the svg asks
rem for, nanosvg has no filters ) and the hint text. show_wcmp.cmd
rem alone shows the page with cars. drag the window - the page follows.
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\parking\parking.empty.sample.json parking
