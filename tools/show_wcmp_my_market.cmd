@echo off
rem lllclient's "my market" page: the user's items with status badges and a floating +
rem what to look at: the badge under each title ( 已发布 / 已下架 ), the offline item's
rem 重新发布 button, the location and the date ( the host's formatters ); the + at the
rem bottom right is a bar and its ::after turned 90 degrees - both strokes white
call "%~dp0show_wcmp.cmd" my-market
