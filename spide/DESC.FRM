; SpIDE form
form desc "Machine description" dialog 368 104
label l1 16 12 336 16 "Such as FireBee, MultiTOS, XGEM:"
edit name 16 34 336 16 "" max=33 hint="It is in the reports"
button ok 80 72 88 16 "OK" default close click=on_desc_ok
button cancel 200 72 88 16 "Cancel" cancel close
