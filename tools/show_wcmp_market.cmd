@echo off
rem lllclient's market page ( the second tab page ): a search bar over a list of market cards
rem what to look at: the green chip and button round the search box; each card a picture on
rem the left and on the right a title cut with dots ( WeChat clamps two lines, the engine
rem shows one ), the orange price, the avatar and nick, "N人看过", the location and the date
rem ( joined / cut by the host's formatters - the page's wxs ); the tab bar with 集市 selected
call "%~dp0show_wcmp.cmd" market
