@echo off
rem the z-index specimens ( roadmap step 6 ): nine overlapping pairs at known places, each a rule of
rem what css paints on top - and a tap on each overlap reaches the box that paints there
rem what to look at: blue over red ( z 101 wins though declared first ), green over yellow ( z 100
rem over auto ), orange over cyan ( an absolute after a fixed ), grey over magenta ( the in-flow
rem content over a negative z, whose rest still shows over the page ), teal over purple ( equal z,
rem later wins ), green over blue ( z on a static box is nothing ), green over white ( a z 2 box over
rem a z 1000 one inside a z 1 context ), red over blue ( relative sits in the positioned layer );
rem the white bar at the bottom. Drag / wheel do nothing here - it is a picture of an order
call "%~dp0show_wcmp.cmd" ztest
