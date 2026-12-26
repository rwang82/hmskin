@echo off
rem the multi-line flex specimens page ( roadmap step 4 ): flex-wrap, gap, align-content,
rem wrap-reverse - a photo grid, calc(50% - 4px) columns, a tag cloud
rem what to look at: three photo cells to a line with 8px gaps and the second line a
rem gap below; two calc(50% - 4px) columns filling the width exactly; a tag cloud that
rem breaks by its content ( six, then two ); the reversed row with its second line on
rem top; the grey box's two lines at the top and the bottom. at the end the base
rem library's buttons: the big one 184 wide centred, the mini one content-sized at
rem the left, "Italic" in italic - hover, leave and press the big one: it darkens and
rem lights up again wherever the pointer leaves it
call "%~dp0show_wcmp.cmd" wraptest
