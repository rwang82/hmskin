@echo off
rem lllclient's complete-profile page with the phone popup open
rem what to look at: the 50% mask covers the submit bar ( grey, its buttons do not answer - a tap
rem on them is the mask's ), the white popup ( 600rpx ) above it with two input rows, the send-code
rem button and skip / confirm; the avatar above is dimmed too. Tap the mask or skip: it closes
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\complete-profile\complete-profile.modal.sample.json complete-profile
