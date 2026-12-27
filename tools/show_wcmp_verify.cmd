@echo off
rem lllclient's verify page ( roadmap step 6; not registered in the app's app.json - an orphan page )
rem what to look at: the green intro with the emoji check marks ( colour emoji ), the upload tile with
rem its DASHED border ( a rounded stroke in dashes, 3 on 2 off ), the thumbnail with its delete
rem badge hanging over the top-right corner ( right: -12rpx, a negative anchor ), the submit button
call "%~dp0show_wcmp.cmd" verify
