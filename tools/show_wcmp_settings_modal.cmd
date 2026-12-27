@echo off
rem lllclient's settings page with the delete popup open: a 50% mask over the page, the white popup
rem what to look at: the mask covers the danger button too ( it is under the mask, grey ); the popup
rem ( 560rpx, centred ) is above it with its title, description, input and two buttons; the confirm
rem is disabled ( grey ) until the text is typed. Tap the mask or cancel: the preview host closes it
call "%~dp0show_wcmp.cmd" --sample wcmp\pages\settings\settings.modal.sample.json settings
