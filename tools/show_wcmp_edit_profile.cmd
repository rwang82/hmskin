@echo off
rem lllclient's edit-profile page ( roadmap step 6 ): the avatar ( the default picture ), three form
rem what to look at: the fixed submit bar with cancel and save - in this page's markup the bar is
rem declared AFTER the popup, so only the z-index keeps it under the mask when the popup opens;
rem the list scrolls under the bar. Tap the phone row: the popup opens
call "%~dp0show_wcmp.cmd" edit-profile
