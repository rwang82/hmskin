@echo off
rem transform: translate and the not-painted / not-hit switches ( step 4-4 ): the blue
rem dialog centered by translate(-50%, -50%), the red box moved inside its flow while
rem the green one stays where the layout put it, the magenta box nested in a translated
rem box. the cyan box is opacity 0 until a class turns it on ( click it: it takes taps
rem all the same ), the hidden white box never paints, the red cover takes no taps -
rem the green bar under it gets them. events are echoed on the console.
call "%~dp0show_wcmp.cmd" xformtest
