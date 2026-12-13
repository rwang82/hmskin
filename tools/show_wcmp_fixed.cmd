@echo off
rem the fixed specimens page ( position: fixed ): the blue bar across the
rem bottom and the magenta badge above its right end are fixed boxes written
rem INSIDE the scroll-view. turn the wheel over the grey cards ( the cards
rem move, the bar and the badge stay ), click the blue bar ( the console
rem echoes "page event tap -> onBar", never onUnder: the green box lying
rem under the bar is not reached ), drag the window wider ( the bar follows )
rem - events are echoed on the console.
call "%~dp0show_wcmp.cmd" fixedtest
