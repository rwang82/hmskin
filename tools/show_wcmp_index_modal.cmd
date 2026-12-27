@echo off
rem lllclient's index page with the phone-verify popup open
rem what to look at: the gradient dimmed by the 50% mask ( the edges ), the popup ( 600rpx ) above it;
rem the login button under the mask does not answer, a tap on the mask does nothing ( preventClose );
rem skip / confirm close it
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\index\index.modal.sample.json index
