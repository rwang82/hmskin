@echo off
rem lllclient's "my parking" page: the parking cards with status badges, a floating publish button
rem what to look at: the back chevron top left ( an svg mask in the bar's colour ); each card's
rem title "floor 层 number" with its badge ( 已发布 / 已下架 / 草稿 ), the community line, the
rem type chip and the price at the right; the offline card's 重新发布 button; the green +
rem at the bottom right
call "%~dp0show_wcmp.cmd" my-parking
