@echo off
rem lllclient's about page with the qrcode modal open: one fixed layer at z 1000, rgba( 0, 0, 0, .6 )
rem what to look at: everything behind the mask is 60% dark, the white card ( 560rpx ) centred with
rem its title, close button and the hint; the picture area is empty ( a remote https image the engine
rem does not fetch - widthFix leaves the default height ). Tap anywhere on the modal: it closes; the x is
rem centred in its circle
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\about\about.modal.sample.json about
