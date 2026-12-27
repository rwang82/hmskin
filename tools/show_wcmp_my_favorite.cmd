@echo off
rem lllclient's "my favourites" page: a parking card and a market card, each with 取消收藏
rem what to look at: the two card shapes the page switches on ( a spot: price and unit; an
rem item: title cut with dots, price, views, the raw time, the location ); the red buttons at
rem the right of each card's rows; the back chevron
call "%~dp0show_wcmp.cmd" my-favorite
