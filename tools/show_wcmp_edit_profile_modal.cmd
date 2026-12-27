@echo off
rem lllclient's edit-profile page with the phone popup open - the load-bearing z-index case
rem what to look at: the submit bar ( declared after the popup ) is UNDER the 50% mask: grey, and a
rem tap on save or cancel reaches the mask only - it closes the popup; the white popup above the
rem mask, its confirm button its own. Without z-index the bar would cover the popup
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\edit-profile\edit-profile.modal.sample.json edit-profile
