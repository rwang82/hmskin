@echo off
rem the button page through hm_wmp_button: press the blue button ( it
rem darkens while pressed ), click the gray disabled one ( nothing happens,
rem no click is echoed ) - events are echoed on the console.
call "%~dp0show_wcmp.cmd" btntest
