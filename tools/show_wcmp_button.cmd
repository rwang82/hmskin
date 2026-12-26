@echo off
rem the <button> specimens page. what to look at: the two buttons at the top are
rem 184 wide and centred whatever width the page gave them ( WeChat's base library
rem rule, as in the devtools ) - "OK" darkens when hovered and pressed and counts
rem its taps in the line below it, "NO" is the disabled look ( grey, no reaction );
rem the small "PLAIN" one at the bottom left keeps its margin 0; the boxes below
rem exercise tap bubbling and capture
call "%~dp0show_wcmp.cmd" btntest
