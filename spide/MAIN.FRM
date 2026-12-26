; SpIDE form
form main "FBench" window 616 344 sizable remember open=on_open done=on_main_done key=on_key
toolbar bar 0 0 616 24 "=RUN.IMG ~Run the chosen tests\n=PLAY.IMG ~Run all tests\n=STOP.IMG ~Stop\n-\n=OPEN.IMG ~Load the results of another machine\n=SAVE.IMG ~Save these results\n=REPORT.IMG ~Report as a PDF file" across=stretch click=on_bar
tabs page 8 30 600 288 "Results\nMachine" across=stretch down=stretch
table groups 16 58 216 124 "Tests:16\nChosen:7>" page=1 click=on_group change=on_groups hint="Double click: all tests of the group, or none"
table list 240 58 360 124 "Test:23\nOps/s:10>\n%:7>\nSwing:16\nNote:27" page=1 across=stretch click=on_test hint="Double click or Space: with this test, or without"
canvas chart 16 188 584 124 "" page=1 draw=on_chart_draw click=on_chart across=stretch down=stretch glass=85 hint="A column for each test. Above the line: faster than the baseline"
table info 16 58 584 252 "What:18\nThis machine:64" page=2 across=stretch down=stretch
label line 8 324 600 16 "" across=stretch down=bottom
