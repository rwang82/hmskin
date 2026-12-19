@echo off
rem a tab page ( app.json tabBar.custom lists it ): the custom tab bar the
rem engine instantiated itself - five items, the publish button poking above
rem the bar, the first item selected by what the host handed over. tap an
rem item: the highlight follows ( the preview plays the component script and
rem the host API; switching pages is a host job ) - events on the console.
call "%~dp0show_wcmp.cmd" tabtest
