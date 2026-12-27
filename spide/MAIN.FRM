; SpIDE form
form main "FBench" window 440 184 sizable remember frame=title,close,full,size,icon,right done=on_window_done resize=on_main_size key=on_key
toolbar bar 0 0 440 24 "=RUN.IMG ~Run the selected tests\n=PLAY.IMG ~Run all tests\n-\n=OPEN.IMG ~Load the results of another machine\n=SAVE.IMG ~Save these results\n=REPORT.IMG ~Report as a PDF file" across=stretch click=on_bar
label line 8 28 424 16 "" across=stretch
canvas view 0 48 440 136 "" across=stretch down=stretch draw=on_view_draw click=on_view_click
