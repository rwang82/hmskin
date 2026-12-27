@echo off
rem the z-index specimens with the mask on: a z 100 mask declared BEFORE the fixed white bar - the
rem what to look at: the bar is under the mask ( grey ), a tap on it is the mask's; the z 101 blue
rem box stays bright above the mask; everything else is half dark. The same order as wcmp_ztest.png
rem in the gate, live
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\ztest\ztest.mask.sample.json ztest
