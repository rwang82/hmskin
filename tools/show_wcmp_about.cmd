@echo off
rem lllclient's about page ( roadmap step 6 ): no scroll-view - the page scrolls by itself
rem what to look at: the logo ( an inline svg with a drop shadow the engine does not draw ), the
rem name and version chip, the green developer card with white text - the description a bit dimmer
rem ( opacity .85 ) and the hint chip dimmer still ( .7 ), the footer BELOW the fold: wheel or drag
rem up and the page scrolls by the bar's height, no further. Tap the contact row: the qrcode modal opens
call "%~dp0show_wcmp.cmd" about
