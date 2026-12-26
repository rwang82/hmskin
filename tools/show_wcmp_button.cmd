@echo off
rem the <button> specimens page. what to look at: the two buttons at the top are
rem 184 wide and centred whatever width the page gave them ( WeChat's base library
rem rule, as in the devtools ). "OK" is the author's blue and, as in WeChat, shows
rem NO change when hovered or pressed - the author declared its colours and its
rem hover-class names a class nobody wrote; its tap counts in the line below it.
rem "NO" is the disabled look ( grey, no reaction ). the two at the bottom left:
rem "PLAIN" is unstyled - it darkens when hovered or pressed; "HOVER" has a
rem hover-class with a rule - its green darkens while hovered / pressed and comes
rem back when the pointer leaves. the boxes in between exercise tap bubbling and
rem capture
call "%~dp0show_wcmp.cmd" btntest
